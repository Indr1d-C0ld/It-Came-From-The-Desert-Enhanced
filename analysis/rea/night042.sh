#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
: "${GHIDRA_INSTALL_DIR:?Set GHIDRA_INSTALL_DIR}" "${REA_ROOT:?Set REA_ROOT to a checkout of Indr1d-C0ld/rea}"
export PATH="${JAVA_HOME:?Set JAVA_HOME}/bin:$PATH"
tail -c +$((0x5406+1)) ../dshell.bin > night042-slice.bin
node "$REA_ROOT/scripts/rea.mjs" decompile "$(realpath night042-slice.bin)" 0x15406 --target-format raw-binary --architecture m68k --entry-point 0x15406 --provider ghidra --format json > night042.json 2>night042.log
