#include "online.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void say(Online* o, bool err, const char* t) { snprintf(o->msg, sizeof o->msg, "%s", t); o->msg_err = err; o->msg_t = 6.0f; }
static void copy(char* dst, size_t cap, const char* src) { snprintf(dst, cap, "%s", src ? src : ""); }
static void peer_set(Peer* p, const char* id, const char* name) { copy(p->id, sizeof p->id, id); copy(p->name, sizeof p->name, name); }

static void save_session(const Online* o) {
    FILE* f = fopen(ONLINE_SAVE, "w"); if (!f) return;
    fprintf(f, "host=%s\nport=%d\ntoken=%s\nemail=%s\n", o->host, o->port, o->token, o->email); fclose(f);
}

void online_init(Online* o, const char* host, int port) {
    memset(o, 0, sizeof *o); net_init(&o->net);
    copy(o->host, sizeof o->host, host && *host ? host : ONLINE_DEFAULT_HOST); o->port = port > 0 ? port : ONLINE_DEFAULT_PORT;
    FILE* f = fopen(ONLINE_SAVE, "r"); if (!f) return;
    char line[200];
    while (fgets(line, sizeof line, f)) {
        char* eq = strchr(line, '='); if (!eq) continue; *eq = 0; char* v = eq + 1; size_t l = strlen(v);
        while (l > 0 && (v[l - 1] == '\n' || v[l - 1] == '\r')) v[--l] = 0;
        if (!strcmp(line, "token") && strlen(v) < sizeof o->token) copy(o->token, sizeof o->token, v);
        else if (!strcmp(line, "email")) copy(o->email, sizeof o->email, v);
    }
    fclose(f);                                    /* host/port: from the argument / server.txt, not from the file (so the token isn't sent to another server) */
}

void online_connect(Online* o) {
    o->want = true; if (o->status != ON_OFF || o->net.state == NET_CONNECTING || o->net.state == NET_CONNECTED) return;
    net_connect(&o->net, o->host, o->port); o->status = ON_CONNECTING; o->hello = o->hello_sent = false;
    if (o->net.state == NET_FAILED) { say(o, true, o->net.err); o->status = ON_OFF; o->retry = 5.0f; }
}
void online_disconnect(Online* o) { o->want = false; net_close(&o->net); o->status = ON_OFF; o->n_friends = o->n_req_in = o->n_req_out = o->n_party = o->n_inv = 0; }

static void clear_state(Online* o) { o->n_friends = o->n_req_in = o->n_req_out = o->n_party = o->n_inv = 0; o->my_id[0] = o->my_name[0] = 0; }

static void on_snap_end(Online* o) {
    memcpy(o->friends, o->nf, sizeof(Friend) * (size_t)o->n_nf); o->n_friends = o->n_nf;
    memcpy(o->req_in, o->ri, sizeof(Peer) * (size_t)o->n_ri); o->n_req_in = o->n_ri;
    memcpy(o->req_out, o->ro, sizeof(Peer) * (size_t)o->n_ro); o->n_req_out = o->n_ro;
    memcpy(o->party, o->pm, sizeof(Peer) * (size_t)o->n_pm); memcpy(o->party_leader, o->pl, sizeof(bool) * (size_t)o->n_pm); o->n_party = o->n_pm;
    memcpy(o->invites, o->pi, sizeof(Peer) * (size_t)o->n_pi); o->n_inv = o->n_pi;
}

static void handle_line(Online* o, Profile* p, char* line) {
    char* f[7] = { 0 }; int n = 0; char* s = line;
    while (n < 7) { f[n++] = s; char* t = strchr(s, '\t'); if (!t) break; *t = 0; s = t + 1; }
    for (int i = n; i < 7; i++) f[i] = (char*)"";
    const char* c = f[0];
    if (!strcmp(c, "WELCOME")) {
        o->hello = true;
        if (o->token[0]) net_send(&o->net, "RESUME\t%s", o->token); else o->status = ON_LOGIN;
    } else if (!strcmp(c, "CODE_SENT")) {
        o->status = ON_CODE; o->busy = false; copy(o->masked, sizeof o->masked, f[1]); say(o, false, "Code sent! Check your Gmail (and Spam).");
    } else if (!strcmp(c, "AUTH")) {
        copy(o->token, sizeof o->token, f[1]); copy(o->my_id, sizeof o->my_id, f[2]); copy(o->my_name, sizeof o->my_name, f[3]);
        o->status = ON_AUTHED; o->busy = false; o->rename_t = 0;
        copy(p->id, sizeof p->id, o->my_id); profile_set_name(p, o->my_name); o->profile_dirty = true;
        save_session(o); say(o, false, "Logged in!");
    } else if (!strcmp(c, "SNAP")) { o->n_nf = o->n_ri = o->n_ro = o->n_pm = o->n_pi = 0;
    } else if (!strcmp(c, "ME")) { copy(o->my_id, sizeof o->my_id, f[1]); copy(o->my_name, sizeof o->my_name, f[2]);
    } else if (!strcmp(c, "F") && o->n_nf < MAX_FRIENDS_C) { Friend* fr = &o->nf[o->n_nf++]; peer_set(&fr->p, f[1], f[2]); fr->online = f[3][0] == '1'; fr->party = atoi(f[4]); fr->leader = false;
    } else if (!strcmp(c, "RI") && o->n_ri < MAX_REQ_C) peer_set(&o->ri[o->n_ri++], f[1], f[2]);
    else if (!strcmp(c, "RO") && o->n_ro < MAX_REQ_C) peer_set(&o->ro[o->n_ro++], f[1], f[2]);
    else if (!strcmp(c, "PM") && o->n_pm < PARTY_MAX) { peer_set(&o->pm[o->n_pm], f[1], f[2]); o->pl[o->n_pm++] = f[3][0] == '1'; }
    else if (!strcmp(c, "PI") && o->n_pi < MAX_INV_C) peer_set(&o->pi[o->n_pi++], f[1], f[2]);
    else if (!strcmp(c, "END")) on_snap_end(o);
    else if (!strcmp(c, "NOTE")) { copy(o->note, sizeof o->note, f[1]); o->note_seq++; }
    else if (!strcmp(c, "OK")) { o->busy = false; if (f[2][0] && strcmp(f[1], "rename") && strcmp(f[1], "join") && strcmp(f[1], "invite")) say(o, false, f[2]);
        else if (!strcmp(f[1], "invite")) { char b[96]; snprintf(b, sizeof b, "Invite sent to %s", f[2]); say(o, false, b); }
        else if (!strcmp(f[1], "join")) say(o, false, "Joined the party!");
        else if (!strcmp(f[1], "rename")) copy(o->my_name, sizeof o->my_name, f[2]);
        if (!strcmp(f[1], "logout")) { o->token[0] = 0; save_session(o); clear_state(o); o->status = ON_LOGIN; }
    } else if (!strcmp(c, "ERR")) {
        o->busy = false; say(o, true, f[2][0] ? f[2] : f[1]);
        if (!strcmp(f[1], "resume")) { o->token[0] = 0; save_session(o); o->status = ON_LOGIN; }
        if (!strcmp(f[1], "rename")) { profile_set_name(p, o->my_name); o->profile_dirty = true; }
        if (!strcmp(f[1], "verify") && (strstr(f[2], "expired") || strstr(f[2], "Too many"))) o->status = ON_LOGIN;
    } else if (!strcmp(c, "KICKED")) {
        say(o, true, f[1]); o->want = false; net_close(&o->net); o->status = ON_OFF; clear_state(o);
    }
}

void online_update(Online* o, Profile* p, float dt) {
    if (o->msg_t > 0) o->msg_t -= dt;
    if (o->status == ON_OFF) {
        if (o->want) { o->retry -= dt; if (o->retry <= 0) { o->retry = 5.0f; net_connect(&o->net, o->host, o->port); if (o->net.state != NET_FAILED) { o->status = ON_CONNECTING; o->hello = o->hello_sent = false; } else say(o, true, o->net.err); } }
        return;
    }
    net_update(&o->net, dt);
    if (o->net.state == NET_FAILED) { say(o, true, o->net.err); net_close(&o->net); o->net.state = NET_IDLE; clear_state(o); o->status = ON_OFF; o->retry = 4.0f; o->busy = false; return; }
    if (o->status == ON_CONNECTING && o->net.state == NET_CONNECTED && !o->hello_sent) { net_send(&o->net, "HELLO\t1"); o->hello_sent = true; o->ping_t = 0; }
    char line[NET_LINE]; int guard = 0;
    while (guard++ < 64 && net_poll_line(&o->net, line, sizeof line)) handle_line(o, p, line);
    if (o->net.state == NET_CONNECTED) {
        o->ping_t += dt; if (o->ping_t > 25.0f) { o->ping_t = 0; net_send(&o->net, "PING"); }
        if (o->status == ON_AUTHED && o->rename_t > 0) o->rename_t -= dt;
        if (o->status == ON_AUTHED && strcmp(p->name, o->my_name) != 0 && o->rename_t <= 0) { o->rename_t = 2.0f; net_send(&o->net, "RENAME\t%s", p->name); }
    }
}

static bool ready(Online* o) { if (o->net.state != NET_CONNECTED) { say(o, true, "Not connected to the server"); return false; } return true; }
static bool clean_field(const char* s) { for (; *s; s++) if ((unsigned char)*s < 32) return false; return true; }

void online_register(Online* o, const char* email, const char* username, const char* id) {
    if (!ready(o) || !clean_field(email) || !clean_field(username)) return;
    copy(o->email, sizeof o->email, email); o->busy = net_send(&o->net, "REG\t%s\t%s\t%s", email, username, id);
}
void online_login(Online* o, const char* email) { if (!ready(o) || !clean_field(email)) return; copy(o->email, sizeof o->email, email); o->busy = net_send(&o->net, "LOGIN\t%s", email); }
void online_verify(Online* o, const char* code) { if (!ready(o) || !clean_field(code)) return; o->busy = net_send(&o->net, "VERIFY\t%s\t%s", o->email, code); }
void online_cancel_code(Online* o) { if (o->status == ON_CODE) o->status = ON_LOGIN; }
void online_logout(Online* o) { if (o->net.state == NET_CONNECTED) net_send(&o->net, "LOGOUT"); }

#define SIMPLE(fn, cmd) void fn(Online* o, const char* id) { if (ready(o) && clean_field(id)) net_send(&o->net, cmd "\t%s", id); }
SIMPLE(online_add_friend, "ADDFRIEND") SIMPLE(online_accept, "ACCEPT") SIMPLE(online_decline, "DECLINE") SIMPLE(online_unfriend, "UNFRIEND")
SIMPLE(online_invite, "INVITE") SIMPLE(online_join, "JOIN") SIMPLE(online_refuse, "REFUSE") SIMPLE(online_kick, "KICK")
void online_leave_party(Online* o) { if (ready(o)) net_send(&o->net, "LEAVE"); }

bool online_is_leader(const Online* o) { for (int i = 0; i < o->n_party; i++) if (!strcmp(o->party[i].id, o->my_id)) return o->party_leader[i]; return false; }
int online_party_size(const Online* o) { return o->n_party; }
const char* online_status_text(const Online* o) {
    switch (o->status) { case ON_OFF: return o->want ? "OFFLINE - retrying..." : "OFFLINE"; case ON_CONNECTING: return "CONNECTING...";
    case ON_LOGIN: return "CONNECTED"; case ON_CODE: return "WAITING FOR CODE"; default: return "ONLINE"; }
}
