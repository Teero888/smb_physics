#!/bin/bash
# Builds smb_fceux from a checkout of FCEUX: only its core, no window.
#
#   build_fceux.sh FCEUX_DIR BUILD_DIR [JOBS]
set -eu
here=$(cd "$(dirname "$0")" && pwd)
export SRC=$(cd "$1/src" && pwd)
mkdir -p "$2/o"
cd "$2"
echo "extern int pal_emulation;" > pre.h
one() {
  out="o/$(echo "${1#"$SRC"/}" | tr / _).o"
  [ -s "$out" ] && return
  pre=()
  [[ $1 == */src/fceu.cpp ]] && pre=(-include "$SRC/types.h" -include "$SRC/git.h" -include "$SRC/file.h" -include "$SRC/driver.h" -include ./pre.h)
  g++ -std=c++17 -O2 -w -DPSS_STYLE=1 -DLSB_FIRST -DHAVE_ASPRINTF -DFRAMESKIP -I"$SRC" "${pre[@]}" -c "$1" -o "$out"
}
export -f one
ls "$SRC"/*.cpp "$SRC"/boards/*.c* "$SRC"/input/*.cpp "$SRC"/utils/*.cpp "$SRC"/drivers/common/nes_ntsc.c \
  "$SRC"/drivers/common/{hq2x,hq3x,scale2x,scale3x,scalebit,vidblit,os_utils,cheat}.cpp |
  grep -v lua-engine | xargs -P "${3:-4}" -I{} bash -c 'set -eu; one "$1"' _ {}
g++ -std=c++17 -O2 -w -DPSS_STYLE=1 -DLSB_FIRST -I"$SRC" -c "$here/fceux.cpp" -o o/driver.o
g++ o/*.o -lz -o smb_fceux
