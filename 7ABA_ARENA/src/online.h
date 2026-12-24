#ifndef ONLINE_H
#define ONLINE_H
/* Online: account (Gmail + code), friends, party (max 4). Talks to server/arena_server.py. No raylib => testable.
 * Game by NAOUFAL EL KORAYCHY */
#include "net.h"
#include "profile.h"

#define ONLINE_DEFAULT_HOST "127.0.0.1"
#define ONLINE_DEFAULT_PORT 7878
#define PARTY_MAX     4
#define MAX_FRIENDS_C 64
#define MAX_REQ_C     32
#define MAX_INV_C     8
#define ONLINE_SAVE   "online.sav"

typedef enum { ON_OFF, ON_CONNECTING, ON_LOGIN, ON_CODE, ON_AUTHED } OnStatus;
typedef struct { char id[PROFILE_ID_LEN + 1]; char name[PROFILE_NAME_LEN + 1]; } Peer;
typedef struct { Peer p; bool online; int party; bool leader; } Friend;   /* party: 0 = none, 1 = in my party, 2 = in another party */

typedef struct Online {
    Net net; OnStatus status; bool want; float retry, ping_t;
    char host[96]; int port; char token[64], email[96], masked[96];
    char my_id[PROFILE_ID_LEN + 1], my_name[PROFILE_NAME_LEN + 1];
    Friend friends[MAX_FRIENDS_C]; int n_friends;
    Peer req_in[MAX_REQ_C]; int n_req_in; Peer req_out[MAX_REQ_C]; int n_req_out;
    Peer party[PARTY_MAX]; bool party_leader[PARTY_MAX]; int n_party;
    Peer invites[MAX_INV_C]; int n_inv;
    char msg[128]; bool msg_err; float msg_t;                              /* last message (OK / ERR) */
    char note[128]; int note_seq;                                          /* push from the server (friend request, invite...) */
    bool profile_dirty; bool busy; float rename_t; bool hello, hello_sent;
    Friend nf[MAX_FRIENDS_C]; int n_nf; Peer ri[MAX_REQ_C]; int n_ri; Peer ro[MAX_REQ_C]; int n_ro;   /* snapshot staging */
    Peer pm[PARTY_MAX]; bool pl[PARTY_MAX]; int n_pm; Peer pi[MAX_INV_C]; int n_pi;
} Online;

void online_init(Online* o, const char* host, int port);       /* reads online.sav (token) if present */
void online_connect(Online* o);                                /* starts (and reconnects if dropped) */
void online_disconnect(Online* o);
void online_update(Online* o, Profile* p, float dt);           /* every frame (also during a match) */
void online_register(Online* o, const char* email, const char* username, const char* id);
void online_login(Online* o, const char* email);
void online_verify(Online* o, const char* code);
void online_logout(Online* o);
void online_cancel_code(Online* o);
void online_add_friend(Online* o, const char* id);
void online_accept(Online* o, const char* id);
void online_decline(Online* o, const char* id);
void online_unfriend(Online* o, const char* id);
void online_invite(Online* o, const char* id);
void online_join(Online* o, const char* id);
void online_refuse(Online* o, const char* id);
void online_leave_party(Online* o);
void online_kick(Online* o, const char* id);
bool online_is_leader(const Online* o);
int  online_party_size(const Online* o);
const char* online_status_text(const Online* o);
#endif
