# Zero Trust Platform — my source code

This folder contains the files I added to a university team project and [excerpts of my changes to shared files](integration-excerpts.md). The Docker, PHP, SQL and workflow files are reproduced from my contribution so they can be reviewed together. They depend on the team's existing application and database schema.

| Area | Files |
|---|---|
| Docker | [Compose](compose.yaml), [Dockerfile](Dockerfile), [Apache configuration](docker/apache.conf), [environment example](.env.example) |
| Zero Trust login | [Risk evaluator](includes/risk_evaluator.php), [login and session excerpts](integration-excerpts.md#authauthenticatephp) |
| Trusted devices | [Device and code handling](includes/auth_verification.php), [verification form](auth/verifier.php), [SQL migration](database/nfl_appareils.sql) |
| Audit | [HMAC logger](includes/audit_logger.php), [verification page](audit/verifier.php), [historical audit migration](database/nfl_ancrer_audit.php) |
| Tests | [GitHub Actions workflow](.github/workflows/docker-compose.yml), [integration test script](.github/scripts/test-connexion.sh) |
