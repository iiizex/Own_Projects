# Running the 7ABA ARENA server 24/7 on a free VPS with Gmail SMTP

This covers two things:
1. Sending the verification code to the player's email.
2. Keeping the server online all the time (party rooms of up to 4 players).

---

## Part 1 — Gmail SMTP

> Without SMTP the server runs in console mode and prints the code in its own window.

1. Create a new Gmail account for the game (for example `7aba.arena@gmail.com`), not your personal one.
2. https://myaccount.google.com/security → **2-Step Verification** → turn it on.
3. https://myaccount.google.com/apppasswords → name it `7aba` → **Create**. You get 16 characters (`REPLACE_WITH_YOUR_PASSWORD`); copy them, they are shown once. If "App passwords" is missing, 2-Step Verification is not enabled yet.
4. Run the wizard on your PC or on the VPS:
   ```
   cd server
   python3 arena_server.py --setup        (Windows: setup_server.bat)
   ```
   It asks for the Gmail, App Password and port, sends a test email and writes `config.json` with `"require_email": true`, so the server refuses to start if SMTP is broken.
5. Test later with: `python3 arena_server.py --testmail YOU@gmail.com`
6. `config.json` contains the password. Never share it and never put it on GitHub, Drive or in a zip.

---

## Part 2 — Free VPS

### Choice: Oracle Cloud "Always Free"
- Always-free compute (not a trial): two AMD `VM.Standard.E2.1.Micro` (1 GB RAM) or an Ampere A1 (up to 2 OCPU / 12 GB, arm64). Python runs on both.
- A Visa/Mastercard is required for verification (small temporary hold).
- Port 25 is blocked, 587 works. The server uses 587.
- Oracle may reclaim idle VMs (CPU/network under 20% for 7 days). Back up `arena.db` from time to time (`scp`).

Plan B: **Google Cloud e2-micro** (free tier in some US regions, card required; ports 587 and 465 open, 25 blocked).
Plan C (no card): run the server on your PC with Tailscale/Radmin VPN (see `HOSTING_GUIDE.md`).

### Step by step (Oracle)
1. https://www.oracle.com/cloud/free/ → **Start for free**. Pick the home region carefully (for example Frankfurt or Paris); it cannot be changed later.
2. **Compute → Instances → Create instance**
   - Image: **Ubuntu 22.04** (or 24.04)
   - Shape: **VM.Standard.E2.1.Micro** (Always Free). If you get "Out of capacity", try A1 Flex with 2 OCPU / 12 GB.
   - Networking: assign a public IPv4 address.
   - SSH keys: generate a key pair and download the private key.
   - **Create**. After 1–2 minutes you get a public IP (for example `152.70.x.x`).
3. Open port 7878: Instance → Subnet → Default Security List → **Add Ingress Rules** — Source CIDR `0.0.0.0/0`, protocol **TCP**, destination port **7878**.
4. Connect (PowerShell):
   ```
   ssh -i C:\Users\YOU\Downloads\ssh-key-xxxx.key ubuntu@152.70.x.x
   ```
5. Copy the server to the VPS (from your PC, in the project folder):
   ```
   scp -i C:\...\ssh-key-xxxx.key -r server ubuntu@152.70.x.x:~/server
   ```
6. On the VPS:
   ```
   cd ~/server
   python3 arena_server.py --setup        # Gmail + App Password (Part 1)
   sudo sh install_vps.sh                 # installs the service and opens port 7878
   ```
   `install_vps.sh` copies the server to `/opt/7aba/server`, creates a `systemd` service (restarts after crashes and reboots) and opens port 7878 in Ubuntu's iptables.
7. Check:
   ```
   systemctl status arena              # active (running)
   journalctl -u arena -f              # live logs
   sudo -u arena python3 /opt/7aba/server/arena_server.py --testmail YOU@gmail.com
   ```
   From your PC: `Test-NetConnection 152.70.x.x -Port 7878` should show `TcpTestSucceeded : True`.
8. In the game: ONLINE → SERVER ADDRESS = `152.70.x.x:7878` → CONNECT. For friends, put that address in `server.txt` next to `arena.exe`.

### Troubleshooting
| Cause | Fix |
|---|---|
| `TcpTestSucceeded : False` | Security List rule (step 3) missing, or `install_vps.sh` did not run |
| `--testmail` times out | the provider blocks port 587; use another VPS |
| `Application-specific password required` | use an App Password (Part 1) |
| Code does not arrive | check Spam; `journalctl -u arena` shows `[MAIL] FAILED` |
| Server stopped | `sudo systemctl restart arena` |

## Matchmaking / 4 players
The server is authoritative: party maximum **4** (with pending invitations), invitations last 120 s, 60 friends maximum. Everything is held in RAM and SQLite (`arena.db`); a 1 GB micro VPS is enough for a large number of friends.
Backup: `scp -i KEY ubuntu@IP:/opt/7aba/server/arena.db .`

## Honest notes
- There is no TLS: verification codes are not encrypted on the network (emails use STARTTLS). Fine for a school project; add TLS for production.
- Gmail limits the number of emails per day (about 500), which is plenty for a demo.
