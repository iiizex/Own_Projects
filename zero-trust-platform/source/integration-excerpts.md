# Integration excerpts

These are the lines I added or changed in existing team files. The line numbers refer to my final Zero Trust branch. Each excerpt uses the original project context and may depend on functions defined elsewhere.

## `auth/authenticate.php`

Starting at line 3

```php
require __DIR__ . '/../includes/auth_verification.php';
```

Starting at line 17

```php
    $count = nfl_echecs_connexion($email);
```

Starting at line 23

```php
    $user = query('SELECT u.id, u.email, u.password_hash, u.status, r.code AS role
        FROM auth_users u JOIN auth_roles r ON r.id=u.role_id WHERE u.email=?', [$email])->fetch();
```

Starting at line 36

```php
    $nfl_appareil = nfl_appareil_fiable((int) $user['id']);
    $nfl_decision = nfl_decision_connexion($user, $count, $nfl_appareil);
    if ($nfl_decision === DECISION_DENY) {
        audited('login.risk_denied', (int) $user['id'], fn() => null, ['role' => $user['role']]);
        fail('Connexion refusée par la vérification de sécurité.');
    }

    $nfl_nouveau_hash = password_needs_rehash($user['password_hash'], PASSWORD_DEFAULT)
        ? password_hash($password, PASSWORD_DEFAULT) : null;
    if ($nfl_decision === DECISION_CHALLENGE) {
        if (!nfl_demarrer_code($user, $nfl_nouveau_hash)) {
            fail('Une vérification est déjà en cours ou bloquée. Réessayez dans quelques minutes.');
```

Starting at line 49

```php
        redirect('verifier.php');
    }

    $nfl_jeton = audited('login.success', (int) $user['id'], fn() => nfl_creer_session($user, $nfl_nouveau_hash));
    nfl_ouvrir_session($nfl_jeton);
```

## `auth/logout.php`

Starting at line 28

```php
  <?php if (nfl_role_a_permission($user, 'audit.read')): ?>
    <p><a href="../audit/verifier.php">Vérifier le journal d’audit</a></p>
  <?php endif ?>
```

## `config/config.php`

Starting at line 4

```php
$nfl_hote_base = getenv('DB_HOST');
$nfl_utilisateur_base = getenv('DB_USER');
$nfl_mot_de_passe_base = getenv('DB_PASS');
define('DB_DSN', 'mysql:host=' . ($nfl_hote_base ?: '127.0.0.1') . ';dbname=zerotrust;charset=utf8mb4');
define('DB_USER', $nfl_utilisateur_base ?: 'root');
define('DB_PASS', $nfl_mot_de_passe_base === false ? '' : $nfl_mot_de_passe_base);
```

## `includes/bootstrap.php`

Starting at line 5

```php
require_once __DIR__ . '/risk_evaluator.php';
require_once __DIR__ . '/audit_logger.php';
```

Starting at line 45

```php
function nfl_evaluateur_risque(): RiskEvaluatorInterface {
    return $GLOBALS['riskEvaluator'] ??= new NflEvaluateurRisque();
}

function nfl_journal_audit(): AuditLoggerInterface {
    return $GLOBALS['auditLogger'] ??= new NflJournalAudit();
```

Starting at line 58

```php
        nfl_journal_audit()->record(db(), $event, $userId, $details);
```

Starting at line 71

```php
    $user = query("SELECT u.id, u.full_name, u.email, u.status, r.code AS role, r.label AS role_label,
        UNIX_TIMESTAMP(s.created_at) AS session_created_at, UNIX_TIMESTAMP(s.last_seen) AS session_last_seen,
        UNIX_TIMESTAMP(s.expires_at) AS session_expires_at, s.ip AS session_ip, s.user_agent AS session_user_agent
```

Starting at line 77

```php
    if (!$user || !nfl_evaluateur_risque()->isAllowed($user, auth_session_context($user), 'auth.session')) {
        unset($_SESSION['token']);
        return null;
    }
```

Starting at line 84

```php
function auth_session_context(?array $nfl_session = null): array {
    $nfl_contexte = ['ip' => client_ip(), 'user_agent' => substr($_SERVER['HTTP_USER_AGENT'] ?? '', 0, 255),
        'session_ref' => empty($_SESSION['token']) ? null : hash('sha256', $_SESSION['token'])];
    if ($nfl_session !== null) {
        $nfl_contexte['session'] = [
            'authenticated' => true,
            'created_at' => (int) $nfl_session['session_created_at'],
            'last_activity' => (int) $nfl_session['session_last_seen'],
            'expires_at' => (int) $nfl_session['session_expires_at'],
        ];
        $nfl_contexte['contexte_inhabituel'] = ($nfl_session['session_ip'] !== null && $nfl_session['session_ip'] !== $nfl_contexte['ip'])
            || ($nfl_session['session_user_agent'] !== null && $nfl_session['session_user_agent'] !== $nfl_contexte['user_agent']);
    }
    return $nfl_contexte;
```

Starting at line 102

```php
function nfl_role_a_permission(array $nfl_utilisateur, string $nfl_permission): bool {
    return (bool) query('SELECT 1 FROM auth_role_permissions rp JOIN auth_permissions p ON p.id=rp.permission_id
        JOIN auth_roles r ON r.id=rp.role_id WHERE r.code=? AND p.code=?', [$nfl_utilisateur['role'], $nfl_permission])->fetchColumn();
}

function auth_require_permission(string $permission, bool $nfl_journaliser = true): array {
```

Starting at line 109

```php
    $ok = nfl_role_a_permission($user, $permission);
    if ($ok) {
        $nfl_contexte = auth_session_context($user);
        $nfl_contexte['permission_du_role'] = $permission;
        $ok = nfl_evaluateur_risque()->isAllowed($user, $nfl_contexte, $permission);
    }
    if ($nfl_journaliser) {
        audited($ok ? 'access.granted' : 'access.denied', (int) $user['id'], fn() => null, ['permission' => $permission]);
    }
```

## `security/session_monitor.php`

Starting at line 28

```php
    if (array_key_exists('expires_at', $session)
        && (!is_int($session['expires_at']) || $session['expires_at'] <= time())) {
        return true;
    }
```

Starting at line 35

```php
    return $inactiveTime >= $expirationTime;
```

Starting at line 41

```php
function monitorSession(array $session, int $nfl_delai_inactivite = 1800): array
```

Starting at line 43

```php
    $expired = isSessionExpired($session, $nfl_delai_inactivite);
```

Starting at line 49

```php
}
```

## `security/test_zero_trust_engine.php`

Starting at line 57

```php
$nfl_appareil_inconnu = ['device_id' => 'DEVICE-999'];
$nfl_session_expiree = analyzeAccess($signals, $expiredSession, $nfl_appareil_inconnu, $trustedDevices);
$nfl_session_a_verifier = analyzeAccess($signals, $activeSession, $nfl_appareil_inconnu, $trustedDevices);
if ($result1['decision'] !== DECISION_ALLOW || $result2['decision'] !== DECISION_DENY
    || $nfl_session_expiree['decision'] !== DECISION_DENY
    || $nfl_session_a_verifier['decision'] !== DECISION_CHALLENGE) {
    fwrite(STDERR, "Décision Zero Trust inattendue.\n");
    exit(1);
}
```

Starting at line 82

```php
echo "\n===== TESTS COMPLETED =====\n";
```

## `security/zero_trust_engine.php`

Starting at line 21

```php
    ?array $trustedDevices,
    int $nfl_delai_inactivite = 1800
```

Starting at line 29

```php
    $sessionMonitoring = monitorSession($session, $nfl_delai_inactivite);
```

Starting at line 36

```php
    $deviceTrusted = $trustedDevices === null ? null : isDeviceTrusted(
```

Starting at line 43

```php
    $signals['unknown_device'] = $deviceTrusted === false;
```

Starting at line 49

```php
    $decision = $sessionTrusted ? evaluateTrust($riskScore) : DECISION_DENY;
```

Starting at line 52

```php
    if ($deviceTrusted === false && $decision === DECISION_ALLOW) {
```

Starting at line 63

```php
        'device_status' => match ($deviceTrusted) {
            true => 'TRUSTED',
            false => 'UNTRUSTED',
            null => 'NOT_EVALUATED',
        },
```
