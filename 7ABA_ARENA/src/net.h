#ifndef NET_H
#define NET_H
/* Small TCP client (non-blocking, line-based). No raylib => testable. Windows (Winsock) + Linux/mac.  by Naoufal El Koraychy */
#include <stdbool.h>
#define NET_LINE 512
#define NET_BUF  8192
typedef enum { NET_IDLE, NET_CONNECTING, NET_CONNECTED, NET_FAILED } NetState;
typedef struct {
    NetState state; long long fd; char host[96]; int port;
    char rx[NET_BUF]; int rx_n; char tx[NET_BUF]; int tx_n; float t; char err[96];
} Net;
void net_init(Net* n);
void net_connect(Net* n, const char* host, int port);        /* non-blocking */
void net_close(Net* n);
void net_update(Net* n, float dt);                           /* every frame: connect/send/recv */
bool net_send(Net* n, const char* fmt, ...);                 /* appends '\n' */
bool net_poll_line(Net* n, char* out, int cap);              /* one line, without '\n' */
#endif
