#!/bin/bash
# Odyssey run under RenderDoc with a capture of frame AT (+COUNT frames): like play2_run.sh (a copy of save SAVE,
# input INPUT, save/smo put back afterwards). Captures -> build/rdoc/smo_frame*.rdc (device.c rdoc_frame).
# usage: bash src/tools/rdoc_run.sh <log name> <capture frame> [extra env assignments...]
LOG=$1; AT=$2; shift 2
cd /c/Users/JoCal/Desktop/smo-recomp
[ -d save/smo-hold ] && { echo "save/smo-hold exists, abort"; exit 1; }
mv save/smo save/smo-hold
trap 'rm -rf save/smo; mv save/smo-hold save/smo' EXIT
cp -r save/${SAVE:-smo-cascade-20261209} save/smo
mkdir -p build/rdoc
before=$(ls build/rdoc/*.rdc 2>/dev/null | wc -l)
( export PATH="/c/msys64/ucrt64/bin:$PATH" LARECOMP_INPUT="${INPUT:-1300:A:40,2200:A:40,2700:A:40}" \
         LARECOMP_RDOC_FRAME="$AT${COUNT:+,$COUNT}"
  for kv in "$@"; do export "$kv"; done
  exec "/c/Program Files/RenderDoc/renderdoccmd.exe" capture -w -d "$(cygpath -w "$PWD")" \
       "$(cygpath -w "$PWD/smo.exe")" --play extracted > $LOG 2>&1 ) &
pid=$!
want=$((before + ${COUNT:-1}))
for t in $(seq 1 600); do
  sleep 1
  n=$(ls build/rdoc/*.rdc 2>/dev/null | wc -l)
  [ "$n" -ge "$want" ] && { sleep 8; break; }   # (let the last capture finish writing)
  kill -0 $pid 2>/dev/null || break
done
[ -r /proc/$pid/winpid ] && taskkill //F //T //PID $(cat /proc/$pid/winpid) >/dev/null 2>&1; wait $pid 2>/dev/null; sleep 2
ls -la build/rdoc/*.rdc 2>/dev/null | tail -${COUNT:-1}
