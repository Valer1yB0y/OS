#!/bin/bash
# bench.sh: замеры времени (медиана из 5 запусков)
K=10
for N in 100000 1000000 10000000 100000000; do
  for T in 1 2 4 8 16; do
    ts=()
    for r in 1 2 3 4 5; do
      t=$(./main $T $K 1 0 0 $N 12345 | awk '/Время/{print $2}')
      ts+=($t)
    done
    med=$(printf "%s\n" "${ts[@]}" | sort -n | sed -n 3p)
    echo "$N $T $med"
  done
done
