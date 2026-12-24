# Hosting the 7ABA ARENA server

Game by **Naoufal El Koraychy**.

## What the server is
A small program (`server/arena_server.py`) that runs on one machine (the host, usually your own PC). It stores accounts, friends and parties. Every player (you and your friends) connects to it using an address like `192.168.1.20:7878`. If the host PC is off or the program is closed, nobody can log in. Accounts are kept in `server/arena.db`.

## 1) Install Python (once)
https://www.python.org/downloads/ — tick **Add python.exe to PATH** during setup.

## 2) Set up Gmail for the game (once)
1. Create a new Gmail account just for the game (for example `7aba.arena@gmail.com`), not your personal one.
2. In that account: *Manage your Google Account → Security → 2-Step Verification* (turn it on), then https://myaccount.google.com/apppasswords to create a 16-character App Password.
3. In `server/`, double-click `setup_server.bat`. It asks for the Gmail and the App Password, sends a test email and writes `config.json`.
   Without this step the server runs in console mode: codes appear in the server window and are not emailed.

## 3) Start the server
Double-click `server/start_server.bat`. A black window opens and lists the addresses. Keep it open. If Windows asks about the firewall, choose **Allow access** (private networks).

## 4) How friends reach your server (pick one)
| Option | Difficulty | How |
|---|---|---|
| **A. Gaming VPN (Radmin VPN / Tailscale)** | easy, free, no router setup | Everyone installs Radmin VPN (or Tailscale) and joins the same network. The address is the VPN IP, for example `26.x.x.x:7878`. |
| **B. Same Wi-Fi / same house** | easy | Use the address the server prints for "SAME Wi-Fi", for example `192.168.1.20:7878`. |
| **C. Internet with port forwarding** | medium | Forward port 7878/TCP on your router to the host PC. The address is your public IP (search "what is my IP") plus `:7878`. Does not work behind CGNAT; use A instead. |
| **D. VPS (always on)** | best for a long run | Rent a small Linux VPS, copy `server/`, run `python3 arena_server.py` (or `./start_server.sh`) and use its IP. See `VPS_GUIDE.md`. |

## 5) In the game (you and your friends)
1. Start `arena.exe` → **ONLINE**.
2. Type the host address in **SERVER ADDRESS** → **CONNECT**. It is saved to `server.txt`. When you send the game to friends, put the address in `server.txt` (one line, like `26.12.34.56:7878`) so they do not have to type it.
3. **CREATE ACCOUNT**: Gmail + username → **CREATE & SEND CODE** → check Gmail (and Spam) → enter the code → **VERIFY**.
4. Your ID: **ONLINE → YOUR ID → COPY**. Send it to a friend; they enter it under **ADD A FRIEND** → **SEND REQUEST**. Accept in the **INBOX** (or from the popup in the menu).
5. Party: **INVITE** an online friend (max 4). They get a **JOIN PARTY** popup.

## Troubleshooting
- *"Can't reach the server"*: the server is not running, the address is wrong, the firewall blocks it, or (option C) port forwarding is not set up.
- *Code never arrives*: check Spam; look for `[MAIL] FAILED` in the server window; run `setup_server.bat` again.
- *"Only Gmail accounts are allowed"*: the email must end with `@gmail.com`.
