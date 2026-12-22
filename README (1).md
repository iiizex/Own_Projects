# 7ABA ARENA - Online server  (accounts + friends + party)
Game & server by **NAOUFAL EL KORAYCHY**

Server wa7d b Python (3.8+), **bla ay package** (ghir stdlib). Kay-dir: compte b Gmail (code dyal verification), ID dyal kol la3ib,
friend requests, w party (max **4** players) b invitations.

## 1) Tchghil (test f PC dyalek)
Windows: double-click `start_server.bat`  (Linux/mac: `./start_server.sh`).  Setup dyal Gmail: `setup_server.bat` (aw `python arena_server.py --setup`).
**Chre7 kamel b darija: `../HOSTING_GUIDE.md`**
Bla config, l-server kaykhdem f **console mode**: l-code dyal verification **kay-tbna f had l-console** (ma-kay-sift-ch e-mail).
Mzyan bach t-jreb. Ba3d tchghil l-l3ba: `arena.exe` -> **ONLINE** (kat-connecta l `127.0.0.1:7878`).

## 2) Bach kay-sift l-code l Gmail dyal l-la3bin (SMTP)
1. Sawb Gmail jdid khass b l-l3ba (mital `7aba.arena.game@gmail.com`).
2. Fih: *Google Account -> Security -> 2-Step Verification* (activih) -> *App passwords* -> sawb password (16 7rouf).
3. Nsakh `config.example.json` b smiya `config.json` w 7ot l-ma3lomat:
```json
{ "port": 7878,
  "allowed_domains": ["gmail.com", "googlemail.com"],
  "smtp": { "host": "smtp.gmail.com", "port": 587, "user": "7aba.arena.game@gmail.com", "password": "xxxx xxxx xxxx xxxx" } }
```
(aw b environment: `ARENA_SMTP_HOST`, `ARENA_SMTP_USER`, `ARENA_SMTP_PASS`, `ARENA_PORT`.)  Ma-t-uploadi-ch `config.json` l GitHub!

## 3) Bach s7abek mn Internet y-dkhlo
* Server khassu ykoun f PC/VPS dima khddam (VPS rkhis = lmoufadal). Fto7 port **7878/TCP** (router port-forward aw firewall).
* L-la3bin y-7ellou `server.txt` janb `arena.exe` w y-7otto fih: `IP_DYALEK:7878`  (aw `arena.exe --server IP:7878`).
* Database: `arena.db` (SQLite) f nafs dossier. Sir 3liha backup.

## Qwanin
* Gmail bs (kay-t-7asb `a.b.c+x@gmail.com` = `abc@gmail.com`, ma-ymken-ch joj comptes b nafs Gmail). Bddel f `allowed_domains`.
* L-ID (`7A-XXXXXXXXX`) kay-t-generea mrra wa7da w ma-kay-tbddl-ch. L-smiya unique.
* Friend request: wa7ed y-3ti l-ID, l-akhor y-accepti. Ila joj tlbo b3ad (A tlb B w B tlb A) kay-wlliw sa7ab mn dghya.
* Party: kol member y9der y-invity **friend online**; max **4**; leader y9der y-kicki. Ila b9a 1 la3ib f party, kat-t-7ell.
* Invitation kat-fni mn ba3d 120 tanya.  Code verification: 10 d9a2e9, 5 mo7awalat.

## Protocol (ila bghiti dir client okhr)
TCP, ster = message, l-7a9ol mfrqin b TAB.  `HELLO 1` -> `WELCOME`.  `REG email name [id]` / `LOGIN email` -> `CODE_SENT`;  `VERIFY email code` -> `AUTH token id name`;
`RESUME token`;  `ADDFRIEND/ACCEPT/DECLINE/UNFRIEND id`;  `INVITE/JOIN/REFUSE/KICK id`, `LEAVE`, `RENAME name`, `LOGOUT`.
Server kay-sift `SNAP ... END` (ME / F / RI / RO / PM / PI) w `NOTE text`.

## Securité (7ala l-7aliya)
Connexion **bla TLS** (TCP 3adi): l-code w l-token ymkn y-chofhom chi wa7ed 3la nafs chabaka. Mzyan l-l3ba s8ira m3a s7abek; ila bghiti l-launch l l-3am,
7ot l-server wra proxy TLS (stunnel / nginx stream) w zid TLS f l-client. L-codes mhachiyin (HMAC), l-tokens mhachiyin f DB, w kayn rate-limit.
