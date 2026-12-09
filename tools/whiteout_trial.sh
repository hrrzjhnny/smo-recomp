#!/bin/bash
# Odyssey resume-save white-out trial: N runs, brightness of the first screenshot >= frame 2400
# (white ~234-255, dark ~38). usage: bash src/tools/whiteout_trial.sh N tag
# Needs save/smo-resume-waterfall; restores save/smo afterwards.
N=$1; TAG=$2
cd /c/Users/JoCal/Desktop/smo-recomp
[ -d save/smo-newgame-cap ] && { echo "save/smo-newgame-cap already exists, abort"; exit 1; }
mv save/smo save/smo-newgame-cap
trap 'rm -rf save/smo; mv save/smo-newgame-cap save/smo' EXIT
for i in $(seq 1 $N); do
  rm -rf save/smo; cp -r save/smo-resume-waterfall save/smo
  rm -f build/frame_*.png
  ( export PATH="/c/msys64/ucrt64/bin:$PATH" LARECOMP_SCREENSHOT_EVERY=50 LARECOMP_INPUT="1300:A:40,2200:A:40"
    exec ./smo.exe --play extracted > trial_${TAG}_$i.log 2>&1 ) &
  pid=$!
  for t in $(seq 1 240); do
    sleep 1
    last=$(ls build/frame_*.png 2>/dev/null | sed 's/.*frame_0*//;s/\.png//' | sort -n | tail -1)
    [ -n "$last" ] && [ "$last" -ge 2450 ] && break
    kill -0 $pid 2>/dev/null || break
  done
  taskkill //F //IM smo.exe >/dev/null 2>&1; wait $pid 2>/dev/null; sleep 2
  shot=$(ls build/frame_*.png 2>/dev/null | sed 's/.*frame_0*//;s/\.png//' | sort -n | awk '$1>=2400' | head -1)
  if [ -z "$shot" ]; then echo "run $i: no shot >= 2400 (last $last)"; continue; fi
  f=$(printf "build/frame_%05d.png" $shot)
  b=$(python -c "from PIL import Image,ImageStat;import sys;print(round(ImageStat.Stat(Image.open(sys.argv[1]).convert('L')).mean[0],1))" "$f")
  echo "run $i: frame $shot brightness $b"
done
