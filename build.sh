#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
command -v qemu-m68k >/dev/null || { echo "Install qemu-user (qemu-m68k) first." >&2; exit 1; }
python3 analysis/scripts/check_inputs.py
(
 cd analysis
 mkdir -p research i18n
 python3 scripts/ofs.py > ofs.tsv
 for step in index hunk move atlas layers story hours routes under swarm hospital predicate ice blades front terrain chase embers geez command alert journey fuel; do
  echo ">> $step"
  python3 "scripts/$step.py"
 done
)
(
 cd enhanced
 python3 opening.py
 node pack.mjs
)
echo 'Open enhanced/LeVociDellaNotte.html'
