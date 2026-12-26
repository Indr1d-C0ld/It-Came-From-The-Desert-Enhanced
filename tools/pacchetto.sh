#!/bin/bash
# I pacchetti pronti, in engine/build: tools/pacchetto.sh [linux] [debian] [windows]   (senza argomenti li fa tutti)
#   segnale57-<versione>-linux-x86_64.tar.gz     si estrae e si avvia; porta con sé SDL3 e sndio (da tools/deps/sysroot)
#   segnale57_<versione>_amd64.deb               per Debian 13 e derivate; SDL3 è quella del sistema
#   segnale57-<versione>-windows-x86_64.zip      compilato da qui con llvm-mingw (tools/windows.cmake); porta con sé SDL3.dll
#   SHA256SUMS.txt                             le impronte dei pacchetti di questa versione
# Ognuno si compila in una cartella sua e non contiene percorsi locali. Le date vengono dal commit: stesso commit, stessi file.
set -euo pipefail
umask 022
RADICE="$(cd "$(dirname "$0")/.." && pwd)"
SYSROOT="$RADICE/tools/deps/sysroot/usr"; LIB="$SYSROOT/lib/x86_64-linux-gnu"
USCITA="$RADICE/engine/build"; B="$USCITA/pacchetto"
V="$(sed -n 's/^project(segnale57 VERSION \([0-9.]*\).*/\1/p' "$RADICE/engine/CMakeLists.txt")"
SOURCE_DATE_EPOCH="$(git -C "$RADICE" log -1 --format=%ct)"; export SOURCE_DATE_EPOCH
DATA="$(date -u -d "@$SOURCE_DATE_EPOCH" +%F)"
PREFISSO="-ffile-prefix-map=$RADICE=."

pulito() { if command grep -rlaF "$RADICE" "$1" || command grep -rlaF "$HOME" "$1"; then echo "percorsi locali nel pacchetto" >&2; exit 1; fi; }
riempi() { sed -e "s/@VERSIONE@/$V/g" -e "s/@DATA@/$DATA/g" "$1"; }
documenti() { mkdir -p "$1"; mkdir -p "$1/docs"; cp "$RADICE/docs/MOD.md" "$1/docs/"; find "$1" -type d -exec chmod 755 {} +; find "$1/docs" -type f -exec chmod 644 {} +; }

# Dati e mod come stanno nel repository, senza le risorse ricavate dagli originali: quelle non devono passare mai.
dati() {
  mkdir -p "$1/data"; cp -r "$RADICE/data/caratteri" "$RADICE/data/guida.tsv" "$RADICE/data/obiettivi.tsv" "$RADICE/data/ricetta.bin" "$1/data/"; cp -r "$RADICE/mod" "$1/"
  find "$1/data" "$1/mod" -type d -exec chmod 755 {} +; find "$1/data" "$1/mod" -type f -exec chmod 644 {} +
  if find "$1" \( -name risorse.bin -o -name testi.tsv -path '*estratti*' -o -iname '*.adf' -o -iname '*.mid' -o -iname '*.exe' -not -name segnale57.exe \) | command grep -q .; then echo "file originali nel pacchetto" >&2; exit 1; fi
}
licenze() { mkdir -p "$1"; install -m644 "$RADICE/data/caratteri/LICENZA.txt" "$1/Terminus.txt"; }
leggimi() { riempi "$RADICE/engine/piattaforma/LEGGIMI.txt" | sed -e "s|@PROGRAMMA@|$1|g" -e "s|@CASA@|$2|g" -e "s|@AVVISO@|$3|" -e "s|@NOTICE@|$4|"; }
SENZA=(-DSEGNALE_DATI:STRING=data)                 # nei pacchetti che si estraggono i dati stanno accanto al programma

linux() {
  local nome="segnale57-$V-linux-x86_64"; local d="$B/$nome"
  cmake -S "$RADICE/engine" -B "$B/cmake" -G Ninja "${SENZA[@]}" -DCMAKE_PREFIX_PATH="$SYSROOT" -DCMAKE_SKIP_BUILD_RPATH=ON -DCMAKE_CXX_FLAGS="$PREFISSO" \
    -DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc -Wl,--disable-new-dtags -Wl,-rpath,'\$ORIGIN/lib' -Wl,-rpath-link,$LIB" >/dev/null
  cmake --build "$B/cmake" --target segnale57 -j "${FILI:-8}" >/dev/null
  rm -rf "$d"; mkdir -p "$d/lib" "$d/licenze"
  strip -o "$d/segnale57" "$B/cmake/segnale57"; chmod 755 "$d/segnale57"; dati "$d"; licenze "$d/licenze"
  for l in libSDL3.so.0 libsndio.so.7; do cp -L "$LIB/$l" "$d/lib/$l"; chmod 644 "$d/lib/$l"; done
  install -m644 "$SYSROOT/share/doc/libsdl3-0/copyright" "$d/licenze/SDL3.txt"; install -m644 "$SYSROOT/share/doc/libsndio7.0/copyright" "$d/licenze/sndio.txt"
  install -m644 "$RADICE/LICENSE" "$d/LICENSE.txt"; documenti "$d"; leggimi ./segnale57 '~/.local/share/Melchior/Segnale57/' '' '' > "$d/LEGGIMI.txt"; pulito "$d"
  tar -C "$B" --sort=name --owner=0 --group=0 --numeric-owner --mtime="@$SOURCE_DATE_EPOCH" -cf - "$nome" | gzip -9n > "$USCITA/$nome.tar.gz"
}

debian() {
  local d="$B/debian/radice" f="$RADICE/engine/piattaforma" doc
  cmake -S "$RADICE/engine" -B "$B/cmake-debian" -G Ninja -DSEGNALE_DATI:STRING=/usr/share/games/segnale57/data -DCMAKE_PREFIX_PATH="$SYSROOT" -DCMAKE_SKIP_RPATH=ON -DCMAKE_CXX_FLAGS="$PREFISSO -fstack-protector-strong -fcf-protection" \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DCMAKE_EXE_LINKER_FLAGS="-pie -Wl,-z,relro,-z,now -Wl,--as-needed -Wl,-rpath-link,$LIB" >/dev/null
  cmake --build "$B/cmake-debian" --target segnale57 -j "${FILI:-8}" >/dev/null
  rm -rf "$B/debian"; mkdir -p "$d/DEBIAN" "$d/usr/games" "$B/debian/debian"; doc="$d/usr/share/doc/segnale57"
  strip --remove-section=.comment --remove-section=.note -o "$d/usr/games/segnale57" "$B/cmake-debian/segnale57"; chmod 755 "$d/usr/games/segnale57"
  dati "$d/usr/share/games/segnale57"
  install -Dm644 "$f/debian/it.melchior.segnale57.desktop" "$d/usr/share/applications/it.melchior.segnale57.desktop"
  mkdir -p "$d/usr/share/metainfo" "$d/usr/share/man/man6"; riempi "$f/debian/it.melchior.segnale57.metainfo.xml" > "$d/usr/share/metainfo/it.melchior.segnale57.metainfo.xml"
  for n in 16 24 32 48 64 128 256; do install -Dm644 "$f/emblema/segnale57-$n.png" "$d/usr/share/icons/hicolor/${n}x$n/apps/it.melchior.segnale57.png"; done
  riempi "$f/debian/segnale57.6" | gzip -9n > "$d/usr/share/man/man6/segnale57.6.gz"
  documenti "$doc"
  printf 'segnale57 (%s) stable; urgency=medium\n\n  * https://github.com/Indr1d-C0ld/Segnale-57/releases/tag/v%s\n\n -- Indr1d-C0ld <102763446+Indr1d-C0ld@users.noreply.github.com>  %s\n' "$V" "$V" "$(LC_ALL=C date -u -R -d "@$SOURCE_DATE_EPOCH")" | gzip -9n > "$doc/changelog.gz"
  cat > "$doc/copyright" <<'C'
Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/
Upstream-Name: Segnale 57
Source: https://github.com/Indr1d-C0ld/Segnale-57

Files: *
Copyright: 2026 Indr1d-C0ld
License: GPL-3
 On Debian systems, the full text is in /usr/share/common-licenses/GPL-3.

Files: data/caratteri/*
Copyright: Dimitar Toshkov Zhekov
License: OFL-1.1
@OFL@
C
  python3 - "$doc/copyright" "$RADICE/data/caratteri/LICENZA.txt" <<'P'
import sys
c, l = sys.argv[1:]; t = "\n".join(" " + (r.rstrip() or ".") for r in open(l, encoding="utf8").read().strip().split("\n")); s = open(c).read().replace("@OFL@", t); open(c, "w").write(s)
P
  chmod 644 "$doc/copyright" "$doc/changelog.gz"
  # le dipendenze di sistema le calcola dpkg-shlibdeps; SDL3 si dichiara a mano, perché qui sta nella cartella delle dipendenze e non nel sistema
  printf 'Source: segnale57\n\nPackage: segnale57\nArchitecture: amd64\n' > "$B/debian/debian/control"
  local dip; dip="$(cd "$B/debian" && dpkg-shlibdeps -O --ignore-missing-info -l"$LIB" radice/usr/games/segnale57 2>/dev/null | sed -n 's/^shlibs:Depends=//p')"
  [[ "$dip" == *libc6* && "$dip" == *libstdc++6* ]] || { echo "dipendenze non trovate: $dip" >&2; exit 1; }
  [[ "$dip" == *libsdl3-0* ]] || dip="$dip, libsdl3-0 (>= 3.2.0)"
  cat > "$d/DEBIAN/control" <<C
Package: segnale57
Version: $V
Architecture: amd64
Maintainer: Indr1d-C0ld <102763446+Indr1d-C0ld@users.noreply.github.com>
Installed-Size: $(du -sk --apparent-size "$d/usr" | cut -f1)
Depends: $dip
Section: games
Priority: optional
Homepage: https://github.com/Indr1d-C0ld/Segnale-57
Description: tributo a It Came from the Desert, in pixel art
 Nevada, 1951: una meteora cade vicino a Lizard Breath e qualcosa comincia a
 scavare. Quindici giorni per indagare, convincere la gente, combattere, volare
 e guidare, con un paese che vive per conto suo. In italiano e in inglese.
 .
 Servono i tre dischi Amiga del gioco del 1989, che non sono compresi: il
 programma li chiede la prima volta. Non usa la rete.
C
  (cd "$d" && find usr -type f -print0 | sort -z | xargs -0 md5sum > DEBIAN/md5sums); find "$d" -type d -exec chmod 755 {} +; chmod 644 "$d"/DEBIAN/*; pulito "$d"
  dpkg-deb --root-owner-group -Zxz --build "$d" "$USCITA/segnale57_${V}_amd64.deb" >/dev/null
}

windows() {
  local nome="segnale57-$V-windows-x86_64"; local d="$B/$nome" m="${LLVM_MINGW:-$RADICE/tools/deps/windows/llvm-mingw}" s="${SDL3_MINGW:-$RADICE/tools/deps/windows/sdl3}"
  local vero; vero="$(readlink -f "$m")"
  cmake -S "$RADICE/engine" -B "$B/cmake-windows" -G Ninja "${SENZA[@]}" -DCMAKE_TOOLCHAIN_FILE="$RADICE/tools/windows.cmake" -DCMAKE_CXX_FLAGS="$PREFISSO -ffile-prefix-map=$vero=llvm-mingw" >/dev/null
  cmake --build "$B/cmake-windows" --target segnale57 -j "${FILI:-8}" >/dev/null
  rm -rf "$d"; mkdir -p "$d/licenze"
  "$m/bin/x86_64-w64-mingw32-strip" -o "$d/segnale57.exe" "$B/cmake-windows/segnale57.exe"; dati "$d"; licenze "$d/licenze"
  "$m/bin/x86_64-w64-mingw32-strip" -o "$d/SDL3.dll" "$s/bin/SDL3.dll"
  local estranee; estranee="$(for f in "$d"/*.exe "$d"/*.dll; do "$m/bin/llvm-objdump" -p "$f" | sed -n 's/.*DLL Name: //p'; done | sort -uf | command grep -viE '^(SDL3|KERNEL32|USER32|GDI32|SHELL32|ADVAPI32|OLE32|OLEAUT32|IMM32|SETUPAPI|VERSION|WINMM|msvcrt)\.dll$|^api-ms-win-crt-' || true)"
  [[ -z "$estranee" ]] || { echo "DLL che non sono di Windows: $estranee" >&2; exit 1; }
  documenti "$d"; cp "$RADICE/LICENSE" "$d/LICENSE.txt"; cp "$s/LICENSE.txt" "$d/licenze/SDL3.txt"
  cp "$m/LICENSE.TXT" "$d/licenze/LLVM-libcxx.txt"; cp "$m/x86_64-w64-mingw32/share/mingw32/COPYING.MinGW-w64-runtime.txt" "$d/licenze/mingw-w64.txt"; cp "$m/x86_64-w64-mingw32/share/mingw32/COPYING.winpthreads.txt" "$d/licenze/winpthreads.txt"
  leggimi segnale57.exe '%APPDATA%\\Melchior\\Segnale57' '\n  Il programma non ha una firma digitale: la prima volta Windows può mostrare un avviso di\n  SmartScreen. L’impronta del file si controlla con SHA256SUMS.txt, nella pagina della release.\n  Serve Windows 10 (1903 o successivo) o 11, a 64 bit.' '\n  The program is not signed: Windows may show a SmartScreen warning the first time. Check the\n  file against SHA256SUMS.txt on the release page. Windows 10 (1903 or later) or 11, 64-bit.' | sed 's/$/\r/' | { printf '\xef\xbb\xbf'; cat; } > "$d/LEGGIMI.txt"; pulito "$d"
  if command grep -rlaF "$vero" "$d"; then echo "percorsi locali nel pacchetto" >&2; exit 1; fi
  python3 - "$B" "$nome" "$USCITA/$nome.zip" <<'P'
import os, pathlib, sys, time, zipfile
base, nome, uscita = sys.argv[1:]; quando = time.gmtime(int(os.environ["SOURCE_DATE_EPOCH"]))[:6]
with zipfile.ZipFile(uscita, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for f in sorted(p for p in pathlib.Path(base, nome).rglob("*") if p.is_file()):
        i = zipfile.ZipInfo(f.relative_to(base).as_posix(), quando); i.compress_type = zipfile.ZIP_DEFLATED; i.create_system = 3; i.external_attr = 0o100644 << 16
        z.writestr(i, f.read_bytes())
P
}

[[ $# -gt 0 ]] || set -- linux debian windows
for a in "$@"; do case "$a" in linux|debian|windows) "$a";; *) echo "pacchetto sconosciuto: $a" >&2; exit 2;; esac; done
cd "$USCITA"; shopt -s nullglob; sha256sum "segnale57-$V-"*.tar.gz "segnale57_${V}_"*.deb "segnale57-$V-"*.zip | tee SHA256SUMS.txt
