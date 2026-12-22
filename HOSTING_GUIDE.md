# Kifach t-sawb "server" l 7ABA ARENA  (chre7 b8it)
Game by **NAOUFAL EL KORAYCHY**

## Chno howa l-"server"?
Mashi chi 7aja mn Internet: howa **programme sghir** (`server/arena_server.py`) li kaykhdem f **PC wa7d** (smmih l-HOST - ghaliban PC dyalek).
Kay-7ffed l-comptes, l-friends w l-parties. Kol la3ib (nta w s7abek) kay-connecti l had l-programme b **adresse** bhal `192.168.1.20:7878`.
Ila l-PC dyal l-host mtfay aw l-programme msdod => ma-kayn 7ta login. (Daba l-comptes kay-b9aw f `server/arena.db`.)

## 1) Mra wa7da: install Python
https://www.python.org/downloads/  -> mni t-installi **7ot 3alama 3la "Add python.exe to PATH"**.

## 2) Mra wa7da: Gmail dyal l-l3ba (bach l-codes y-wslo l Gmail dyal s7abek)
1. Sawb **Gmail jdid** khass b l-l3ba (mital `7aba.arena@gmail.com`) - mashi Gmail dyalek.
2. F had Gmail: *Manage your Google Account -> Security -> 2-Step Verification* (f3lha), mn ba3d https://myaccount.google.com/apppasswords -> sawb "App password" (16 7rouf).
3. F dossier `server/` **double-click 3la `setup_server.bat`**: kat-ktb Gmail + App password, kat-jrrb w kat-sift lik email test. Ila nj7at kat-sawb `config.json`.
   (Bla had l-khotwa l-server kaykhdem ghir f "console mode": l-code kay-tbna f l-fenetra dyal l-server w ma-kaywslch l Gmail.)

## 3) Kol mra bghiti tl3b online: chghl l-server
**Double-click 3la `server/start_server.bat`**.  Fenetra sawda kat-t7ell w kat-kteb l-adresses.  **Khlliha m7loula** (ila sddity l-fenetra, l-server ytfa).
Ila Windows swlk 3la Firewall: **Allow access** (Private networks).

## 4) Kifach s7abek y-wslo l-server dyalek  (khtar wa7da)
| Tari9a | Sahla? | Kifach |
|---|---|---|
| **A. VPN dial l3b (Radmin VPN / Tailscale)** | Sahla bzaf, mjjanya, **bla router** | Nta w s7abek t-installiw **Radmin VPN** (aw Tailscale), tdkhlo l nafs chabaka. Radmin kay-3tik IP bhal `26.x.x.x` -> adresse = `26.x.x.x:7878`. |
| **B. Nafs Wi-Fi / dar** | Sahla | Adresse = li kat-tbayn f l-server b "SAME Wi-Fi", bhal `192.168.1.20:7878`. |
| **C. Internet 3adi (port forwarding)** | Moutawassita | F router: **port forwarding** 7878/TCP -> IP dyal l-PC. Adresse = IP public dyalek (9lleb "what is my IP") `:7878`. Ila l-ISP 3tak IP machi public (CGNAT) => ma-ykhdemch, khdem A. |
| **D. VPS (server dima khddam)** | Lmoufadal l l-3am | Tkri VPS sghir (Linux). Nsskh dossier `server/`, **`python3 arena_server.py`** (aw `./start_server.sh`), w 7ot f `server.txt` IP dyalo. L-PC dyalek ma-bqach khassu y-bqa mfhoul. |

> Tunnels bhal playit.gg: l-TCP imken ykoun b "Premium" - jrrbha ila bghiti walakin ma-d-damnach.

## 5) F l-l3ba (nta w s7abek)
1. `arena.exe` -> **ONLINE**.
2. F **SERVER ADDRESS** (lymen) kteb adresse dyal l-host -> **CONNECT**. (Kat-t-sjjl f `server.txt`, mra wa7da ghir.)
   Tip: 9bl ma-tsift l-zip l s7abek, 7ot adresse f `server.txt` (satr wa7d, bhal `26.12.34.56:7878`) w ma-y7tajouch ydirou walo.
3. **CREATE ACCOUNT**: Gmail + smiya -> **CREATE & SEND CODE** -> chouf Gmail (w Spam) -> kteb l-code -> **VERIFY**.
4. L-ID dyalek: **ONLINE -> YOUR ID -> COPY**. 3tih l-s7abek, howa y-kteb-ha f "ADD A FRIEND" -> **SEND REQUEST**. Nta tqbl mn **INBOX** (aw mn l-popup li kay-tl3 f l-menu).
5. Party: **INVITE** 7da friend online (max 4). Howa kay-tl3lo popup **JOIN PARTY** f ay menu.

## Mchakil
* *"Can't reach the server"*: l-server ma-khddamch, adresse ghalta, firewall, aw (C) port forwarding ma-t-dar-ch.
* *Code ma-wslch*: chouf Spam; f l-server chouf ila kayn "[MAIL] FAILED"; 3awd `setup_server.bat`.
* *"Only Gmail accounts are allowed"*: l-email khass ykoun `@gmail.com`.
