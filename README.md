# Own Projects

My personal projects, games and experiments. I keep adding new ones here.

| Project | Description |
|---|---|
| [7ABA ARENA](7ABA_ARENA/) | Tron-style light-bike game in C + raylib, with an online mode (Python server). |
| [Zero Trust Platform](#zero-trust-platform) | My contribution to a university team project on secure web access and audit trails. |
| [THE APARTMENTS](the-apartments/) | A Roblox hangout and roleplay game for meeting people and chatting across languages. |

## Zero Trust Platform

My contribution covered four parts of this university team project.

1. **Docker Compose.** I configured PHP–Apache, MySQL, and Mailpit. A fresh MySQL volume loads the team's SQL schema and roles automatically.
2. **Risk-based login.** I connected the team's existing Zero Trust engine to login through `RiskEvaluatorInterface`, using roles from MySQL. Expired sessions receive `DENY`.
3. **Trusted devices.** I added an `HttpOnly` cookie backed by a hashed token. A new device or an additional verification decision requires a six-digit email code, valid for five minutes with three attempts.
4. **Audit trail.** I implemented HMAC-SHA256 through `AuditLoggerInterface` and added a verification page for accounts with the `audit.read` permission. The audit key is supplied through `.env`.

**Tests.** GitHub Actions started the Docker stack and checked the SQL setup, login and session expiration, email verification, and detection of audit log changes.

[Watch my presentation (MP4)](zero-trust-platform/presentation-naoufal-el-koraychy.mp4?raw=1)

[Browse my source code](zero-trust-platform/source/) · [Read my changes to shared files](zero-trust-platform/source/integration-excerpts.md)

(c) Naoufal El Koraychy
