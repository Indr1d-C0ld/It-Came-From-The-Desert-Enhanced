#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
: "${GHIDRA_INSTALL_DIR:?Set GHIDRA_INSTALL_DIR}" "${REA_ROOT:?Set REA_ROOT to a checkout of Indr1d-C0ld/rea}"
export PATH="${JAVA_HOME:?Set JAVA_HOME}/bin:$PATH"
tail -c +$((0x949a+1)) ../dshell.bin > recall040-slice.bin
node "$REA_ROOT/scripts/rea.mjs" decompile "$(realpath recall040-slice.bin)" 0x1949a --target-format raw-binary --architecture m68k --entry-point 0x1949a --provider ghidra --format json > recall040.json 2>recall040.log
