#!/bin/bash
# Odyssey test run from a saved copy (SAVE=dir under save/, default smo-latest-20261209: the end of playtest 2).
# usage: bash src/tools/play2_run.sh <log name> <until frame> [extra env assignments...]
# Plays a fresh copy of the save each time; save/smo is put back afterwards. Screenshots -> build/frame_*.png.
LOG=$1; UNTIL=$2; shift 2
cd /c/Users/JoCal/Desktop/smo-recomp
[ -d save/smo-hold ] && { echo "save/smo-hold exists, abort"; exit 1; }
mv save/smo save/smo-hold
trap 'rm -rf save/smo; mv save/smo-hold save/smo' EXIT
cp -r save/${SAVE:-smo-latest-20261209} save/smo
rm -f build/frame_*.png
( export PATH="/c/msys64/ucrt64/bin:$PATH" LARECOMP_SCREENSHOT_EVERY=${SHOT_EVERY:-200} LARECOMP_INPUT="${INPUT:-1300:A:40,2200:A:40}"
  for kv in "$@"; do export "$kv"; done
  exec ./smo.exe --play extracted > $LOG 2>&1 ) &
pid=$!
for t in $(seq 1 400); do
  sleep 1
  last=$(ls build/frame_*.png 2>/dev/null | sed 's/.*frame_0*//;s/\.png//' | sort -n | tail -1)
  [ -n "$last" ] && [ "$last" -ge $UNTIL ] && break
  kill -0 $pid 2>/dev/null || break
done
taskkill //F //IM smo.exe >/dev/null 2>&1; wait $pid 2>/dev/null; sleep 2
echo "last frame $last"
