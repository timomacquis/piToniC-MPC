#!/usr/bin/env bash
# πToniC 1.3.0-candidate.1 : moteur audio de πToresQ (calibré sur Microtonic) et import .mtpreset revu.
# A lancer depuis WSL :  bash scripts/candidate_130.sh
#   0. tests PC (test.sh, comparaison CLASSIC à HEAD sautée : son volontairement changé, PITONIC_ENGINE_CHANGED=1) ;
#   1. contrôle : moteur des voix identique au bit près à πToresQ sur les 150 kits embarqués (si son .so PC est construit) ;
#   2-5. scripts/release_vst2.sh : skin, ARMv7, 150 programmes natifs, dossier SDK, ZIP, sauvegarde de la version
#      en place et installation dans « VST2 Plugins » (Outils/deploy_vst2.sh).
# FORCE_IP=… pour une autre adresse ; NO_DEPLOY=1 construit sans installer. Voir docs/CANDIDATE-1.3.0.md.
# S'arrête au premier échec. Aucun commit.
set -euo pipefail
cd "$(dirname "$0")/.."
export FORCE_IP="${FORCE_IP:-10.167.31.70}"
VER=$(python3 -c "import sys;sys.path.insert(0,'scripts');from config import VERSION;print(VERSION)")
[ "$VER" = 1.3.0 ] || { echo "scripts/config.py annonce $VER, attendu 1.3.0 : arrêt."; exit 1; }

echo; echo "=== 0/5 tests PC ==="
T=$(mktemp); trap 'rm -f "$T"' EXIT
sed -e "s#^cd .*#cd \"$PWD\"#" -e 's#\$OLD/cr.o -lpthread -lm -o \$OLD/cr#$OLD/cr.o $FXN -lpthread -lm -o $OLD/cr#' scripts/test.sh > "$T"
PITONIC_ENGINE_CHANGED=1 sh "$T"

echo; echo "=== 1/5 identité avec le moteur πToresQ ==="
python3 scripts/build.py >/dev/null 2>&1 || true   # binaire PC ; l'ARM est refait par release_vst2.sh
if [ -f "../πToniC Seq/build/pitoresq-x86_64.so" ]; then python3 tests/toresq_engine_compare.py; else echo "SKIP : ../πToniC Seq/build/pitoresq-x86_64.so absent (python3 scripts/build.py dans πToniC Seq)"; fi

SKIP_TESTS=1 bash scripts/release_vst2.sh
[ "${NO_DEPLOY:-0}" = 1 ] && exit 0
echo
echo "Candidat πToniC $VER installé sur $FORCE_IP. Aucun commit créé."
echo "Relancer MPC : ssh root@$FORCE_IP \"systemctl restart acvs\""
