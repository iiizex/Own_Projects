<?php
declare(strict_types=1);

final class NflJournalAudit implements AuditLoggerInterface
{
    private const NFL_ORIGINE = '0000000000000000000000000000000000000000000000000000000000000000';

    public function record(PDO $nfl_db, string $nfl_evenement, ?int $nfl_compte, array $nfl_details = []): void
    {
        $nfl_cle = $this->nfl_cle();
        $nfl_tete = $this->nfl_verrouiller_tete($nfl_db);
        $nfl_derniere = $nfl_db->query('SELECT payload, prev_hash, hash FROM auth_audit_outbox
            ORDER BY id DESC LIMIT 1 FOR UPDATE')->fetch(PDO::FETCH_ASSOC);

        if ($nfl_derniere) {
            $nfl_attendu = hash_hmac('sha256', $nfl_derniere['prev_hash'] . $nfl_derniere['payload'], $nfl_cle);
            if (!hash_equals($nfl_attendu, $nfl_derniere['hash']) || !hash_equals($nfl_derniere['hash'], $nfl_tete)) {
                throw new RuntimeException('Tête du journal invalide ou historique à ancrer');
            }
        } elseif (!hash_equals(self::NFL_ORIGINE, $nfl_tete)) {
            throw new RuntimeException('Tête du journal incohérente');
        }

        $this->nfl_ajouter($nfl_db, $nfl_tete, $nfl_evenement, $nfl_compte, $nfl_details, $nfl_cle);
    }

    public function nfl_verifier(PDO $nfl_db): array
    {
        $nfl_cle = $this->nfl_cle();
        $nfl_requete = $nfl_db->query('SELECT h.hash AS tete, e.id, e.payload, e.prev_hash, e.hash
            FROM auth_audit_head h LEFT JOIN auth_audit_outbox e ON TRUE WHERE h.id=1 ORDER BY e.id');
        $nfl_precedente = self::NFL_ORIGINE;
        $nfl_tete = null;
        $nfl_rapport = ['etat' => 'rompue', 'lignes' => 0, 'anciennes' => 0, 'ligne_corrompue' => null];

        while ($nfl_ligne = $nfl_requete->fetch(PDO::FETCH_ASSOC)) {
            $nfl_tete = $nfl_ligne['tete'];
            if ($nfl_ligne['id'] === null) {
                break;
            }

            $nfl_contenu = $nfl_precedente . $nfl_ligne['payload'];
            if (!hash_equals($nfl_precedente, $nfl_ligne['prev_hash'])) {
                $nfl_rapport['ligne_corrompue'] = (int) $nfl_ligne['id'];
                return $nfl_rapport;
            }
            if (!hash_equals(hash_hmac('sha256', $nfl_contenu, $nfl_cle), $nfl_ligne['hash'])) {
                if ($nfl_rapport['lignes'] !== $nfl_rapport['anciennes']
                    || !hash_equals(hash('sha256', $nfl_contenu), $nfl_ligne['hash'])) {
                    $nfl_rapport['ligne_corrompue'] = (int) $nfl_ligne['id'];
                    return $nfl_rapport;
                }
                $nfl_rapport['anciennes']++;
            }
            $nfl_rapport['lignes']++;
            $nfl_precedente = $nfl_ligne['hash'];
        }

        if ($nfl_tete !== null && hash_equals($nfl_precedente, $nfl_tete)) {
            $nfl_rapport['etat'] = match (true) {
                $nfl_rapport['lignes'] === 0 => 'vide',
                $nfl_rapport['lignes'] === $nfl_rapport['anciennes'] => 'historique',
                default => 'valide',
            };
        }
        return $nfl_rapport;
    }

    public function nfl_ancrer(PDO $nfl_db): bool
    {
        $nfl_tete = $this->nfl_verrouiller_tete($nfl_db);
        $nfl_rapport = $this->nfl_verifier($nfl_db);
        if ($nfl_rapport['etat'] === 'rompue') {
            throw new RuntimeException('Ancrage refusé : chaîne invalide ou clé différente');
        }
        if ($nfl_rapport['etat'] === 'valide') {
            return false;
        }

        $this->nfl_ajouter($nfl_db, $nfl_tete, 'audit.hmac_initialized', null,
            ['entrees_historiques' => $nfl_rapport['anciennes']], $this->nfl_cle());
        return true;
    }

    private function nfl_cle(): string
    {
        $nfl_cle_hex = getenv('AUDIT_HMAC_KEY');
        if ($nfl_cle_hex === false || !preg_match('/\A[0-9a-fA-F]{64}\z/', $nfl_cle_hex)) {
            throw new RuntimeException('AUDIT_HMAC_KEY doit contenir 64 caractères hexadécimaux');
        }
        return hex2bin($nfl_cle_hex);
    }

    private function nfl_verrouiller_tete(PDO $nfl_db): string
    {
        if (!$nfl_db->inTransaction()) {
            throw new LogicException('Le journal doit être écrit dans une transaction');
        }
        $nfl_tete = $nfl_db->query('SELECT hash FROM auth_audit_head WHERE id=1 FOR UPDATE')->fetchColumn();
        if ($nfl_tete === false) {
            throw new RuntimeException('Journal non initialisé');
        }
        return $nfl_tete;
    }

    private function nfl_ajouter(PDO $nfl_db, string $nfl_tete, string $nfl_evenement, ?int $nfl_compte, array $nfl_details, string $nfl_cle): void
    {
        $nfl_contenu = json_encode([$nfl_evenement, $nfl_compte, client_ip(), gmdate('c'), $nfl_details], JSON_THROW_ON_ERROR);
        $nfl_empreinte = hash_hmac('sha256', $nfl_tete . $nfl_contenu, $nfl_cle);
        $nfl_db->prepare('INSERT INTO auth_audit_outbox (payload,prev_hash,hash) VALUES (?,?,?)')
            ->execute([$nfl_contenu, $nfl_tete, $nfl_empreinte]);
        $nfl_db->prepare('UPDATE auth_audit_head SET hash=? WHERE id=1')->execute([$nfl_empreinte]);
    }
}
