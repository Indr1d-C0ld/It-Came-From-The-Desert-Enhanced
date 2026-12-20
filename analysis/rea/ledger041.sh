#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
: "${GHIDRA_INSTALL_DIR:?Set GHIDRA_INSTALL_DIR}" "${REA_ROOT:?Set REA_ROOT to a checkout of Indr1d-C0ld/rea}"
export PATH="${JAVA_HOME:?Set JAVA_HOME}/bin:$PATH"
tail -c +$((0x9426+1)) ../dshell.bin > ledger041-slice.bin
node "$REA_ROOT/scripts/rea.mjs" decompile "$(realpath ledger041-slice.bin)" 0x19426 --target-format raw-binary --architecture m68k --entry-point 0x19426 --provider ghidra --format json > ledger041.json 2>ledger041.log
