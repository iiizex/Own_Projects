# 7ABA ARENA - Server 24/7 3la VPS mjani + Gmail SMTP (step by step)

Hadchi kay-7ell 2 mochkilat:
1. **L-code ysift l-email dyal l-player** (machi f terminal).
2. **L-server ykhdem 24/7** 3la VPS, w ay wa7ed f l-3alam y-connecta (matchmaking 4 players max, rooms dyal party).

---------------------------------------------------------------------

## PARTIE 1 - Gmail SMTP (l-codes kaywslo l Gmail dyal l-player)

> F terminal kat-bqa tban l-code **ghir ila SMTP ma-mconfigurich** ("console mode"). Mli t-configuri SMTP, l-code kaysift l email w ma-kaybanch f terminal.

1. **Dir Gmail jdid dyal l-game** (ex: `7aba.arena@gmail.com`). Matkhdemch Gmail dyalk chakhsi.
2. Dkhl 3la https://myaccount.google.com/security -> **2-Step Verification** -> sir 3liha (dir telephone).
3. Mn b3d, sir l https://myaccount.google.com/apppasswords
   - Smiya: `7aba` -> **Create** -> kay-3tik **16 7rouf** (xxxx xxxx xxxx xxxx). Nsakhha, ma-kat-banch 3awtani.
   - Ila ma-kaynach "App passwords": 2-Step Verification mazal ma-mfe3lach.
4. L-wizard (3la l-PC wla 3la VPS):
   ```
   cd server
   python3 arena_server.py --setup        (Windows: setup_server.bat)
   ```
   Kay-swlk: Gmail, App password, port. Kay-jrrb-ha w kay-sift lik email test, w kay-ktb `config.json`
   b `"require_email": true` => ila SMTP ma-khdemch, **l-server ma-ytlaqch** (ma-ykounch code f terminal).
5. Test mn b3d: `python3 arena_server.py --testmail TON@gmail.com`
6. **`config.json` fih l-password: ma-t-sharich-ho, ma-t7ot-hch f GitHub/Drive/zip.**

---------------------------------------------------------------------

## PARTIE 2 - VPS mjani

### Chno khtart: Oracle Cloud "Always Free"
- Compute mjani dima (machi trial): 2 VM AMD `VM.Standard.E2.1.Micro` (1 GB RAM) **wla** Ampere A1 (2 OCPU / 12 GB RAM, arm64). Python kaykhdem f joj.
- Khassk **carte bancaire Visa/Mastercard** (verification, kay-dir hold sghir). Ila ma-3ndekch carte, rah Oracle kay-refuser: chouf "Plan B" t7t.
- **Port 25 mblocki, 587 khdam**. L-server kay-st3ml 587 => OK.
- **Ta7dir:** Oracle momkin y-7ayyd VM ila kant idle bezzaf (CPU/network < 20% 3la 7 jours). Dir backup dyal `arena.db` mn wa9t l-wa9t (`scp`) w mchi mskhra 3la had VPS l-chi 7aja mohimma.

Plan B: **Google Cloud e2-micro** (free tier fi US regions, carte bancaire darouri) - port 587 w 465 maftou7in, 25 mblocki.
Plan C (ma-kaynch carte): khdem l-server f PC dyalk m3a **Tailscale/Radmin VPN** (chof HOSTING_GUIDE.md).

### Step by step (Oracle)
1. https://www.oracle.com/cloud/free/ -> **Start for free** -> inscription (Region: ghir kherr kherr, ex Frankfurt/Paris; **ma-t-bdlch-ha men b3d**).
2. **Compute -> Instances -> Create instance**
   - Image: **Ubuntu 22.04** (wla 24.04)
   - Shape: **VM.Standard.E2.1.Micro** (Always Free eligible). Ila "Out of capacity", jrrb A1 Flex 2 OCPU/12 GB.
   - Networking: **Assign a public IPv4 address** = Yes.
   - SSH keys: **Generate a key pair** -> **telecharger** `ssh-key-....key` (private) - ma-tfqdhach.
   - **Create**. 3and 1-2 min, kat-ban lik **Public IP** (ex `152.70.x.x`).
3. **7ell port 7878 f Oracle** (Security List):
   Instance -> **Subnet** -> **Default Security List** -> **Add Ingress Rules**:
   Source CIDR `0.0.0.0/0` - IP Protocol **TCP** - Destination Port Range **7878**.
4. **Connecte b SSH** (Windows 10/11, PowerShell):
   ```
   ssh -i C:\Users\TOI\Downloads\ssh-key-xxxx.key ubuntu@152.70.x.x
   ```
5. **Sift l-server l VPS** (mn PC dyalk, PowerShell, f dossier dyal project):
   ```
   scp -i C:\...\ssh-key-xxxx.key -r server ubuntu@152.70.x.x:~/server
   ```
6. **F VPS** (SSH):
   ```
   cd ~/server
   python3 arena_server.py --setup        # Gmail + App password (Partie 1)
   sudo sh install_vps.sh                 # kay-installi service w kay-7ell firewall 7878
   ```
   `install_vps.sh` kay-dir: copie l `/opt/7aba/server`, service `systemd` (kay-tlaq b7di mn b3d reboot w crash), 7ell port 7878 f iptables dyal Ubuntu.
7. **Tests:**
   ```
   systemctl status arena              # active (running)
   journalctl -u arena -f              # logs live
   sudo -u arena python3 /opt/7aba/server/arena_server.py --testmail TON@gmail.com
   ```
   Mn PC dyalk: `Test-NetConnection 152.70.x.x -Port 7878` => `TcpTestSucceeded : True`.
8. **F l-game**: ONLINE -> SERVER ADDRESS = `152.70.x.x:7878` -> CONNECT.
   L-distribution: 7ot f `server.txt` (jenb arena.exe) `152.70.x.x:7878` => l-players ma-ykhassom ydirou walou.

### Mochkil w 7ell
| Sbab | 7ell |
|---|---|
| `TcpTestSucceeded : False` | Security List (step 3) naqs, wla `install_vps.sh` ma-tchghalch |
| `--testmail` timeout | provider kay-bloki 587 -> bddel VPS |
| `Application-specific password required` | ma-st3mlt-ch App password (Partie 1) |
| Code ma-wsslch | chouf Spam; `journalctl -u arena` ytl3 `[MAIL] FAILED` |
| Server wqf | `sudo systemctl restart arena` |

## Matchmaking / 4 players
L-server authoritative: party max **4** (m3a invitations pending), invitation kat-dom 120s, 60 friend max. Kolchi f RAM + SQLite (`arena.db`): VPS micro (1 GB) kaykfi l 3adad kbir dyal sa7ab.
Backup:  `scp -i KEY ubuntu@IP:/opt/7aba/server/arena.db .`

## Moulahada sa7i7a
- **Ma-kayn TLS**: les codes dyal login ma-kaymchiw mchaffrin f l-reseau (e-mail kayt-sift b STARTTLS). Mzyan l projet scolaire; f production zid TLS.
- Gmail 3ndou limit dyal 3adad d l-emails f nhar (~500). Kafi l demo.
