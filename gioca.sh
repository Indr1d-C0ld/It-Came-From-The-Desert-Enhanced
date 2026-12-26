#!/bin/bash
# Avvia Segnale 57 (motore C++), compilandolo la prima volta.
cd "$(dirname "$0")"
[[ -x engine/build/segnale57 ]] || engine/costruisci.sh
exec engine/build/segnale57 "$@"
