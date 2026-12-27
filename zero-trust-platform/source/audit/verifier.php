<?php
declare(strict_types=1);

require __DIR__ . '/../includes/bootstrap.php';
auth_require_permission('audit.read', nfl_journaliser: false);

try {
    $nfl_rapport = (new NflJournalAudit())->nfl_verifier(db());
    $nfl_message = match ($nfl_rapport['etat']) {
        'valide' => 'Chaîne valide.',
        'rompue' => 'Chaîne invalide.',
        'historique' => 'Historique SHA-256 cohérent. L’ancrage HMAC reste à effectuer.',
        'vide' => 'Le journal est vide.',
    };
} catch (Throwable $nfl_erreur) {
    error_log($nfl_erreur->getMessage());
    http_response_code(503);
    $nfl_rapport = null;
    $nfl_message = 'Vérification du journal indisponible.';
}
?>
<!doctype html>
<html lang="fr">
<head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Vérification du journal | Zero Trust</title><link rel="stylesheet" href="../assets/auth.css"></head>
<body><main>
  <h1>Vérification du journal</h1>
  <p class="notice" role="status"><?= e($nfl_message) ?></p>
  <?php if ($nfl_rapport !== null): ?>
    <p><?= $nfl_rapport['lignes'] ?> entrée(s) vérifiée(s), dont <?= $nfl_rapport['anciennes'] ?> historique(s) en SHA-256.</p>
    <?php if ($nfl_rapport['ligne_corrompue'] !== null): ?>
      <p>Premier lien invalide à l’entrée <?= $nfl_rapport['ligne_corrompue'] ?>.</p>
    <?php endif ?>
  <?php endif ?>
  <p><a href="../auth/logout.php">Retour à ma session</a></p>
</main></body></html>
