#!/bin/bash
# Compila Segnale 57. Usa SDL3 da tools/deps/sysroot se c'è, altrimenti quella del sistema.
#   engine/costruisci.sh            compila; se ci sono i dischi in pre_assets ne ricava anche le risorse
#   engine/costruisci.sh --prove    compila e lancia le prove
#   engine/costruisci.sh --estrai   rifà le risorse con estrai.mjs e la ricetta: solo per chi sviluppa, serve tutto il materiale di ricerca
set -euo pipefail
RADICE="$(cd "$(dirname "$0")/.." && pwd)"
SYSROOT="$RADICE/tools/deps/sysroot/usr"
BUILD="${SEGNALE_BUILD:-$RADICE/engine/build}"
E="$RADICE/data/estratti"
prove=0 estrai=0
for a in "$@"; do case "$a" in --prove) prove=1;; --estrai) estrai=1;; *) echo "opzione sconosciuta: $a" >&2; exit 2;; esac; done
if [[ $estrai -eq 1 ]]; then node "$RADICE/engine/strumenti/estrai.mjs"; fi
opzioni=()
if [[ -d "$SYSROOT" ]]; then opzioni=(-DCMAKE_PREFIX_PATH="$SYSROOT" -DCMAKE_BUILD_RPATH="$SYSROOT/lib/x86_64-linux-gnu" -DCMAKE_EXE_LINKER_FLAGS="-Wl,--disable-new-dtags"); fi
cmake -S "$RADICE/engine" -B "$BUILD" -G Ninja "${opzioni[@]}" >/dev/null
cmake --build "$BUILD"
if [[ $estrai -eq 1 ]]; then "$BUILD/ricetta" fai "$RADICE/pre_assets" "$E" "$RADICE/data/ricetta.bin" >/dev/null; fi
if [[ -d "$RADICE/pre_assets" && ( ! -s "$E/risorse.bin" || ! -s "$E/testi.tsv" || "$RADICE/data/ricetta.bin" -nt "$E/risorse.bin" ) ]]; then
  "$BUILD/ricetta" usa "$RADICE/pre_assets" "$RADICE/data/ricetta.bin" "$E" || echo "Senza i tre dischi le risorse le chiederà il gioco."
fi
if [[ $prove -eq 1 ]]; then ctest --test-dir "$BUILD" --output-on-failure; fi
