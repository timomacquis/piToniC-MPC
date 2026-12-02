#!/usr/bin/env bash
# πToniC 1.3.0 : commit privé, passage de la branche pitonic-1.3.0 dans main, puis release publique GitHub,
# avec installation de la version publiée sur la Force.
# A lancer depuis WSL, sur la branche pitonic-1.3.0 :  FORCE_IP=10.217.42.70 bash scripts/release_130.sh
#   1. build complet et tests (Gen1 ARM32 + Gen2 ARM64, 150 programmes, zip -mpc-sdk) — rien n'est installé ni publié ;
#      comparaison CLASSIC à HEAD sautée (moteur πToresQ, son volontairement changé : PITONIC_ENGINE_CHANGED=1) ;
#   2. commit du dossier πToniC sur pitonic-1.3.0, avance rapide de main sur cette branche, push de main ;
#   3. installation sur la Force du build Gen1 exact qui sera publié, question « Vérifié ? » (taper oui) ;
#   4. publication (Outils/publish_github.sh) : sauvegarde, dépôt public timomacquis/piToniC-MPC, question (taper oui),
#      commit + tag v1.3.0 + push, release GitHub, vérification des empreintes en ligne.
# S'arrête au premier échec. Voir docs/BUILD-RELEASE-1.3.0.md.
set -euo pipefail
cd "$(dirname "$0")/.."; P="$PWD"; ROOT="$(cd .. && pwd)"
export FORCE_IP="${FORCE_IP:-10.217.42.70}" PITONIC_ENGINE_CHANGED=1
VER=$(python3 -c "import sys;sys.path.insert(0,'scripts');from config import VERSION;print(VERSION)")
[ "$VER" = 1.3.0 ] || { echo "scripts/config.py annonce $VER, attendu 1.3.0 : arrêt."; exit 1; }
[ "$(git -C "$ROOT" branch --show-current)" = pitonic-1.3.0 ] || { echo "Pas sur la branche pitonic-1.3.0 : arrêt."; exit 1; }
command -v gh >/dev/null && gh auth status >/dev/null 2>&1 || { echo "gh absent ou non connecté (gh auth login) : arrêt avant tout build."; exit 1; }
ssh -o ConnectTimeout=6 "root@$FORCE_IP" true || { echo "Force injoignable sur $FORCE_IP : arrêt avant tout build."; exit 1; }

echo; echo "=== 1/4 build et tests $VER ==="
BUILD_ONLY=1 bash scripts/publish_release.sh

echo; echo "=== 2/4 commit privé et main ==="
cd "$ROOT"
git add -A -- "πToniC"
if git diff --cached --quiet; then echo "Rien à commiter."; else
  git commit -q -m "πToniC 1.3.0 : release (moteur πToresQ, import .mtpreset revu)" \
    -m "Paquet 1.3.0 construit et testé ; release_130.sh, BUILD-RELEASE-1.3.0.md ; NEW_FILES paramétrable dans publish_release.sh." \
    -m "Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01HVXn51Ui1GJWjJJTLQ6DPP"
  git log -1 --format='Commit privé : %h %s'
fi
git push origin pitonic-1.3.0
git fetch origin main
git switch main
git merge --ff-only origin/main
git merge --ff-only pitonic-1.3.0
git push origin main
git log -1 --format='main : %h %s'
cd "$P"

echo; echo "=== 3/4 et 4/4 installation sur la Force puis publication ==="
NEW_FILES="tests/toresq_engine_compare.py scripts/candidate_130.sh scripts/release_130.sh docs/RELEASE-NOTES-$VER.md" \
SKIP_BUILD=1 bash scripts/publish_release.sh
echo
echo "πToniC $VER publiée et installée sur $FORCE_IP."
echo "Relancer MPC si besoin : ssh root@$FORCE_IP \"systemctl restart acvs\""
