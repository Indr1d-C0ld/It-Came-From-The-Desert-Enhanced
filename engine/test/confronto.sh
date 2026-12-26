#!/bin/bash
# Stesse partite in C++ e in JavaScript: le impronte di ogni passo devono coincidere. Uso: confronto.sh BANCO [PRIMO] [QUANTI] [--discesa]
set -euo pipefail
QUI="$(cd "$(dirname "$0")" && pwd)"
[[ -f "$QUI/../../analysis/research/admissions.json" ]] || { echo "mancano le tabelle di analysis/research: si salta"; exit 77; }      # vengono dagli originali, nel repo pubblico non ci sono
T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
"$1" "${2:-0}" "${3:-5000}" ${4:-} > "$T/cpp"
node "$QUI/oracolo.mjs" "${2:-0}" "${3:-5000}" ${4:-} > "$T/js"
if ! cmp -s "$T/cpp" "$T/js"; then echo "DIVERSI"; diff "$T/cpp" "$T/js" | head; exit 1; fi
echo "$(wc -l < "$T/cpp") partite identiche, $(awk '{n+=$3} END {print n}' "$T/cpp") passi; esiti: $(awk '{print $4}' "$T/cpp" | sort | uniq -c | awk '{printf "%s×%s ", $2, $1}')"
