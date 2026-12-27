<?php
declare(strict_types=1);

const NFL_COOKIE_APPAREIL = 'ZTAPPAREIL';
const NFL_JOURS_APPAREIL = 30;
const NFL_MINUTES_CODE = 5;
const NFL_ESSAIS_CODE = 3;
const NFL_ECHECS_SUSPECTS = 3;

function nfl_echecs_connexion(string $nfl_courriel): array {
    return query('SELECT COALESCE(SUM(email=?),0) AS by_email, COUNT(*) AS by_ip FROM auth_login_attempts
        WHERE ip=? AND attempted_at > NOW() - INTERVAL 15 MINUTE', [$nfl_courriel, client_ip()])->fetch();
}

function nfl_appareil_fiable(int $nfl_compte): ?string {
    $nfl_jeton = $_COOKIE[NFL_COOKIE_APPAREIL] ?? null;
    if (!is_string($nfl_jeton) || !preg_match('/\A[a-f0-9]{64}\z/', $nfl_jeton)) {
        return null;
    }

    $nfl_empreinte = hash('sha256', $nfl_jeton);
    return query('SELECT 1 FROM auth_appareils_fiables WHERE token_hash=? AND user_id=? AND expires_at>NOW()',
        [$nfl_empreinte, $nfl_compte])->fetchColumn() ? $nfl_empreinte : null;
}

function nfl_decision_connexion(array $nfl_utilisateur, array $nfl_echecs, ?string $nfl_appareil): string {
    if ($nfl_echecs['by_email'] >= MAX_ATTEMPTS || $nfl_echecs['by_ip'] >= MAX_ATTEMPTS * 4) {
        return DECISION_DENY;
    }

    $nfl_maintenant = time();
    $nfl_contexte = auth_session_context();
    $nfl_contexte['session'] = [
        'authenticated' => true,
        'created_at' => $nfl_maintenant,
        'last_activity' => $nfl_maintenant,
        'expires_at' => $nfl_maintenant + SESSION_HOURS * 3600,
    ];
    $nfl_contexte['appareil'] = $nfl_appareil === null ? [] : ['device_id' => $nfl_appareil];
    $nfl_contexte['appareils_fiables'] = $nfl_appareil === null ? [] : [$nfl_appareil];
    $nfl_contexte['activite_suspecte'] = $nfl_echecs['by_email'] >= NFL_ECHECS_SUSPECTS;

    $nfl_evaluateur = nfl_evaluateur_risque();
    if ($nfl_evaluateur->isAllowed($nfl_utilisateur, $nfl_contexte, 'auth.login')) {
        return $nfl_appareil === null ? DECISION_CHALLENGE : DECISION_ALLOW;
    }
    return $nfl_evaluateur instanceof NflEvaluateurRisque
        ? $nfl_evaluateur->nfl_decision($nfl_utilisateur, $nfl_contexte, 'auth.login') : DECISION_DENY;
}

function nfl_compte_verrouille(int $nfl_compte): array|false {
    return query('SELECT u.id, u.email, u.password_hash, u.status, r.code AS role
        FROM auth_users u JOIN auth_roles r ON r.id=u.role_id WHERE u.id=? FOR UPDATE', [$nfl_compte])->fetch();
}

function nfl_creer_session(array $nfl_utilisateur, ?string $nfl_nouveau_hash): string {
    if ($nfl_nouveau_hash !== null) {
        query('UPDATE auth_users SET password_hash=? WHERE id=? AND password_hash=?',
            [$nfl_nouveau_hash, $nfl_utilisateur['id'], $nfl_utilisateur['password_hash']]);
    }
    $nfl_jeton = bin2hex(random_bytes(32));
    query('INSERT INTO auth_sessions (token_hash,user_id,ip,user_agent,created_at,last_seen,expires_at)
        VALUES (?,?,?,?,NOW(),NOW(),NOW() + INTERVAL ' . SESSION_HOURS . ' HOUR)',
        [hash('sha256', $nfl_jeton), $nfl_utilisateur['id'], client_ip(), auth_session_context()['user_agent']]);
    return $nfl_jeton;
}

function nfl_ouvrir_session(string $nfl_jeton): never {
    if (!session_regenerate_id(true)) {
        throw new RuntimeException('Renouvellement de session impossible');
    }
    $_SESSION = ['token' => $nfl_jeton];
    redirect('logout.php');
}

function nfl_demarrer_code(array $nfl_utilisateur, ?string $nfl_nouveau_hash): bool {
    $nfl_compte = (int) $nfl_utilisateur['id'];
    $nfl_secret = bin2hex(random_bytes(32));
    $nfl_reference = hash('sha256', $nfl_secret);
    $nfl_code = str_pad((string) random_int(0, 999999), 6, '0', STR_PAD_LEFT);
    $nfl_attente = $_SESSION['nfl_verification'] ?? null;

    $nfl_etat = audited('login.email_requested', $nfl_compte, function () use ($nfl_utilisateur, $nfl_compte, $nfl_reference, $nfl_secret, $nfl_code, $nfl_attente) {
        $nfl_actuel = nfl_compte_verrouille($nfl_compte);
        if (!$nfl_actuel || $nfl_actuel['status'] !== 'active' || $nfl_actuel['password_hash'] !== $nfl_utilisateur['password_hash']) {
            return 'refuse';
        }
        $nfl_existant = query('SELECT reference_hash, attempts FROM auth_verifications_email
            WHERE user_id=? AND used_at IS NULL AND expires_at>NOW() FOR UPDATE', [$nfl_compte])->fetch();
        if ($nfl_existant) {
            return $nfl_attente && $nfl_attente['compte'] === $nfl_compte && (int) $nfl_existant['attempts'] < NFL_ESSAIS_CODE
                && hash_equals($nfl_attente['empreinte_mot_de_passe'], hash('sha256', $nfl_actuel['password_hash']))
                && hash_equals($nfl_existant['reference_hash'], hash('sha256', $nfl_attente['secret'])) ? 'reprendre' : 'refuse';
        }

        query('DELETE FROM auth_verifications_email WHERE user_id=?', [$nfl_compte]);
        query('INSERT INTO auth_verifications_email (user_id,reference_hash,code_hash,expires_at)
            VALUES (?,?,?,NOW() + INTERVAL ' . NFL_MINUTES_CODE . ' MINUTE)',
            [$nfl_compte, $nfl_reference, hash_hmac('sha256', $nfl_code, $nfl_secret)]);
        return 'envoyer';
    });

    if ($nfl_etat !== 'envoyer') {
        return $nfl_etat === 'reprendre';
    }

    try {
        if (!filter_var($nfl_utilisateur['email'], FILTER_VALIDATE_EMAIL)
            || !mail($nfl_utilisateur['email'], 'Code de verification Zero Trust',
                "Code : $nfl_code\nValable " . NFL_MINUTES_CODE . " minutes.\n", 'From: zerotrust@example.test')
            || !session_regenerate_id(true)) {
            throw new RuntimeException('Envoi ou ouverture de la vérification impossible');
        }
    } catch (Throwable $nfl_erreur) {
        query('DELETE FROM auth_verifications_email WHERE user_id=? AND reference_hash=?', [$nfl_compte, $nfl_reference]);
        throw $nfl_erreur;
    }

    $_SESSION = ['nfl_verification' => [
        'compte' => $nfl_compte,
        'secret' => $nfl_secret,
        'empreinte_mot_de_passe' => hash('sha256', $nfl_utilisateur['password_hash']),
        'nouveau_hash' => $nfl_nouveau_hash,
    ]];
    return true;
}

function nfl_verifier_code(array $nfl_attente, string $nfl_code): array {
    $nfl_compte = $nfl_attente['compte'];
    return audited('login.email_verification', $nfl_compte, function () use ($nfl_attente, $nfl_compte, $nfl_code) {
        $nfl_utilisateur = nfl_compte_verrouille($nfl_compte);
        $nfl_verification = query('SELECT code_hash, attempts FROM auth_verifications_email
            WHERE user_id=? AND reference_hash=? AND used_at IS NULL AND expires_at>NOW() FOR UPDATE',
            [$nfl_compte, hash('sha256', $nfl_attente['secret'])])->fetch();
        if (!$nfl_verification || !$nfl_utilisateur || $nfl_utilisateur['status'] !== 'active'
            || !hash_equals($nfl_attente['empreinte_mot_de_passe'], hash('sha256', $nfl_utilisateur['password_hash']))) {
            return ['etat' => 'indisponible'];
        }

        $nfl_essais = (int) $nfl_verification['attempts'];
        if ($nfl_essais >= NFL_ESSAIS_CODE) {
            return ['etat' => 'bloque'];
        }
        if (!preg_match('/\A[0-9]{6}\z/', $nfl_code)
            || !hash_equals($nfl_verification['code_hash'], hash_hmac('sha256', $nfl_code, $nfl_attente['secret']))) {
            query('UPDATE auth_verifications_email SET attempts=attempts+1 WHERE user_id=?', [$nfl_compte]);
            return ['etat' => $nfl_essais + 1 >= NFL_ESSAIS_CODE ? 'bloque' : 'incorrect'];
        }

        $nfl_appareil = nfl_appareil_fiable($nfl_compte);
        if (nfl_decision_connexion($nfl_utilisateur, nfl_echecs_connexion($nfl_utilisateur['email']), $nfl_appareil) === DECISION_DENY) {
            query('UPDATE auth_verifications_email SET attempts=? WHERE user_id=?', [NFL_ESSAIS_CODE, $nfl_compte]);
            return ['etat' => 'bloque'];
        }

        $nfl_jeton_appareil = null;
        if ($nfl_appareil === null) {
            $nfl_jeton_appareil = bin2hex(random_bytes(32));
            query('INSERT INTO auth_appareils_fiables (token_hash,user_id,expires_at)
                VALUES (?,?,NOW() + INTERVAL ' . NFL_JOURS_APPAREIL . ' DAY)', [hash('sha256', $nfl_jeton_appareil), $nfl_compte]);
        }
        query('UPDATE auth_verifications_email SET used_at=NOW() WHERE user_id=?', [$nfl_compte]);
        $nfl_jeton_session = nfl_creer_session($nfl_utilisateur, $nfl_attente['nouveau_hash']);
        nfl_journal_audit()->record(db(), 'login.success', $nfl_compte, ['verification' => 'email']);
        return ['etat' => 'valide', 'session' => $nfl_jeton_session, 'appareil' => $nfl_jeton_appareil];
    });
}
