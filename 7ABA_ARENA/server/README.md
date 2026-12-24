# 7ABA ARENA online server

A single Python 3.8+ program (`arena_server.py`) with **no third-party packages**. It handles Gmail-verified accounts, player IDs, friend requests and parties. Data is stored in SQLite (`arena.db`).

## 1) Run it locally
Windows: double-click `start_server.bat` (Linux/macOS: `./start_server.sh`). Gmail setup: `setup_server.bat` (or `python arena_server.py --setup`).

Without a config the server runs in **console mode**: verification codes are printed in the server window instead of being emailed. That is fine for testing. Then start `arena.exe` → **ONLINE**; it connects to `127.0.0.1:7878`.

## 2) Send verification codes by Gmail (SMTP)
1. Create a Gmail account dedicated to the game (for example `7aba.arena.game@gmail.com`).
2. Turn on 2-Step Verification, then create an App Password at https://myaccount.google.com/apppasswords.
3. Copy `config.example.json` to `config.json` and fill it in (or run `--setup`, which does this for you and sends a test email).
4. Or use environment variables: `ARENA_SMTP_HOST`, `ARENA_SMTP_USER`, `ARENA_SMTP_PASS`, `ARENA_PORT`.

Never commit `config.json`; it contains the app password.

## 3) Let friends connect over the Internet
- The server must be running on an always-on PC or VPS (a cheap VPS is best). Open port **7878/TCP** (router port-forward or firewall).
- Players put `YOUR_IP:7878` in `server.txt` next to `arena.exe`, or run `arena.exe --server IP:7878`.

## Rules
- Gmail accounts only (`a.b.c+x@gmail.com` counts as `abc@gmail.com`, so one Gmail = one account). Configurable with `allowed_domains`.
- The player ID (`7A-XXXXXXXXX`) is generated once and never changes. Names are unique.
- Friend requests: one player sends an ID, the other accepts. If both send each other a request, they become friends immediately.
- Party: any member can invite an online friend; maximum **4**; the leader can kick. A party with a single member dissolves.
- Invitations expire after 120 seconds. Verification codes last 10 minutes and allow 5 attempts.

## Protocol (if you want to write another client)
TCP, one message per line, fields separated by TAB. `HELLO 1` → `WELCOME`. `REG email name [id]` / `LOGIN email` → `CODE_SENT`; `VERIFY email code` → `AUTH token id name`; `RESUME token`; `ADDFRIEND / ACCEPT / DECLINE / UNFRIEND id`; `INVITE / JOIN / REFUSE / KICK id`; `LEAVE`, `RENAME name`, `LOGOUT`.
The server sends `SNAP ... END` blocks (ME / F / RI / RO / PM / PI) and `NOTE text`.

## Security (current state)
The connection has **no TLS** (plain TCP): the verification code and the session token can be read by someone on the same network. That is acceptable for a small game with friends; for a public launch, put the server behind a TLS proxy (stunnel / nginx stream) and add TLS to the client. Codes are hashed (HMAC), tokens are hashed in the database, and requests are rate-limited.
