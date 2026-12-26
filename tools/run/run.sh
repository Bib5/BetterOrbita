#!/usr/bin/env bash
# Orbita's real program on a Mac, with a simulated console. Usage:
#   GAMES=<folder: one per title, with icon0.png and pic1.png> NAMES=<"CUSA00000 name" a line> FONTS=<folder with SST-*.otf> WORK=<a folder for what it makes> \
#   SQLITE=<folder of sqlite3.c> [DCORD=<folder of dcord-ps4>] bash tools/run/run.sh
# After build-mac.sh with the same DCORD: the files of that package are used.
set -euo pipefail
crash() { # the guard
  perl -e 'alarm 10; exec @ARGV' "$1" crash > /dev/null 2>&1 || code=$?
  [ "${code:-0}" = 137 ] && grep -q "^signal 11" "$CONSOLE/data/orbita-crash.txt" && grep -q "^stack" "$CONSOLE/data/orbita-crash.txt" && echo "OK   a crash ends it at once and says where" || echo "FAIL the crash guard (${code:-0})"
}
cd "$(dirname "$0")/../.."; HERE="$PWD"
T="${OO_PS4_TOOLCHAIN:-$HOME/.local/openorbis}"
W="$WORK/run${DCORD:+-dcord}"; ROOT="$W/console-$(date +%H%M%S)"; OUT="$W/pictures"
mkdir -p "$W/include" "$OUT" "$ROOT"/user/{app,appmeta,data} "$ROOT"/system/vsh/app/IFPS00002 "$ROOT"/data "$ROOT"/system/vsh/app/NPXS21007/sce_sys
[ -e "$W/include/orbis" ] || ln -s "$T/include/orbis" "$W/include/orbis"
for g in "$GAMES"/*/; do id="$(basename "$g")"; mkdir -p "$ROOT/user/app/$id"; cp -R "$g" "$ROOT/user/appmeta/$id"; done
cp ps4/build/pkg/sce_sys/param.sfo "$ROOT/system/vsh/app/NPXS21007/sce_sys/" # any will do
sed 's/^\(.\{9\}\) /\1=/' "$NAMES" > "$ROOT/user/data/ifps5_names.txt"
PKG="$HERE/ps4/build${DCORD:+-dcord}/pkg"
F=(-std=c++17 -O2 -w -Itools/run -Itools/preview -I"$W/include" -Itools/preview/shim -Iinclude -I"$SQLITE" "-DPACKAGE=\"$PKG\"" "-DFONTS=\"$FONTS\"" "-DROOT=std::string(getenv(\"CONSOLE\"))" "-DOUT=\"$OUT\"")
[ -f "$W/sqlite3.o" ] || cc -O1 -w -DSQLITE_THREADSAFE=0 -c "$SQLITE/sqlite3.c" -o "$W/sqlite3.o"
if [ -n "${DCORD:-}" ]; then
  DCORD="$(cd "$DCORD" && pwd)"
  c++ "${F[@]}" -DWITH_DCORD -I"$DCORD/ps4/ui" -I"$HERE/ps4/build-dcord/obj" "-DDCORD_FILES=\"$PKG/dcord/\"" -c tools/run/run.cpp -o "$W/run.o"
  cc -w -DWITH_DCORD -c tools/run/stubs.c -o "$W/stubs.o"
  make -s -C "$DCORD" -f ps4/ui/Makefile build/ui-mac/host_test HOST_OBJ="$W/run.o $W/stubs.o $W/sqlite3.o"
  cd "$DCORD"; CONSOLE="$ROOT" perl -e 'alarm 130; exec @ARGV' build/ui-mac/host_test; CONSOLE="$ROOT" crash build/ui-mac/host_test
else
  c++ "${F[@]}" -c tools/run/run.cpp -o "$W/run.o"; cc -w -c tools/run/stubs.c -o "$W/stubs.o"
  c++ "$W/run.o" "$W/stubs.o" "$W/sqlite3.o" -o "$W/run"; CONSOLE="$ROOT" perl -e 'alarm 100; exec @ARGV' "$W/run"; CONSOLE="$ROOT" crash "$W/run"
fi
