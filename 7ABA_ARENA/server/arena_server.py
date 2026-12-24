#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
7ABA ARENA - online server  (accounts + friends + party)
Game & server by NAOUFAL EL KORAYCHY.

Zero dependencies (Python 3.8+ stdlib only).  Run:   python arena_server.py
Config: server/config.json (see config.example.json)  -  or env vars ARENA_PORT, ARENA_SMTP_HOST, ARENA_SMTP_USER, ARENA_SMTP_PASS ...

Protocol: plain TCP, one message per line, fields separated by TAB.  (see README.md in this folder)
"""
import asyncio
import hashlib
import hmac
import json
import os
import re
import secrets
import smtplib
import sqlite3
import sys
import time
from email.message import EmailMessage

PROTO_VERSION = 1
MAX_LINE = 512
PARTY_MAX = 4                      # max 4 players per match (same as the game's MAX)
MAX_FRIENDS = 60
MAX_PENDING_IN = 30
ID_ALPHA = "ABCDEFGHJKMNPQRSTUVWXYZ23456789"          # same alphabet as profile.c (no 0/O/1/I/L)
ID_RE = re.compile(r"^7A-[%s]{9}$" % ID_ALPHA)
NAME_RE = re.compile(r"^[A-Za-z0-9_.-]+(?: [A-Za-z0-9_.-]+)*$")
EMAIL_RE = re.compile(r"^[A-Za-z0-9._%+\-]{1,64}@[A-Za-z0-9.\-]{1,190}\.[A-Za-z]{2,24}$")

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULTS = {
    "host": "0.0.0.0",
    "port": 7878,
    "db": "arena.db",
    "allowed_domains": ["gmail.com", "googlemail.com"],   # [] = any e-mail
    "code_ttl": 600,           # seconds: how long a code stays valid
    "code_resend_wait": 30,    # seconds between two codes for the same e-mail
    "code_max_attempts": 5,
    "invite_ttl": 120,         # seconds: how long a party invite stays valid
    "require_email": False,    # True = server refuses to start if SMTP is not working (no codes in the console)
    "smtp": {"host": "", "port": 587, "user": "", "password": "", "from": ""},
}


def load_config():
    cfg = json.loads(json.dumps(DEFAULTS))
    path = os.environ.get("ARENA_CONFIG", os.path.join(HERE, "config.json"))
    if os.path.exists(path):
        with open(path, "r", encoding="utf-8") as f:
            user = json.load(f)
        for k, v in user.items():
            if k == "smtp" and isinstance(v, dict):
                cfg["smtp"].update(v)
            else:
                cfg[k] = v
    env = os.environ
    if env.get("ARENA_HOST"): cfg["host"] = env["ARENA_HOST"]
    if env.get("ARENA_PORT"): cfg["port"] = int(env["ARENA_PORT"])
    if env.get("ARENA_DB"): cfg["db"] = env["ARENA_DB"]
    if env.get("ARENA_SMTP_HOST"): cfg["smtp"]["host"] = env["ARENA_SMTP_HOST"]
    if env.get("ARENA_SMTP_PORT"): cfg["smtp"]["port"] = int(env["ARENA_SMTP_PORT"])
    if env.get("ARENA_SMTP_USER"): cfg["smtp"]["user"] = env["ARENA_SMTP_USER"]
    if env.get("ARENA_SMTP_PASS"): cfg["smtp"]["password"] = env["ARENA_SMTP_PASS"]
    if not os.path.isabs(cfg["db"]):
        cfg["db"] = os.path.join(HERE, cfg["db"])
    return cfg


CFG = load_config()


# ----------------------------------------------------------------------------- helpers
def log(*a):
    print(time.strftime("%H:%M:%S"), *a, flush=True)


def clean(s, n=64):
    """Strip control chars (TAB/newline...) so they cannot break the protocol"""
    return "".join(ch for ch in s if ch >= " " and ch != "\x7f")[:n]


def norm_email(email):
    """gmail: dots and +tags are ignored  =>  n.a.m+x@gmail.com == nam@gmail.com"""
    email = email.strip().lower()
    local, _, domain = email.partition("@")
    if domain == "googlemail.com":
        domain = "gmail.com"
    if domain == "gmail.com":
        local = local.split("+", 1)[0].replace(".", "")
    return "%s@%s" % (local, domain)


def mask_email(email):
    local, _, domain = email.partition("@")
    return "%s***@%s" % (local[:1], domain)


def new_id(exists):
    while True:
        cand = "7A-" + "".join(secrets.choice(ID_ALPHA) for _ in range(9))
        if not exists(cand):
            return cand


def hmac_code(email_norm, code, salt):
    return hmac.new(salt, ("%s:%s" % (email_norm, code)).encode(), hashlib.sha256).hexdigest()


def sha(s):
    return hashlib.sha256(s.encode()).hexdigest()


def valid_username(name):
    return 3 <= len(name) <= 20 and bool(NAME_RE.match(name))


# ----------------------------------------------------------------------------- database
class DB:
    def __init__(self, path):
        self.c = sqlite3.connect(path)
        self.c.row_factory = sqlite3.Row
        self.c.execute("PRAGMA journal_mode=WAL")
        self.c.executescript("""
        CREATE TABLE IF NOT EXISTS accounts(
            id TEXT PRIMARY KEY, email TEXT NOT NULL, email_norm TEXT NOT NULL UNIQUE,
            username TEXT NOT NULL, username_lc TEXT NOT NULL UNIQUE,
            created INTEGER NOT NULL, last_login INTEGER NOT NULL);
        CREATE TABLE IF NOT EXISTS tokens(
            hash TEXT PRIMARY KEY, account TEXT NOT NULL, created INTEGER NOT NULL);
        CREATE TABLE IF NOT EXISTS friends(
            a TEXT NOT NULL, b TEXT NOT NULL, PRIMARY KEY(a, b));          -- a < b
        CREATE TABLE IF NOT EXISTS requests(
            frm TEXT NOT NULL, to_ TEXT NOT NULL, created INTEGER NOT NULL, PRIMARY KEY(frm, to_));
        """)
        self.c.commit()

    def account(self, acct_id):
        return self.c.execute("SELECT * FROM accounts WHERE id=?", (acct_id,)).fetchone()

    def by_email(self, email_norm):
        return self.c.execute("SELECT * FROM accounts WHERE email_norm=?", (email_norm,)).fetchone()

    def username_taken(self, name, except_id=None):
        r = self.c.execute("SELECT id FROM accounts WHERE username_lc=?", (name.lower(),)).fetchone()
        return bool(r) and r["id"] != except_id

    def id_exists(self, acct_id):
        return bool(self.c.execute("SELECT 1 FROM accounts WHERE id=?", (acct_id,)).fetchone())

    def create(self, acct_id, email, email_norm, username):
        now = int(time.time())
        self.c.execute("INSERT INTO accounts VALUES(?,?,?,?,?,?,?)",
                       (acct_id, email, email_norm, username, username.lower(), now, now))
        self.c.commit()

    def rename(self, acct_id, username):
        self.c.execute("UPDATE accounts SET username=?, username_lc=? WHERE id=?", (username, username.lower(), acct_id))
        self.c.commit()

    def touch(self, acct_id):
        self.c.execute("UPDATE accounts SET last_login=? WHERE id=?", (int(time.time()), acct_id))
        self.c.commit()

    def add_token(self, token, acct_id):
        self.c.execute("INSERT INTO tokens VALUES(?,?,?)", (sha(token), acct_id, int(time.time())))
        self.c.commit()

    def token_account(self, token):
        r = self.c.execute("SELECT account FROM tokens WHERE hash=?", (sha(token),)).fetchone()
        return r["account"] if r else None

    def del_token(self, token):
        self.c.execute("DELETE FROM tokens WHERE hash=?", (sha(token),))
        self.c.commit()

    # ---- friends
    @staticmethod
    def _pair(x, y):
        return (x, y) if x < y else (y, x)

    def are_friends(self, x, y):
        a, b = self._pair(x, y)
        return bool(self.c.execute("SELECT 1 FROM friends WHERE a=? AND b=?", (a, b)).fetchone())

    def friends(self, x):
        rows = self.c.execute("SELECT a, b FROM friends WHERE a=? OR b=?", (x, x)).fetchall()
        return [r["b"] if r["a"] == x else r["a"] for r in rows]

    def add_friends(self, x, y):
        a, b = self._pair(x, y)
        self.c.execute("INSERT OR IGNORE INTO friends VALUES(?,?)", (a, b))
        self.c.execute("DELETE FROM requests WHERE (frm=? AND to_=?) OR (frm=? AND to_=?)", (x, y, y, x))
        self.c.commit()

    def remove_friends(self, x, y):
        a, b = self._pair(x, y)
        self.c.execute("DELETE FROM friends WHERE a=? AND b=?", (a, b))
        self.c.commit()

    def has_request(self, frm, to):
        return bool(self.c.execute("SELECT 1 FROM requests WHERE frm=? AND to_=?", (frm, to)).fetchone())

    def add_request(self, frm, to):
        self.c.execute("INSERT OR IGNORE INTO requests VALUES(?,?,?)", (frm, to, int(time.time())))
        self.c.commit()

    def del_request(self, frm, to):
        self.c.execute("DELETE FROM requests WHERE frm=? AND to_=?", (frm, to))
        self.c.commit()

    def requests_in(self, x):
        return [r["frm"] for r in self.c.execute("SELECT frm FROM requests WHERE to_=? ORDER BY created", (x,))]

    def requests_out(self, x):
        return [r["to_"] for r in self.c.execute("SELECT to_ FROM requests WHERE frm=? ORDER BY created", (x,))]


# ----------------------------------------------------------------------------- server state
class Party:
    def __init__(self, pid, leader):
        self.id = pid
        self.leader = leader
        self.members = [leader]


class Conn:
    def __init__(self, reader, writer):
        self.reader, self.writer = reader, writer
        peer = writer.get_extra_info("peername")
        self.ip = peer[0] if peer else "?"
        self.acct = None
        self.token = None
        self.hello = False
        self.closed = False
        self.rate_t0 = time.time()
        self.rate_n = 0

    def send(self, *fields):
        if self.closed:
            return
        line = "\t".join(clean(str(f), 200) for f in fields) + "\n"
        try:
            self.writer.write(line.encode("utf-8"))
            if self.writer.transport.get_write_buffer_size() > 65536:      # client is not reading: cut the connection
                self.close()
        except Exception:
            self.close()

    def close(self):
        if not self.closed:
            self.closed = True
            try:
                self.writer.close()
            except Exception:
                pass


class Server:
    def __init__(self, cfg):
        self.cfg = cfg
        self.db = DB(cfg["db"])
        self.salt = secrets.token_bytes(32)
        self.online = {}           # acct_id -> Conn
        self.pending = {}          # email_norm -> dict(code_hash, exp, tries, mode, username, want_id, last_sent, email)
        self.parties = {}          # pid -> Party
        self.party_of = {}         # acct_id -> pid
        self.invites = []          # dict(frm, to, pid, exp)
        self.ip_hits = {}          # ip -> [timestamps]  (REG/LOGIN/VERIFY throttle)
        self.next_pid = 1

    # ---------------------------------------------------------------- sending e-mail
    def smtp_ready(self):
        s = self.cfg["smtp"]
        return bool(s["host"] and s["user"] and s["password"])

    def _smtp_send(self, to, code):
        s = self.cfg["smtp"]
        msg = EmailMessage()
        msg["Subject"] = "7ABA ARENA - your verification code: %s" % code
        msg["From"] = s.get("from") or ("7ABA ARENA <%s>" % s["user"])
        msg["To"] = to
        msg.set_content(
            "Salam!\n\nYour 7ABA ARENA verification code is:\n\n    %s\n\n"
            "It is valid for %d minutes. If you did not ask for it, ignore this e-mail.\n\n"
            "-- 7ABA ARENA, by Naoufal El Koraychy\n" % (code, self.cfg["code_ttl"] // 60))
        with smtplib.SMTP(s["host"], int(s["port"]), timeout=20) as srv:
            srv.starttls()
            srv.login(s["user"], s["password"])
            srv.send_message(msg)

    async def send_code(self, to, code):
        if not self.smtp_ready():
            log("[CODE] (no SMTP configured: console mode)  %s  ->  %s" % (to, code))
            return True
        try:
            await asyncio.get_running_loop().run_in_executor(None, self._smtp_send, to, code)
            log("[MAIL] code sent to", mask_email(to))
            return True
        except Exception as e:                                           # noqa
            log("[MAIL] FAILED:", repr(e))
            return False

    # ---------------------------------------------------------------- throttle
    def throttled(self, ip, kind="reg", limit=20, window=600):
        now = time.time()
        key = (ip, kind)
        hits = [t for t in self.ip_hits.get(key, []) if now - t < window]
        hits.append(now)
        self.ip_hits[key] = hits
        return len(hits) > limit

    # ---------------------------------------------------------------- snapshots
    def name_of(self, acct_id):
        r = self.db.account(acct_id)
        return r["username"] if r else "?"

    def party_members(self, acct_id):
        pid = self.party_of.get(acct_id)
        return self.parties[pid].members if pid else []

    def snapshot(self, acct_id):
        c = self.online.get(acct_id)
        if not c:
            return
        self.purge_invites()
        c.send("SNAP")
        c.send("ME", acct_id, self.name_of(acct_id))
        for f in self.db.friends(acct_id):
            fp = self.party_of.get(f)
            c.send("F", f, self.name_of(f), "1" if f in self.online else "0",
                   "1" if (fp and fp == self.party_of.get(acct_id)) else ("2" if fp else "0"))
        for r in self.db.requests_in(acct_id):
            c.send("RI", r, self.name_of(r))
        for r in self.db.requests_out(acct_id):
            c.send("RO", r, self.name_of(r))
        pid = self.party_of.get(acct_id)
        if pid:
            p = self.parties[pid]
            for m in p.members:
                c.send("PM", m, self.name_of(m), "1" if m == p.leader else "0")
        seen = set()
        for inv in self.invites:
            if inv["to"] == acct_id and inv["frm"] not in seen:
                seen.add(inv["frm"])
                c.send("PI", inv["frm"], self.name_of(inv["frm"]))
        c.send("END")

    def snapshot_many(self, ids):
        for i in set(ids):
            self.snapshot(i)

    def note(self, acct_id, text):
        c = self.online.get(acct_id)
        if c:
            c.send("NOTE", text)

    # ---------------------------------------------------------------- invites / party
    def purge_invites(self):
        now = time.time()
        keep, dropped = [], []
        for inv in self.invites:
            if inv["exp"] < now or inv["pid"] not in self.parties:
                dropped.append(inv)
            else:
                keep.append(inv)
        self.invites = keep
        return dropped

    def pending_for_party(self, pid):
        return len({i["to"] for i in self.invites if i["pid"] == pid})

    def leave_party(self, acct_id):
        pid = self.party_of.pop(acct_id, None)
        if not pid:
            return []
        p = self.parties.get(pid)
        if not p:
            return []
        if acct_id in p.members:
            p.members.remove(acct_id)
        affected = list(p.members)
        if len(p.members) <= 1:                                          # a party with 1 player does not exist
            for m in p.members:
                self.party_of.pop(m, None)
            self.parties.pop(pid, None)
            self.invites = [i for i in self.invites if i["pid"] != pid]
        elif p.leader == acct_id:
            p.leader = p.members[0]
        return affected

    def cmd_invite(self, c, args):
        me = c.acct
        tid = args[0].strip().upper() if args else ""
        if not ID_RE.match(tid) or tid == me:
            return c.send("ERR", "invite", "Invalid player ID")
        if not self.db.are_friends(me, tid):
            return c.send("ERR", "invite", "You can only invite your friends")
        if tid not in self.online:
            return c.send("ERR", "invite", "%s is offline" % self.name_of(tid))
        pid = self.party_of.get(me)
        if pid and tid in self.parties[pid].members:
            return c.send("ERR", "invite", "Already in your party")
        self.purge_invites()
        if pid:
            p = self.parties[pid]
            if len(p.members) + self.pending_for_party(pid) >= PARTY_MAX and not any(i["to"] == tid and i["pid"] == pid for i in self.invites):
                return c.send("ERR", "invite", "Party is full (max %d players)" % PARTY_MAX)
        else:
            p = Party(self.next_pid, me)
            self.next_pid += 1
            self.parties[p.id] = p
            self.party_of[me] = p.id
            pid = p.id
        self.invites = [i for i in self.invites if not (i["frm"] == me and i["to"] == tid)]
        self.invites.append({"frm": me, "to": tid, "pid": pid, "exp": time.time() + self.cfg["invite_ttl"]})
        c.send("OK", "invite", self.name_of(tid))
        self.note(tid, "%s invited you to a party!" % self.name_of(me))
        self.snapshot_many([me, tid] + self.parties[pid].members)

    def cmd_join(self, c, args):
        me = c.acct
        fid = args[0].strip().upper() if args else ""
        self.purge_invites()
        inv = next((i for i in self.invites if i["to"] == me and i["frm"] == fid), None)
        if not inv:
            return c.send("ERR", "join", "Invitation expired")
        p = self.parties.get(inv["pid"])
        if not p:
            return c.send("ERR", "join", "Party no longer exists")
        if len(p.members) >= PARTY_MAX:
            return c.send("ERR", "join", "Party is full (max %d players)" % PARTY_MAX)
        affected = self.leave_party(me)
        p = self.parties.get(inv["pid"])                                 # (it may have been dissolved when we left)
        if not p:
            return c.send("ERR", "join", "Party no longer exists")
        p.members.append(me)
        self.party_of[me] = p.id
        self.invites = [i for i in self.invites if not (i["to"] == me and i["pid"] == p.id)]
        c.send("OK", "join", self.name_of(fid))
        for m in p.members:
            if m != me:
                self.note(m, "%s joined the party" % self.name_of(me))
        self.snapshot_many(affected + p.members + [me])

    def cmd_refuse(self, c, args):
        me = c.acct
        fid = args[0].strip().upper() if args else ""
        n = len(self.invites)
        self.invites = [i for i in self.invites if not (i["to"] == me and i["frm"] == fid)]
        if len(self.invites) != n:
            self.note(fid, "%s declined your party invite" % self.name_of(me))
        c.send("OK", "refuse", "")
        self.snapshot_many([me, fid])

    def cmd_leave(self, c, args):
        me = c.acct
        affected = self.leave_party(me)
        c.send("OK", "leave", "")
        self.snapshot_many(affected + [me])

    def cmd_kick(self, c, args):
        me = c.acct
        tid = args[0].strip().upper() if args else ""
        pid = self.party_of.get(me)
        if not pid or self.parties[pid].leader != me:
            return c.send("ERR", "kick", "Only the party leader can kick")
        if tid == me or tid not in self.parties[pid].members:
            return c.send("ERR", "kick", "Not in your party")
        affected = self.leave_party(tid)
        self.note(tid, "You were removed from the party")
        c.send("OK", "kick", "")
        self.snapshot_many(affected + [me, tid])

    # ---------------------------------------------------------------- friends
    def cmd_addfriend(self, c, args):
        me = c.acct
        tid = args[0].strip().upper() if args else ""
        if not ID_RE.match(tid):
            return c.send("ERR", "addfriend", "Invalid ID  (example: 7A-K3F9Q2XM7)")
        if tid == me:
            return c.send("ERR", "addfriend", "That's your own ID :)")
        if not self.db.account(tid):
            return c.send("ERR", "addfriend", "No player with this ID")
        if self.db.are_friends(me, tid):
            return c.send("ERR", "addfriend", "Already your friend")
        if len(self.db.friends(me)) >= MAX_FRIENDS:
            return c.send("ERR", "addfriend", "Friend list is full")
        if self.db.has_request(tid, me):                                  # they already sent a request => become friends
            self.db.add_friends(me, tid)
            c.send("OK", "addfriend", "You are now friends with %s" % self.name_of(tid))
            self.note(tid, "%s accepted your friend request" % self.name_of(me))
        else:
            if self.db.has_request(me, tid):
                return c.send("ERR", "addfriend", "Request already sent")
            if len(self.db.requests_in(tid)) >= MAX_PENDING_IN:
                return c.send("ERR", "addfriend", "That player has too many pending requests")
            self.db.add_request(me, tid)
            c.send("OK", "addfriend", "Request sent to %s" % self.name_of(tid))
            self.note(tid, "%s sent you a friend request" % self.name_of(me))
        self.snapshot_many([me, tid])

    def cmd_accept(self, c, args):
        me = c.acct
        fid = args[0].strip().upper() if args else ""
        if not self.db.has_request(fid, me):
            return c.send("ERR", "accept", "Request not found")
        self.db.add_friends(me, fid)
        c.send("OK", "accept", self.name_of(fid))
        self.note(fid, "%s accepted your friend request" % self.name_of(me))
        self.snapshot_many([me, fid])

    def cmd_decline(self, c, args):
        me = c.acct
        fid = args[0].strip().upper() if args else ""
        self.db.del_request(fid, me)
        self.db.del_request(me, fid)                                      # (cancels a request that I sent)
        c.send("OK", "decline", "")
        self.snapshot_many([me, fid])

    def cmd_unfriend(self, c, args):
        me = c.acct
        fid = args[0].strip().upper() if args else ""
        self.db.remove_friends(me, fid)
        affected = []
        if self.party_of.get(me) and self.party_of.get(me) == self.party_of.get(fid):
            affected = self.leave_party(fid)
        c.send("OK", "unfriend", "")
        self.snapshot_many([me, fid] + affected)

    def cmd_rename(self, c, args):
        me = c.acct
        name = clean(args[0] if args else "", 40).strip()
        if not valid_username(name):
            return c.send("ERR", "rename", "Name: 3-20 letters, digits, space . _ -")
        if self.db.username_taken(name, me):
            return c.send("ERR", "rename", "This name is already taken")
        self.db.rename(me, name)
        c.send("OK", "rename", name)
        self.snapshot_many([me] + self.db.friends(me) + list(self.party_members(me)))

    # ---------------------------------------------------------------- auth
    def finish_auth(self, c, acct_id, token):
        old = self.online.get(acct_id)
        if old and old is not c:
            old.send("KICKED", "Logged in from another place")
            self.drop(old)
        c.acct, c.token = acct_id, token
        self.online[acct_id] = c
        self.db.touch(acct_id)
        c.send("AUTH", token, acct_id, self.name_of(acct_id))
        self.snapshot(acct_id)
        self.snapshot_many(self.db.friends(acct_id))                      # friends see me online
        log("[LOGIN]", acct_id, self.name_of(acct_id), "from", c.ip)

    async def cmd_reg(self, c, args, mode):
        if self.throttled(c.ip):
            return c.send("ERR", mode, "Too many tries. Wait a few minutes.")
        email = clean(args[0] if args else "", 254).strip()
        if not EMAIL_RE.match(email):
            return c.send("ERR", mode, "Invalid e-mail address")
        dom = email.rsplit("@", 1)[1].lower()
        allowed = [d.lower() for d in self.cfg["allowed_domains"]]
        if allowed and dom not in allowed:
            return c.send("ERR", mode, "Only Gmail accounts are allowed (@gmail.com)")
        en = norm_email(email)
        existing = self.db.by_email(en)
        username, want_id = "", ""
        if mode == "reg":
            if existing:
                return c.send("ERR", mode, "This Gmail already has an account - use LOGIN")
            username = clean(args[1] if len(args) > 1 else "", 40).strip()
            if not valid_username(username):
                return c.send("ERR", mode, "Name: 3-20 letters, digits, space . _ -")
            if self.db.username_taken(username):
                return c.send("ERR", mode, "This name is already taken")
            want_id = (args[2] if len(args) > 2 else "").strip().upper()
        else:
            if not existing:
                return c.send("ERR", mode, "No account with this Gmail - create one first")
        now = time.time()
        pend = self.pending.get(en)
        if pend and now - pend["last_sent"] < self.cfg["code_resend_wait"]:
            wait = int(self.cfg["code_resend_wait"] - (now - pend["last_sent"])) + 1
            return c.send("ERR", mode, "Wait %d s before asking for another code" % wait)
        code = "%06d" % secrets.randbelow(1000000)
        if not await self.send_code(email, code):
            return c.send("ERR", mode, "Could not send the e-mail. Try again later.")
        self.pending[en] = {"code_hash": hmac_code(en, code, self.salt), "exp": now + self.cfg["code_ttl"], "tries": 0,
                            "mode": mode, "username": username, "want_id": want_id, "last_sent": now, "email": email}
        c.send("CODE_SENT", mask_email(email))

    def cmd_verify(self, c, args):
        if self.throttled(c.ip, "verify", limit=60):
            return c.send("ERR", "verify", "Too many tries. Wait a few minutes.")
        email = clean(args[0] if args else "", 254).strip()
        code = clean(args[1] if len(args) > 1 else "", 12).strip()
        en = norm_email(email)
        pend = self.pending.get(en)
        if not pend or pend["exp"] < time.time():
            self.pending.pop(en, None)
            return c.send("ERR", "verify", "Code expired - ask for a new one")
        pend["tries"] += 1
        if pend["tries"] > self.cfg["code_max_attempts"]:
            self.pending.pop(en, None)
            return c.send("ERR", "verify", "Too many wrong codes - ask for a new one")
        if not hmac.compare_digest(pend["code_hash"], hmac_code(en, code, self.salt)):
            return c.send("ERR", "verify", "Wrong code (%d tries left)" % (self.cfg["code_max_attempts"] - pend["tries"]))
        self.pending.pop(en, None)
        if pend["mode"] == "reg":
            if self.db.by_email(en):
                return c.send("ERR", "verify", "This Gmail already has an account")
            if self.db.username_taken(pend["username"]):
                return c.send("ERR", "verify", "This name was just taken - choose another")
            want = pend["want_id"]
            acct_id = want if (ID_RE.match(want) and not self.db.id_exists(want)) else new_id(self.db.id_exists)
            self.db.create(acct_id, pend["email"], en, pend["username"])
            log("[NEW ACCOUNT]", acct_id, pend["username"], mask_email(pend["email"]))
        else:
            acct_id = self.db.by_email(en)["id"]
        token = secrets.token_hex(24)
        self.db.add_token(token, acct_id)
        self.finish_auth(c, acct_id, token)

    def cmd_resume(self, c, args):
        if self.throttled(c.ip, "resume", limit=120):
            return c.send("ERR", "resume", "Too many tries")
        token = clean(args[0] if args else "", 80)
        acct_id = self.db.token_account(token)
        if not acct_id:
            return c.send("ERR", "resume", "Session expired - log in again")
        self.finish_auth(c, acct_id, token)

    def cmd_logout(self, c, args):
        if c.token:
            self.db.del_token(c.token)
        self.drop(c, keep_socket=True)
        c.send("OK", "logout", "")

    # ---------------------------------------------------------------- connection lifecycle
    def drop(self, c, keep_socket=False):
        acct = c.acct
        if acct and self.online.get(acct) is c:
            del self.online[acct]
            affected = self.leave_party(acct)
            mine = [i for i in self.invites if i["frm"] == acct or i["to"] == acct]
            self.invites = [i for i in self.invites if i["frm"] != acct and i["to"] != acct]
            ids = affected + self.db.friends(acct) + [x for i in mine for x in (i["frm"], i["to"])]
            self.snapshot_many([i for i in ids if i != acct])
            log("[LOGOUT]", acct)
        c.acct = None
        c.token = None
        if not keep_socket:
            c.close()

    async def handle(self, reader, writer):
        c = Conn(reader, writer)
        try:
            while not c.closed:
                try:
                    raw = await asyncio.wait_for(reader.readline(), timeout=90)
                except (asyncio.TimeoutError, ConnectionError, asyncio.LimitOverrunError, ValueError):
                    break
                if not raw or len(raw) > MAX_LINE:
                    break
                now = time.time()
                if now - c.rate_t0 > 5:
                    c.rate_t0, c.rate_n = now, 0
                c.rate_n += 1
                if c.rate_n > 60:
                    break
                try:
                    parts = raw.decode("utf-8").rstrip("\r\n").split("\t")
                except UnicodeDecodeError:
                    continue
                await self.dispatch(c, parts[0], parts[1:])
        except Exception as e:                                           # noqa
            log("[ERR] connection:", repr(e))
        finally:
            self.drop(c)

    async def dispatch(self, c, cmd, args):
        if cmd == "HELLO":
            if args and args[0] != str(PROTO_VERSION):
                c.send("ERR", "hello", "Update your game (protocol %d needed)" % PROTO_VERSION)
                return
            c.hello = True
            return c.send("WELCOME", str(PROTO_VERSION), "7ABA ARENA server")
        if cmd == "PING":
            return c.send("PONG")
        if not c.hello:
            return c.send("ERR", "hello", "Say HELLO first")
        if cmd == "REG":
            return await self.cmd_reg(c, args, "reg")
        if cmd == "LOGIN":
            return await self.cmd_reg(c, args, "login")
        if cmd == "VERIFY":
            return self.cmd_verify(c, args)
        if cmd == "RESUME":
            return self.cmd_resume(c, args)
        if not c.acct:
            return c.send("ERR", cmd.lower(), "Not logged in")
        table = {"ADDFRIEND": self.cmd_addfriend, "ACCEPT": self.cmd_accept, "DECLINE": self.cmd_decline,
                 "UNFRIEND": self.cmd_unfriend, "INVITE": self.cmd_invite, "JOIN": self.cmd_join,
                 "REFUSE": self.cmd_refuse, "LEAVE": self.cmd_leave, "KICK": self.cmd_kick,
                 "RENAME": self.cmd_rename, "LOGOUT": self.cmd_logout, "SNAP": lambda cc, a: self.snapshot(cc.acct)}
        fn = table.get(cmd)
        if fn:
            fn(c, args)
        else:
            c.send("ERR", cmd.lower(), "Unknown command")

    async def housekeeping(self):
        while True:
            await asyncio.sleep(5)
            dropped = self.purge_invites()
            ids = [x for i in dropped for x in (i["frm"], i["to"])]
            if ids:
                self.snapshot_many(ids)
            now = time.time()
            for k in [k for k, v in self.pending.items() if v["exp"] < now]:
                del self.pending[k]



def lan_ip():
    """This PC's IP on the network (Wi-Fi/LAN/VPN) - nothing is actually sent (a UDP connect only resolves the route)"""
    import socket
    try:
        so = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        so.connect(("10.255.255.255", 1))
        ip = so.getsockname()[0]
        so.close()
        return ip
    except Exception:
        return "127.0.0.1"


def test_mail(to):
    """python3 arena_server.py --testmail you@gmail.com -> sends a test e-mail using config.json (checks that port 587 is open on the VPS)"""
    srv = Server(CFG)
    if not srv.smtp_ready():
        print("SMTP is not configured. Run --setup again.")
        return 1
    try:
        srv._smtp_send(to, "123456")
        print("OK: test e-mail sent to", to)
        return 0
    except Exception as e:                                              # noqa
        print("FAILED:", repr(e))
        print("If 'timed out' / 'unreachable' => the provider blocks port 587 (try port 465 or change VPS).")
        return 1


def setup_wizard():
    """python arena_server.py --setup   ->  asks for the game's Gmail, tests it, and writes config.json"""
    import getpass
    print("\n=== 7ABA ARENA server setup  (by Naoufal El Koraychy) ===\n")
    print("This Gmail account will send the verification codes to players. Use a new Gmail account for the game (not your personal one).")
    print("2-Step Verification must be enabled, and you need an App password:  https://myaccount.google.com/apppasswords\n")
    user = input("Game Gmail (ex: 7aba.arena@gmail.com): ").strip()
    pw = getpass.getpass("App password (16 letters; typing is hidden, just paste it): ").replace(" ", "").strip()
    port = input("Port [%d]: " % DEFAULTS["port"]).strip() or str(DEFAULTS["port"])
    print("\nTesting the connection to Gmail...")
    try:
        with smtplib.SMTP("smtp.gmail.com", 587, timeout=20) as srv:
            srv.starttls()
            srv.login(user, pw)
            msg = EmailMessage()
            msg["Subject"] = "7ABA ARENA server test"
            msg["From"] = user
            msg["To"] = user
            msg.set_content("It works! Your 7ABA ARENA server can send verification codes.")
            srv.send_message(msg)
        print("OK! A test e-mail was sent to you (check the inbox of %s)." % user)
    except Exception as e:                                              # noqa
        print("\nFAILED: %r\nCheck that: the Gmail address is correct, 2-Step Verification is enabled, and you used the App password (not the normal password)." % (e,))
        print("config.json was not written. Try again: python arena_server.py --setup")
        return 1
    path = os.path.join(HERE, "config.json")
    cfg = {"port": int(port), "require_email": True, "allowed_domains": ["gmail.com", "googlemail.com"],
           "smtp": {"host": "smtp.gmail.com", "port": 587, "user": user, "password": pw, "from": "7ABA ARENA <%s>" % user}}
    with open(path, "w", encoding="utf-8") as f:
        json.dump(cfg, f, indent=2)
    print("\nSaved: %s\nNow start the server (start_server.bat). Do not share config.json with anyone (it contains the password)." % path)
    return 0


async def main():
    srv = Server(CFG)
    if CFG.get("require_email") and not srv.smtp_ready():
        log("STOP: require_email=true but SMTP is not working. Run:  python3 arena_server.py --setup")
        return
    server = await asyncio.start_server(srv.handle, CFG["host"], CFG["port"], limit=2 * MAX_LINE)
    asyncio.get_running_loop().create_task(srv.housekeeping())
    log("7ABA ARENA server (by Naoufal El Koraychy) listening on %s:%d" % (CFG["host"], CFG["port"]))
    log("e-mail: %s" % ("SMTP %s as %s" % (CFG["smtp"]["host"], CFG["smtp"]["user"]) if srv.smtp_ready()
                        else "NOT configured -> verification codes are printed HERE (console mode)"))
    log("allowed e-mail domains:", CFG["allowed_domains"] or "any")
    ip = lan_ip()
    log("-" * 60)
    log("SAME PC (solo test) ........ 127.0.0.1:%d" % CFG["port"])
    log("SAME Wi-Fi / VPN friends ... %s:%d   (Radmin VPN / Tailscale IP if you use one)" % (ip, CFG["port"]))
    log("OVER THE INTERNET .......... your PUBLIC IP : %d  (needs router port-forward, or a VPS)" % CFG["port"])
    log("Friends type that address in the game: ONLINE -> SERVER ADDRESS -> CONNECT")
    log("-" * 60)
    async with server:
        await server.serve_forever()


if __name__ == "__main__":
    if "--setup" in sys.argv:
        sys.exit(setup_wizard())
    if "--testmail" in sys.argv:
        i = sys.argv.index("--testmail")
        sys.exit(test_mail(sys.argv[i + 1] if i + 1 < len(sys.argv) else ""))
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        pass
