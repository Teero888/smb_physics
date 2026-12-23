#!/bin/bash
# Lines up, records and checks every movie of the corpus:
#
#   run_corpus.sh ROM INPUTS_DIR OUT_DIR TOOLS_DIR [JOBS]
#
# TOOLS_DIR holds smb_align, smb_oracle and smb_check_trace. For each movie
# OUT_DIR gets NAME.inp (one input per vertical blank), NAME.trace.zst and
# NAME.txt. Movies that have a NAME.txt are not run again.
set -u
export ROM=$1 IN=$2 OUT=$3 TOOLS=$4
jobs=${5:-4}
mkdir -p "$OUT"

one() {
  name=$(basename "$1" .inp)
  [ -s "$OUT/$name.txt" ] && return
  ram=()
  [ -f "$IN/$name.ram" ] && ram=(--ram "$IN/$name.ram")
  {
    "$TOOLS/smb_align" "$ROM" "$1" "$OUT/$name.inp" &&
      "$TOOLS/smb_oracle" "$ROM" "$OUT/$name.inp" "$OUT/$name.trace" "${ram[@]}" &&
      "$TOOLS/smb_check_trace" "$ROM" "$OUT/$name.trace"
  } > "$OUT/$name.part" 2>&1
  echo "exit $?" >> "$OUT/$name.part"
  zstd -q -f --rm "$OUT/$name.trace"
  mv "$OUT/$name.part" "$OUT/$name.txt"
}
export -f one
ls -rS "$IN"/*.inp | xargs -P "$jobs" -I{} bash -c 'one "$1"' _ {}
