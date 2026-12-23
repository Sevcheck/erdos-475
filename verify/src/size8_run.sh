#!/bin/bash
# size8_run.sh m p dir K lvl_binary -- level-by-level exact search (adapted from theory/k4-claude/run_levels.sh,
# same steps, binary path passed in). Resumable: skips finished slices and levels.
m=$1; p=$2; D=$3; K=$4; B=$5
mkdir -p $D; [ -f $D/lv0.bin ] || $B init $m $p $D 0
L=0
while true; do
  [ -f $D/lv$L.bin ] || { echo "missing lv$L.bin"; exit 1; }
  cnt=$(python3 -c "import struct;print(struct.unpack('<Q',open('$D/lv$L.bin','rb').read(8))[0])")
  echo "$(date -u +%H:%M:%S) level $L: $cnt nodes" >> $D/progress.log
  [ "$cnt" = "0" ] && break
  if [ ! -f $D/lv$((L+1)).bin ]; then
    for k in $(seq 0 $((K-1))); do
      if ! grep -q DONE $D/lv${L}_$k.stat 2>/dev/null || [ ! -f $D/lv${L}_$k.kids ]; then
        $B expand $m $p $D $L $k $K 2> $D/lv${L}_$k.err &
      fi
    done
    wait
    for k in $(seq 0 $((K-1))); do grep -q DONE $D/lv${L}_$k.stat || { echo "slice $k failed at level $L" >> $D/progress.log; exit 1; }; done
    $B merge $m $p $D $L $K >> $D/progress.log || exit 1
    rm -f $D/lv${L}_*.kids
  fi
  L=$((L+1))
done
echo "$(date -u +%H:%M:%S) FINISHED" >> $D/progress.log
cat $D/lv*_*.stat | grep -E "^m=|leaf" > $D/summary.txt
grep -h "witness primes:" $D/lv*_*.stat | tr ' ' '\n' | grep -E '^[0-9]+$' | sort -n -u | tr '\n' ' ' > $D/witness_primes.txt
