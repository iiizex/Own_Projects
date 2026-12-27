<?php
declare(strict_types=1);

require_once __DIR__ . '/contracts.php';
require_once __DIR__ . '/../security/zero_trust_engine.php';

final class NflEvaluateurRisque implements RiskEvaluatorInterface
{
    public function isAllowed(array $nfl_identite, array $nfl_contexte, string $nfl_permission): bool
    {
        return $this->nfl_decision($nfl_identite, $nfl_contexte, $nfl_permission) === DECISION_ALLOW;
    }

    public function nfl_decision(array $nfl_identite, array $nfl_contexte, string $nfl_permission): string
    {
        if (!is_string($nfl_identite['role'] ?? null) || $nfl_identite['role'] === ''
            || ($nfl_identite['status'] ?? null) !== 'active') {
            return DECISION_DENY;
        }

        if (!in_array($nfl_permission, ['auth.login', 'auth.session'], true)
            && ($nfl_contexte['permission_du_role'] ?? null) !== $nfl_permission) {
            return DECISION_DENY;
        }

        $nfl_session = $nfl_contexte['session'] ?? null;
        if (!is_array($nfl_session) || !isset($nfl_session['expires_at'])) {
            return DECISION_DENY;
        }

        $nfl_evaluation = analyzeAccess([
            'suspicious_activity' => ($nfl_contexte['activite_suspecte'] ?? false) === true,
            'unusual_context' => ($nfl_contexte['contexte_inhabituel'] ?? false) === true,
        ], $nfl_session, $nfl_contexte['appareil'] ?? [], $nfl_contexte['appareils_fiables'] ?? null, IDLE_MINUTES * 60);

        return $nfl_evaluation['decision'];
    }
}
