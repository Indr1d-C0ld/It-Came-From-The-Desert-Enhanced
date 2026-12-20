#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
: "${GHIDRA_INSTALL_DIR:?Set GHIDRA_INSTALL_DIR}" "${REA_ROOT:?Set REA_ROOT to a checkout of Indr1d-C0ld/rea}"
export PATH="${JAVA_HOME:?Set JAVA_HOME}/bin:$PATH"
tail -c +$((0x91fe+1)) ../dshell.bin > proof038-slice.bin
node "$REA_ROOT/scripts/rea.mjs" decompile "$(realpath proof038-slice.bin)" 0x191fe --target-format raw-binary --architecture m68k --entry-point 0x191fe --provider ghidra --format json > proof038.json 2>proof038.log
