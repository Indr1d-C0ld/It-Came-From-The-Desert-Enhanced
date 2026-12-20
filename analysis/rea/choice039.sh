#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
: "${GHIDRA_INSTALL_DIR:?Set GHIDRA_INSTALL_DIR}" "${REA_ROOT:?Set REA_ROOT to a checkout of Indr1d-C0ld/rea}"
export PATH="${JAVA_HOME:?Set JAVA_HOME}/bin:$PATH"
tail -c +$((0x92fe+1)) ../dshell.bin > choice039-slice.bin
node "$REA_ROOT/scripts/rea.mjs" decompile "$(realpath choice039-slice.bin)" 0x192fe --target-format raw-binary --architecture m68k --entry-point 0x192fe --provider ghidra --format json > choice039.json 2>choice039.log
