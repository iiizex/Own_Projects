<?php
declare(strict_types=1);

require __DIR__ . '/../includes/bootstrap.php';
require __DIR__ . '/../includes/auth_verification.php';

$nfl_attente = $_SESSION['nfl_verification'] ?? null;
if ($nfl_attente === null) {
    redirect('login.php');
}

$nfl_message = '';
if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    csrf_check();
    $nfl_code = is_string($_POST['code'] ?? null) ? $_POST['code'] : '';
    try {
        $nfl_resultat = nfl_verifier_code($nfl_attente, $nfl_code);
        if ($nfl_resultat['etat'] === 'valide') {
            if ($nfl_resultat['appareil'] !== null) {
                setcookie(NFL_COOKIE_APPAREIL, $nfl_resultat['appareil'], [
                    'expires' => time() + NFL_JOURS_APPAREIL * 86400,
                    'path' => '/',
                    'httponly' => true,
                    'secure' => !empty($_SERVER['HTTPS']) && $_SERVER['HTTPS'] !== 'off',
                    'samesite' => 'Strict',
                ]);
            }
            nfl_ouvrir_session($nfl_resultat['session']);
        }
        if ($nfl_resultat['etat'] === 'incorrect') {
            $nfl_message = 'Code incorrect.';
        } else {
            unset($_SESSION['nfl_verification']);
            $_SESSION['flash'] = $nfl_resultat['etat'] === 'bloque'
                ? 'Vérification bloquée. Réessayez dans quelques minutes.'
                : 'Code expiré ou indisponible. Reconnectez-vous.';
            redirect('login.php');
        }
    } catch (Throwable $nfl_erreur) {
        error_log($nfl_erreur->getMessage());
        $nfl_message = 'Vérification indisponible. Réessayez dans un instant.';
    }
}
?>
<!doctype html>
<html lang="fr">
<head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Vérification par e-mail | Zero Trust</title><link rel="stylesheet" href="../assets/auth.css"></head>
<body><main>
  <h1>Vérification par e-mail</h1>
  <p>Saisissez le code à 6 chiffres reçu par e-mail. Il est valable 5 minutes, avec 3 essais maximum.</p>
  <?php if ($nfl_message): ?><p class="notice" role="alert"><?= e($nfl_message) ?></p><?php endif ?>
  <form method="post">
    <input type="hidden" name="csrf" value="<?= e(csrf_token()) ?>">
    <label>Code <input name="code" inputmode="numeric" autocomplete="one-time-code" pattern="[0-9]{6}" maxlength="6" required></label>
    <button>Vérifier</button>
  </form>
</main></body></html>
