#!/bin/bash
# t17.sh [scene ...] hw=<ip>: polly2 dumps (dreamster's polly2-data) timed on a console (polly2-rtl docs/timing.md
# T17): pvr-tests/dumprender built with -DT17 (t17_run in its main.c): the whole frame with the display off and on,
# then each tile alone, STARTRENDER to each end-of-render bit. Those named, else every <scene>.pvrdmp and every
# vram_<scene>.bin of the dumps folder. One console run a dump (run2.sh: the console lock is taken per dump, so other
# console work interleaves). The T17 lines of each dump in $OUT/logs/<scene>.log (OUT: T17_OUT, else
# /tmp/pvr_tests/t17); a dump with a complete log is not run again. The sweep stops at the first dump whose program
# did not finish ("T17 end" missing): the console may need a power cycle. Then t17_table.py makes the tables.
HERE=$(cd "$(dirname "$0")" && pwd)
DUMPS=${DUMPS:-$(cd "$HERE/../dreamster/polly2-rtl/polly2-data/dumps" 2>/dev/null && pwd)}
[ -n "$DUMPS" ] || { echo "t17: no dumps (DUMPS=<folder>)"; exit 1; }
HW=""; SCENES=()
for a in "$@"; do case $a in hw=*) HW=$a ;; *) SCENES+=("$a") ;; esac; done
[ -n "$HW" ] || { sed -n 2,8p "$0"; exit 1; }
if [ ${#SCENES[@]} -eq 0 ]; then
  for f in "$DUMPS"/*.pvrdmp; do SCENES+=("$(basename "$f" .pvrdmp)"); done
  for f in "$DUMPS"/vram_*.bin; do s=$(basename "$f" .bin); s=${s#vram_}; [[ $s == out_* ]] || SCENES+=("$s"); done
fi
OUT=${T17_OUT:-/tmp/pvr_tests/t17}
# dc-tool's output line by line, so that a run killed by run2.sh's timeout still leaves what the program printed
export DCTOOL="stdbuf -oL ${DCTOOL:-$HERE/../shrike4-rtl/build/tools/dcload-ip/host-src/tool/dc-tool-ip}"
export PVR_TESTS=$OUT/runs
W=$PVR_TESTS/dumprender
mkdir -p $OUT/logs $PVR_TESTS
for s in "${SCENES[@]}"; do
  log=$OUT/logs/$s.log
  grep -q "^T17 end" $log 2> /dev/null && continue
  DEFS="-DDUMPS=\"$DUMPS\" -DSCENE=\"$s\" -DT17"
  [ ! -f "$DUMPS/vram_$s.bin" ] && DEFS="$DEFS -DPVRDMP"
  start=$(date +%s)
  rm -f $W/build/hw.log
  TEST_DEFS="$DEFS" HW_TIMEOUT=${HW_TIMEOUT:-180} bash "$HERE/run2.sh" dumprender $HW > /dev/null 2>&1
  grep -a "^T17\|^dumprender:\|^pvrio:" $W/build/hw.log 2> /dev/null | tr -d '\r' > $log
  n=$(grep -c "^T17 F" $log); tmo=$(grep -c "^T17 timeout" $log)
  echo "$s: $n frame renders, $(grep -c '^T17 P' $log) tiles, timeouts $tmo, $(( $(date +%s) - start )) s" | tee -a $OUT/summary.txt
  # after a timeout the core goes on with that render, and video memory accesses wait for it (minutes): the next
  # program's load would hang behind it, so the console gets T17_COOL seconds (600) first
  [ "$tmo" -gt 0 ] && sleep ${T17_COOL:-600}
  if ! grep -q "^T17 end" $log; then
    echo "t17: $s did not finish (hw.log: $W/build/hw.log); stopping" | tee -a $OUT/summary.txt
    cp $W/build/hw.log $OUT/logs/$s.hwlog 2> /dev/null
    exit 2
  fi
done
