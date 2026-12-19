#!/bin/bash
# Timing experiments. Every run is saved as one line in results/results.csv
#
# Tolerance 0 is used, so every run does exactly ITERS iterations.
# ITERS = 500 was chosen so that the serial run on the large graph
# takes about 5 seconds on our laptop (the project asks for 5-15 s).
#
# Every setting of a graph is run once per round, and there are RUNS rounds,
# so a slow moment of the laptop does not hit only one setting.

DATA=../data
ITERS=500
RUNS=5
CHUNK=64          # chunk size of the main dynamic runs
OUT=results/results.csv

GRAPHS="pr_u10k_100k.txt pr_s10k_100k.txt pr_u100k_1m.txt pr_s100k_1m.txt pr_u500k_5m.txt pr_s500k_5m.txt"

# The programs print one line that starts with "CSV," - we collect these lines.
# (tr removes the \r that Windows adds at the end of each line)
echo "tag,graph,nodes,edges,program,threads,schedule,chunk,iterations,max_change,rank_sum,seconds" > $OUT

for G in $GRAPHS
do
    echo "Running $G ..."
    for R in $(seq $RUNS)
    do
        # serial baseline
        ./pagerank_serial $DATA/$G $ITERS 0 | tr -d '\r' | grep "^CSV" >> $OUT

        # thread scaling with static and with dynamic scheduling
        for T in 1 2 4 8 16
        do
            ./pagerank_omp $DATA/$G $ITERS 0 $T static 0       | tr -d '\r' | grep "^CSV" >> $OUT
            ./pagerank_omp $DATA/$G $ITERS 0 $T dynamic $CHUNK | tr -d '\r' | grep "^CSV" >> $OUT
        done
    done
done

echo "Done. Results are in $OUT"
