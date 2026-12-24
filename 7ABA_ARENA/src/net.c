#include "net.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  typedef SOCKET sock_t; static int wsa_ready = 0;
  #define SOCK_BAD INVALID_SOCKET
  #define CLOSESOCK closesocket
  #define WOULDBLOCK (WSAGetLastError() == WSAEWOULDBLOCK || WSAGetLastError() == WSAEINPROGRESS)
#else
  #include <sys/socket.h>
  #include <sys/types.h>
  #include <netdb.h>
  #include <netinet/in.h>
  #include <netinet/tcp.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #include <fcntl.h>
  #include <errno.h>
  #include <sys/select.h>
  typedef int sock_t;
  #define SOCK_BAD (-1)
  #define CLOSESOCK close
  #define WOULDBLOCK (errno == EWOULDBLOCK || errno == EAGAIN || errno == EINPROGRESS || errno == EINTR)
#endif

static void fail(Net* n, const char* why) { net_close(n); n->state = NET_FAILED; snprintf(n->err, sizeof n->err, "%s", why); }
void net_init(Net* n) { memset(n, 0, sizeof *n); n->fd = (long long)SOCK_BAD; n->state = NET_IDLE; }

void net_close(Net* n) {
    if (n->fd != (long long)SOCK_BAD) CLOSESOCK((sock_t)n->fd);
    n->fd = (long long)SOCK_BAD; n->rx_n = n->tx_n = 0; if (n->state != NET_FAILED) n->state = NET_IDLE;
}

static void set_nonblock(sock_t s) {
#ifdef _WIN32
    u_long m = 1; ioctlsocket(s, FIONBIO, &m);
#else
    fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
#endif
}

void net_connect(Net* n, const char* host, int port) {
    net_close(n); n->err[0] = 0; n->state = NET_IDLE; n->t = 0;
    snprintf(n->host, sizeof n->host, "%s", host); n->port = port;
#ifdef _WIN32
    if (!wsa_ready) { WSADATA w; if (WSAStartup(MAKEWORD(2, 2), &w) != 0) { fail(n, "winsock init failed"); return; } wsa_ready = 1; }
#endif
    struct addrinfo hints, *res = NULL; memset(&hints, 0, sizeof hints); hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
    char ps[16]; snprintf(ps, sizeof ps, "%d", port);
    if (getaddrinfo(host, ps, &hints, &res) != 0 || !res) { fail(n, "server address not found"); return; }
    sock_t s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (s == SOCK_BAD) { freeaddrinfo(res); fail(n, "cannot create socket"); return; }
    set_nonblock(s);
#ifdef SO_NOSIGPIPE
    { int one = 1; setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, (const char*)&one, sizeof one); }
#endif
    n->fd = (long long)s;
    int r = connect(s, res->ai_addr, (int)res->ai_addrlen); freeaddrinfo(res);
    if (r == 0) n->state = NET_CONNECTED;
    else if (WOULDBLOCK) n->state = NET_CONNECTING;
    else fail(n, "cannot connect to the server");
}

static void flush_tx(Net* n) {
    while (n->tx_n > 0 && n->state == NET_CONNECTED) {
#ifdef MSG_NOSIGNAL
        int k = (int)send((sock_t)n->fd, n->tx, n->tx_n, MSG_NOSIGNAL);
#else
        int k = (int)send((sock_t)n->fd, n->tx, n->tx_n, 0);
#endif
        if (k > 0) { memmove(n->tx, n->tx + k, (size_t)(n->tx_n - k)); n->tx_n -= k; }
        else if (k < 0 && WOULDBLOCK) break;
        else { fail(n, "connection lost"); return; }
    }
}

void net_update(Net* n, float dt) {
    if (n->state == NET_CONNECTING) {
        n->t += dt;
        fd_set w, e; FD_ZERO(&w); FD_ZERO(&e); FD_SET((sock_t)n->fd, &w); FD_SET((sock_t)n->fd, &e);
        struct timeval tv = { 0, 0 };
        int r = select((int)n->fd + 1, NULL, &w, &e, &tv);
        if (r > 0) {
            int err = 0; socklen_t l = sizeof err;
            getsockopt((sock_t)n->fd, SOL_SOCKET, SO_ERROR, (char*)&err, &l);
            if (err || FD_ISSET((sock_t)n->fd, &e)) fail(n, "cannot connect to the server"); else n->state = NET_CONNECTED;
        } else if (n->t > 8.0f) fail(n, "server timeout");
        return;
    }
    if (n->state != NET_CONNECTED) return;
    flush_tx(n);
    while (n->state == NET_CONNECTED && n->rx_n < NET_BUF - 1) {
        int k = (int)recv((sock_t)n->fd, n->rx + n->rx_n, NET_BUF - 1 - n->rx_n, 0);
        if (k > 0) n->rx_n += k;
        else if (k == 0) { fail(n, "server closed the connection"); break; }
        else if (WOULDBLOCK) break;
        else { fail(n, "connection lost"); break; }
    }
}

bool net_send(Net* n, const char* fmt, ...) {
    if (n->state != NET_CONNECTED && n->state != NET_CONNECTING) return false;
    char line[NET_LINE]; va_list ap; va_start(ap, fmt); int l = vsnprintf(line, sizeof line - 1, fmt, ap); va_end(ap);
    if (l < 0 || l >= (int)sizeof line - 1) return false;
    line[l++] = '\n';
    if (n->tx_n + l > NET_BUF) return false;
    memcpy(n->tx + n->tx_n, line, (size_t)l); n->tx_n += l;
    return true;
}

bool net_poll_line(Net* n, char* out, int cap) {
    for (int i = 0; i < n->rx_n; i++) if (n->rx[i] == '\n') {
        int l = i < cap - 1 ? i : cap - 1; memcpy(out, n->rx, (size_t)l); out[l] = 0;
        if (l > 0 && out[l - 1] == '\r') out[l - 1] = 0;
        memmove(n->rx, n->rx + i + 1, (size_t)(n->rx_n - i - 1)); n->rx_n -= i + 1; return true;
    }
    if (n->rx_n >= NET_BUF - 1) n->rx_n = 0;                                  /* garbage with no '\n' */
    return false;
}
