#!/bin/bash
# macOS (and Linux) test run, the counterpart of run.ps1. Starts the game for N seconds and writes its last image to
# _work/shots/<tag>.png. By default the game runs in background mode (SWR_BACKGROUND=1): hidden window, muted, the
# real pad and keyboard ignored, so a test does not disturb someone using the Mac. -f shows the window as usual.
#   tools/dev/run.sh [-s seconds] [-t tag] [-k script] [-g game folder] [-f]
#   -k "ms:hex,ms:hex": Switch buttons pressed at those times (hex HidNpadButton bits: 1 A, 2 B, 0x400 +, 0xC0 L+R)
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
seconds=40; tag=run; script=""; game="$root/_work/mac/game"; fg=0
while getopts "s:t:k:g:f" o; do
  case $o in s) seconds=$OPTARG;; t) tag=$OPTARG;; k) script=$OPTARG;; g) game=$(cd "$OPTARG" && pwd);; f) fg=1;; *) exit 2;; esac
done
exe="$game/Jamboree"
[ -x "$exe" ] || { echo "Test executable not found at $exe" >&2; exit 1; }
if pgrep -x Jamboree >/dev/null; then echo "The game is already running. Close it before starting a test." >&2; exit 1; fi
out="$root/_work/shots"; mkdir -p "$out"
args=(--seconds="$seconds" --shot="$out/$tag")
[ -n "$script" ] && args+=(--script="$script")
if [ $fg = 1 ]; then export SWR_BACKGROUND=; else export SWR_BACKGROUND=1; fi
cd "$game"
set +e; "$exe" "${args[@]}"; code=$?; set -e
echo "exit code $code"
if [ -f "$out/$tag.ppm" ]; then
  if command -v sips >/dev/null; then sips -s format png "$out/$tag.ppm" --out "$out/$tag.png" >/dev/null && rm "$out/$tag.ppm"; echo "image: $out/$tag.png"
  else echo "image: $out/$tag.ppm"; fi
fi
