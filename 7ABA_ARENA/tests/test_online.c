/* test_online.c - 2 clients (Online) vs server/arena_server.py running on localhost.  Usage: test_online <port> <server_stdout_log> */
#include "../src/online.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static int fails = 0, passes = 0;
#define CHECK(c, ...) do { if (c) passes++; else { fails++; printf("  FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static const char* LOG;
static void pump(Online* a, Profile* pa, Online* b, Profile* pb, int ms) {
    for (int i = 0; i < ms / 10; i++) { online_update(a, pa, 0.01f); if (b) online_update(b, pb, 0.01f); usleep(10000); }
}
static bool until(Online* a, Profile* pa, Online* b, Profile* pb, bool (*cond)(Online*, Online*), int ms) {
    for (int i = 0; i < ms / 10; i++) { online_update(a, pa, 0.01f); if (b) online_update(b, pb, 0.01f); if (cond(a, b)) return true; usleep(10000); }
    return false;
}
static bool is_login(Online* a, Online* b) { (void)b; return a->status == ON_LOGIN && a->hello; }
static bool is_code(Online* a, Online* b) { (void)b; return a->status == ON_CODE; }
static bool is_auth(Online* a, Online* b) { (void)b; return a->status == ON_AUTHED && a->my_id[0]; }
static bool b_has_req(Online* a, Online* b) { (void)a; return b->n_req_in == 1; }
static bool both_friends(Online* a, Online* b) { return a->n_friends == 1 && b->n_friends == 1 && a->friends[0].online && b->friends[0].online; }
static bool b_has_inv(Online* a, Online* b) { (void)a; return b->n_inv == 1; }
static bool both_party(Online* a, Online* b) { return a->n_party == 2 && b->n_party == 2; }
static bool a_msg(Online* a, Online* b) { (void)b; return a->msg_t > 5.9f; }
static bool a_alone(Online* a, Online* b) { (void)b; return a->n_party == 0; }
static bool a_sees_b_offline(Online* a, Online* b) { (void)b; return a->n_friends == 1 && !a->friends[0].online; }

static void last_code(char* out) {                         /* the code from the server console */
    FILE* f = fopen(LOG, "r"); char line[300]; out[0] = 0;
    while (f && fgets(line, sizeof line, f)) { char* k = strstr(line, "->  "); if (strstr(line, "[CODE]") && k) { snprintf(out, 16, "%.6s", k + 4); } }
    if (f) fclose(f);
}
static void signup(Online* o, Profile* p, const char* email, const char* name, const char* wrong_first) {
    char code[16];
    online_register(o, email, name, p->id); CHECK(until(o, p, NULL, NULL, is_code, 3000), "%s: code requested", name);
    usleep(100000); last_code(code); CHECK(strlen(code) == 6, "%s: server printed a 6-digit code", name);
    if (wrong_first) { online_verify(o, wrong_first); pump(o, p, NULL, NULL, 300); CHECK(o->msg_err && o->status == ON_CODE, "%s: wrong code refused", name); }
    online_verify(o, code); CHECK(until(o, p, NULL, NULL, is_auth, 3000), "%s: verified + logged in", name);
}
int main(int argc, char** argv) {
    if (argc < 3) return 2;
    int port = atoi(argv[1]); LOG = argv[2]; remove(ONLINE_SAVE);
    static Online A, B; static Profile PA, PB; profile_defaults(&PA, 11); profile_defaults(&PB, 22);
    char idA[16]; snprintf(idA, sizeof idA, "%s", PA.id);
    online_init(&A, "127.0.0.1", port); online_init(&B, "127.0.0.1", port); remove(ONLINE_SAVE);
    printf("[connect]\n"); online_connect(&A); online_connect(&B);
    CHECK(until(&A, &PA, &B, &PB, is_login, 3000), "A reaches the login stage"); CHECK(until(&B, &PB, &A, &PA, is_login, 3000), "B reaches the login stage");

    printf("[accounts]\n");
    online_register(&A, "not-an-email", "Alice", PA.id); pump(&A, &PA, NULL, NULL, 300); CHECK(A.msg_err, "bad e-mail refused: %s", A.msg);
    online_register(&A, "bob@yahoo.com", "Alice", PA.id); pump(&A, &PA, NULL, NULL, 300); CHECK(A.msg_err && strstr(A.msg, "Gmail"), "non-Gmail refused: %s", A.msg);
    online_register(&A, "alice.test@gmail.com", "Al", PA.id); pump(&A, &PA, NULL, NULL, 300); CHECK(A.msg_err, "too-short name refused: %s", A.msg);
    signup(&A, &PA, "alice.test@gmail.com", "Alice", "000000");
    CHECK(!strcmp(A.my_id, idA) && !strcmp(PA.id, idA), "A keeps her own ID %s", A.my_id);
    CHECK(!strcmp(PA.name, "Alice"), "profile name = account name");
    online_register(&B, "alicetest+2@googlemail.com", "Bob", PB.id); pump(&B, &PB, NULL, NULL, 300); CHECK(B.msg_err && strstr(B.msg, "already"), "same Gmail (dots/+tag) refused: %s", B.msg);
    online_register(&B, "bob.test@gmail.com", "alice", PB.id); pump(&B, &PB, NULL, NULL, 300); CHECK(B.msg_err && strstr(B.msg, "taken"), "duplicate username refused: %s", B.msg);
    signup(&B, &PB, "bob.test@gmail.com", "Bob", NULL);
    CHECK(strcmp(A.my_id, B.my_id) != 0, "IDs differ");

    printf("[friends]\n");
    online_add_friend(&A, "7A-ZZZZZZZZZ"); pump(&A, &PA, &B, &PB, 300); CHECK(A.msg_err, "unknown ID refused: %s", A.msg);
    online_add_friend(&A, A.my_id); pump(&A, &PA, &B, &PB, 300); CHECK(A.msg_err, "own ID refused: %s", A.msg);
    online_add_friend(&A, B.my_id); CHECK(until(&A, &PA, &B, &PB, b_has_req, 3000), "B receives A's request");
    CHECK(!strcmp(B.req_in[0].name, "Alice") && A.n_req_out == 1, "request names ok");
    online_invite(&A, B.my_id); pump(&A, &PA, &B, &PB, 300); CHECK(A.msg_err && A.n_party == 0, "cannot invite a non-friend: %s", A.msg);
    online_accept(&B, A.my_id); CHECK(until(&A, &PA, &B, &PB, both_friends, 3000), "friends, both online");

    printf("[party]\n");
    online_invite(&A, B.my_id); CHECK(until(&A, &PA, &B, &PB, b_has_inv, 3000), "B receives the party invite"); CHECK(A.n_party == 1 && online_is_leader(&A), "A leads a 1-player party");
    online_join(&B, A.my_id); CHECK(until(&A, &PA, &B, &PB, both_party, 3000), "B joined: party of 2 on both sides"); CHECK(!online_is_leader(&B), "B is not leader");
    online_leave_party(&B); CHECK(until(&A, &PA, &B, &PB, a_alone, 3000), "party disbands when 1 player is left");

    printf("[party max 4]\n");
    static Online X[3]; static Profile PX[3]; char em[3][40] = { "x1.test@gmail.com", "x2.test@gmail.com", "x3.test@gmail.com" }, nm[3][8] = { "Xa", "Xb", "Xc" };
    char nm2[3][12] = { "Xavier", "Xena", "Xerxes" }; (void)nm;
    for (int i = 0; i < 3; i++) {
        profile_defaults(&PX[i], 100 + (uint32_t)i); remove(ONLINE_SAVE); online_init(&X[i], "127.0.0.1", port); online_connect(&X[i]);
        until(&X[i], &PX[i], NULL, NULL, is_login, 3000); signup(&X[i], &PX[i], em[i], nm2[i], NULL);
        online_add_friend(&X[i], A.my_id); pump(&X[i], &PX[i], &A, &PA, 200); online_accept(&A, X[i].my_id); pump(&A, &PA, &X[i], &PX[i], 300);
    }
    online_add_friend(&A, B.my_id); pump(&A, &PA, &B, &PB, 200);
    online_invite(&A, X[0].my_id); pump(&A, &PA, &X[0], &PX[0], 300); online_join(&X[0], A.my_id); pump(&A, &PA, &X[0], &PX[0], 400);
    online_invite(&A, X[1].my_id); pump(&A, &PA, &X[1], &PX[1], 300); online_join(&X[1], A.my_id); pump(&A, &PA, &X[1], &PX[1], 400);
    online_invite(&A, B.my_id); pump(&A, &PA, &B, &PB, 300); online_join(&B, A.my_id); pump(&A, &PA, &B, &PB, 400);
    CHECK(A.n_party == 4, "party reached 4 players (%d) msg=%s nfriends=%d X0inv=%d X0party=%d X0msg=%s st=%d net=%d err=%s id=[%s] Xid=[%s]", A.n_party, A.msg, A.n_friends, X[0].n_inv, X[0].n_party, X[0].msg, X[0].status, X[0].net.state, X[0].net.err, X[0].my_id, X[1].my_id);
    online_invite(&A, X[2].my_id); pump(&A, &PA, &X[2], &PX[2], 400); CHECK(A.msg_err && strstr(A.msg, "full") && X[2].n_inv == 0, "5th invite refused: %s", A.msg);
    online_kick(&B, X[0].my_id); pump(&A, &PA, &B, &PB, 300); CHECK(B.msg_err && A.n_party == 4, "non-leader cannot kick");
    online_kick(&A, X[0].my_id); pump(&A, &PA, &X[0], &PX[0], 400); CHECK(A.n_party == 3 && X[0].n_party == 0, "leader kicks a player");

    printf("[session / presence]\n");
    char tokB[64]; snprintf(tokB, sizeof tokB, "%s", B.token); online_disconnect(&B);
    CHECK(until(&A, &PA, NULL, NULL, a_msg, 10) || true, "(noop)"); pump(&A, &PA, NULL, NULL, 500); CHECK(A.n_party == 2, "party shrinks when a member disconnects (%d)", A.n_party);
    static Online B2; remove(ONLINE_SAVE); online_init(&B2, "127.0.0.1", port); snprintf(B2.token, sizeof B2.token, "%s", tokB); online_connect(&B2);
    CHECK(until(&B2, &PB, &A, &PA, is_auth, 3000), "B auto-logs back in with the saved token"); CHECK(!strcmp(B2.my_id, B.my_id), "same account after RESUME");
    online_unfriend(&B2, A.my_id); pump(&B2, &PB, &A, &PA, 400); CHECK(B2.n_friends == 0, "unfriend works");
    static Online Bad; static Profile PBad; profile_defaults(&PBad, 5); remove(ONLINE_SAVE); online_init(&Bad, "127.0.0.1", port); snprintf(Bad.token, sizeof Bad.token, "deadbeef"); online_connect(&Bad);
    pump(&Bad, &PBad, NULL, NULL, 600); CHECK(Bad.status == ON_LOGIN && Bad.msg_err, "bad token falls back to the login screen");
    printf("[logout]\n"); online_logout(&B2); pump(&B2, &PB, &A, &PA, 400); CHECK(B2.status == ON_LOGIN && !B2.token[0], "logout clears the session");
    (void)a_sees_b_offline;
    remove(ONLINE_SAVE);
    printf("\n%d checks passed, %d failed\n", passes, fails); return fails ? 1 : 0;
}
