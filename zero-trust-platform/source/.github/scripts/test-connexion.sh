set -euo pipefail

docker compose exec -T web php security/test_zero_trust_engine.php
docker compose exec -T web php <<'PHP'
<?php
require 'includes/bootstrap.php';

$nfl_maintenant = time();
$nfl_identite = ['role' => 'auditor', 'status' => 'active'];
$nfl_contexte = ['session' => [
    'authenticated' => true,
    'created_at' => $nfl_maintenant,
    'last_activity' => $nfl_maintenant,
    'expires_at' => $nfl_maintenant + 60,
]];
$nfl_evaluateur = nfl_evaluateur_risque();
if (!$nfl_evaluateur->isAllowed($nfl_identite, $nfl_contexte, 'auth.login')
    || $nfl_evaluateur->isAllowed($nfl_identite, $nfl_contexte, 'audit.read')) {
    exit(1);
}
$nfl_contexte['activite_suspecte'] = true;
if ($nfl_evaluateur->isAllowed($nfl_identite, $nfl_contexte, 'auth.login')) {
    exit(1);
}
$nfl_contexte['activite_suspecte'] = false;
$nfl_contexte['session']['expires_at'] = $nfl_maintenant;
if ($nfl_evaluateur->isAllowed($nfl_identite, $nfl_contexte, 'auth.session')) {
    exit(1);
}

query('INSERT INTO auth_users (full_name, email, password_hash, role_id)
    SELECT ?, ?, ?, id FROM auth_roles WHERE code = ?', [
    'Compte de test', 'connexion@example.test', password_hash('nfl-TestConnexion-42', PASSWORD_DEFAULT), 'auditor',
]);
PHP

nfl_url='http://127.0.0.1:8080/auth'
nfl_url_audit='http://127.0.0.1:8080/audit/verifier.php'
nfl_mailpit='http://127.0.0.1:8025/api/v1'
nfl_cookies=$(mktemp)
nfl_entetes=$(mktemp)
trap 'rm -f -- "$nfl_cookies" "$nfl_entetes"' EXIT

nfl_csrf() {
    local nfl_page nfl_csrf
    nfl_page=$(curl --fail --silent --show-error --cookie "$nfl_cookies" --cookie-jar "$nfl_cookies" "$nfl_url/$1")
    nfl_csrf=$(sed -n 's/.*name="csrf" value="\([a-f0-9]\{64\}\)".*/\1/p' <<< "$nfl_page")
    test "${#nfl_csrf}" -eq 64 || return 1
    printf '%s' "$nfl_csrf"
}

nfl_connecter() {
    local nfl_csrf
    nfl_csrf=$(nfl_csrf login.php) || return 1
    curl --fail --silent --show-error --location --cookie "$nfl_cookies" --cookie-jar "$nfl_cookies" \
        --data-urlencode "csrf=$nfl_csrf" --data-urlencode 'email=connexion@example.test' \
        --data-urlencode "password=${1:-nfl-TestConnexion-42}" "$nfl_url/authenticate.php"
}

nfl_code_mail() {
    local nfl_id nfl_code
    nfl_id=$(curl --fail --silent --show-error "$nfl_mailpit/messages" \
        | jq -er '[.messages[] | select(.Subject == "Code de verification Zero Trust")][0].ID') || return 1
    nfl_code=$(curl --fail --silent --show-error "$nfl_mailpit/message/$nfl_id" \
        | jq -er '.Text' | sed -nE 's/^Code : ([0-9]{6})\r?$/\1/p') || return 1
    test "${#nfl_code}" -eq 6 || return 1
    printf '%s' "$nfl_code"
}

nfl_valider_code() {
    local nfl_csrf
    nfl_csrf=$(nfl_csrf verifier.php) || return 1
    curl --fail --silent --show-error --location --cookie "$nfl_cookies" --cookie-jar "$nfl_cookies" \
        --dump-header "$nfl_entetes" --data-urlencode "csrf=$nfl_csrf" --data-urlencode "code=$1" "$nfl_url/verifier.php"
}

nfl_sql() {
    docker compose exec -T web php -r "require 'includes/bootstrap.php'; query(\$argv[1], ['connexion@example.test']);" "$1"
}

nfl_sql_audit() {
    docker compose exec -T web php -r "require 'includes/bootstrap.php'; query(\$argv[1]);" "$1"
}

nfl_verifier_audit() {
    local nfl_page
    nfl_page=$(curl --fail --silent --show-error --cookie "$nfl_cookies" "$nfl_url_audit")
    grep -Fq "$1" <<< "$nfl_page"
}

nfl_verifier_expiration() {
    local nfl_redirection
    nfl_redirection=$(curl --fail --silent --show-error --output /dev/null --write-out '%{redirect_url}' \
        --cookie "$nfl_cookies" --cookie-jar "$nfl_cookies" "$nfl_url/logout.php")
    test "$nfl_redirection" = "$nfl_url/login.php?expired=1"
}

nfl_page=$(nfl_connecter)
grep -Fq 'Vérification par e-mail' <<< "$nfl_page"
nfl_verifier_expiration
nfl_code=$(nfl_code_mail)
nfl_page=$(nfl_valider_code "$nfl_code")
grep -Fq 'Compte de test' <<< "$nfl_page"
grep -Fq 'Auditeur' <<< "$nfl_page"
grep -Fq '../audit/verifier.php' <<< "$nfl_page"
grep -Ei '^set-cookie: ZTAPPAREIL=.*httponly.*samesite=strict' "$nfl_entetes" > /dev/null
nfl_jeton=$(awk '$6 == "ZTAPPAREIL" { print $7 }' "$nfl_cookies")
test "${#nfl_jeton}" -eq 64
docker compose exec -T web php -r "require 'includes/bootstrap.php'; exit(query('SELECT 1 FROM auth_appareils_fiables WHERE token_hash=?', [hash('sha256', \$argv[1])])->fetchColumn() ? 0 : 1);" "$nfl_jeton"

nfl_verifier_audit 'Chaîne valide'
docker compose exec -T -e AUDIT_HMAC_KEY= web php <<'PHP'
<?php
require 'includes/bootstrap.php';
try {
    audited('test.sans_cle', null, fn() => query("INSERT INTO auth_settings (name,value) VALUES ('test_sans_cle','1')"));
    exit(1);
} catch (RuntimeException $nfl_erreur) {
    if (query("SELECT 1 FROM auth_settings WHERE name='test_sans_cle'")->fetchColumn()) exit(1);
}
PHP

nfl_sql_audit "UPDATE auth_audit_outbox SET payload=CONCAT(payload,' ') ORDER BY id DESC LIMIT 1"
nfl_verifier_audit 'Chaîne invalide'
nfl_verifier_audit 'Premier lien invalide'
nfl_sql_audit 'UPDATE auth_audit_outbox SET payload=LEFT(payload,CHAR_LENGTH(payload)-1) ORDER BY id DESC LIMIT 1'
nfl_verifier_audit 'Chaîne valide'
nfl_sql_audit "UPDATE auth_audit_head SET hash=REPEAT('0',64) WHERE id=1"
nfl_verifier_audit 'Chaîne invalide'
nfl_sql_audit 'UPDATE auth_audit_head SET hash=(SELECT hash FROM auth_audit_outbox ORDER BY id DESC LIMIT 1) WHERE id=1'
nfl_verifier_audit 'Chaîne valide'

nfl_sql "UPDATE auth_users SET role_id=(SELECT id FROM auth_roles WHERE code='user') WHERE email=?"
nfl_page=$(curl --fail --silent --show-error --cookie "$nfl_cookies" "$nfl_url/logout.php")
grep -Fq 'Utilisateur' <<< "$nfl_page"
nfl_statut=$(curl --silent --show-error --output /dev/null --write-out '%{http_code}' --cookie "$nfl_cookies" "$nfl_url_audit")
test "$nfl_statut" = '403'

nfl_sql 'UPDATE auth_sessions s JOIN auth_users u ON u.id=s.user_id SET s.expires_at=NOW() WHERE u.email=?'
nfl_verifier_expiration

nfl_page=$(nfl_connecter)
grep -Fq 'Utilisateur' <<< "$nfl_page"
nfl_sql 'UPDATE auth_sessions s JOIN auth_users u ON u.id=s.user_id SET s.last_seen=NOW() - INTERVAL 16 MINUTE WHERE u.email=?'
nfl_verifier_expiration

for nfl_essai in 1 2 3; do
    nfl_page=$(nfl_connecter 'mot-de-passe-incorrect')
    grep -Fq 'Identifiants incorrects' <<< "$nfl_page"
done
nfl_page=$(nfl_connecter)
grep -Fq 'Vérification par e-mail' <<< "$nfl_page"
nfl_code=$(nfl_code_mail)
nfl_page=$(nfl_valider_code "$nfl_code")
grep -Fq 'Utilisateur' <<< "$nfl_page"
test "$nfl_jeton" = "$(awk '$6 == "ZTAPPAREIL" { print $7 }' "$nfl_cookies")"

: > "$nfl_cookies"
nfl_page=$(nfl_connecter)
grep -Fq 'Connexion refusée par la vérification de sécurité' <<< "$nfl_page"
nfl_sql 'DELETE FROM auth_login_attempts WHERE email=?'

nfl_page=$(nfl_connecter)
grep -Fq 'Vérification par e-mail' <<< "$nfl_page"
nfl_code=$(nfl_code_mail)
nfl_sql 'UPDATE auth_verifications_email v JOIN auth_users u ON u.id=v.user_id SET v.expires_at=NOW() WHERE u.email=?'
nfl_page=$(nfl_valider_code "$nfl_code")
grep -Fq 'Code expiré' <<< "$nfl_page"
nfl_verifier_expiration

nfl_page=$(nfl_connecter)
grep -Fq 'Vérification par e-mail' <<< "$nfl_page"
nfl_code=$(nfl_code_mail)
nfl_faux_code='000000'
if [[ $nfl_code == "$nfl_faux_code" ]]; then nfl_faux_code='000001'; fi
for nfl_essai in 1 2; do
    nfl_page=$(nfl_valider_code "$nfl_faux_code")
    grep -Fq 'Code incorrect' <<< "$nfl_page"
done
nfl_page=$(nfl_valider_code "$nfl_faux_code")
grep -Fq 'Vérification bloquée' <<< "$nfl_page"
nfl_page=$(nfl_connecter)
grep -Fq 'Une vérification est déjà en cours ou bloquée' <<< "$nfl_page"
nfl_verifier_expiration

docker compose exec -T mysql sh -c 'MYSQL_PWD=$MYSQL_PASSWORD mysql -u $MYSQL_USER $MYSQL_DATABASE < /docker-entrypoint-initdb.d/02-nfl_appareils.sql'
printf '%s\n' 'Sessions, rôles, cookie haché, appareil connu, code expiré et trois essais vérifiés.'
printf '%s\n' 'Journal valide, entrée et tête modifiées détectées, accès auditeur et annulation sans clé vérifiés.'
