<?php
declare(strict_types=1);

if (PHP_SAPI !== 'cli') {
    exit;
}
require __DIR__ . '/../includes/bootstrap.php';

$nfl_db = null;
try {
    $nfl_db = db();
    $nfl_db->beginTransaction();
    $nfl_ancrage = (new NflJournalAudit())->nfl_ancrer($nfl_db);
    $nfl_db->commit();
    echo $nfl_ancrage ? "Journal ancré avec HMAC-SHA256.\n" : "Journal déjà protégé par HMAC-SHA256.\n";
} catch (Throwable $nfl_erreur) {
    if ($nfl_db?->inTransaction()) {
        $nfl_db->rollBack();
    }
    fwrite(STDERR, $nfl_erreur->getMessage() . PHP_EOL);
    exit(1);
}
