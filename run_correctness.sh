#!/bin/bash
# Correctness check. The output is saved in results/correctness.txt
#
# 1) one iteration on the tiny graph, to compare with our hand calculation
# 2) serial vs OpenMP ranks on the test graphs and the two small graphs,
#    using the stopping rule
#    (tolerance 1e-10, at most 200 iterations)

DATA=../data
TOL=1e-10
MAXIT=200
OUT=results/correctness.txt

echo "=== test_tiny.txt after 1 iteration (by hand: 0.25 0.14375 0.35625 0.25)" > $OUT
./pagerank_serial test_tiny.txt 1 0 ranks_serial.txt > serial_out.txt
cat ranks_serial.txt >> $OUT

for G in test_tiny.txt test_dangling.txt $DATA/pr_u10k_100k.txt $DATA/pr_s10k_100k.txt
do
    echo "=== $G" >> $OUT
    ./pagerank_serial $G $MAXIT $TOL ranks_serial.txt > serial_out.txt
    grep -E "Iterations|max change|Sum" serial_out.txt >> $OUT
    for T in 1 2 4 8 16
    do
        ./pagerank_omp $G $MAXIT $TOL $T static 0 ranks_omp.txt > omp_out.txt
        echo -n "  $T threads, static : " >> $OUT
        ./compare_ranks ranks_serial.txt ranks_omp.txt $TOL >> $OUT

        ./pagerank_omp $G $MAXIT $TOL $T dynamic 64 ranks_omp.txt > omp_out.txt
        echo -n "  $T threads, dynamic: " >> $OUT
        ./compare_ranks ranks_serial.txt ranks_omp.txt $TOL >> $OUT
    done
done

cat $OUT
rm -f ranks_serial.txt ranks_omp.txt serial_out.txt omp_out.txt
