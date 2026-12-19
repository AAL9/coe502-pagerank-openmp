COE 502 Project - OpenMP Parallel PageRank
==========================================

Files
-----
pagerank_serial.c    serial PageRank (baseline)
pagerank_omp.c       OpenMP PageRank
compare_ranks.c      compares two rank files (for the correctness check)
run_correctness.sh   runs serial vs OpenMP and compares the ranks
run_experiments.sh   runs all the timing experiments
plot_results.py      makes the summary table and the plots
graph_stats.py       prints in-degree numbers of the graphs (to explain the results)
test_tiny.txt        4 node test graph
test_dangling.txt    4 node test graph with a dangling node
results/             output of the scripts (raw timings, summary, plots)

Build
-----
gcc with OpenMP is needed. We used MSYS2 (UCRT64) on Windows 11.

gcc -O2 -fopenmp -o pagerank_serial pagerank_serial.c -lm
gcc -O2 -fopenmp -o pagerank_omp pagerank_omp.c -lm
gcc -O2 -o compare_ranks compare_ranks.c -lm

Run
---
./pagerank_serial <graph file> <max iterations> <tolerance> [ranks file]
./pagerank_omp <graph file> <max iterations> <tolerance> <threads> <static|dynamic> <chunk> [ranks file]

Examples:
./pagerank_serial ../data/pr_s10k_100k.txt 200 1e-10
./pagerank_omp ../data/pr_s10k_100k.txt 200 1e-10 8 dynamic 64
./pagerank_omp ../data/pr_u500k_5m.txt 500 0 16 static 0

The program stops when max_change < tolerance or after max iterations.
Tolerance 0 means it runs all the iterations (used for the timing runs).
With static, chunk 0 means the default static schedule.
The time printed is only the PageRank loop. Reading the file and
building the graph are not timed.

Experiments
-----------
The dataset files are not included here (they were provided by the
instructor). The scripts expect them in ../data (change DATA at the top
of the scripts if they are somewhere else).

./run_correctness.sh      -> results/correctness.txt
./run_experiments.sh      -> results/results.csv   (every single run)
python plot_results.py    -> results/summary.csv and the plots (needs matplotlib)
python graph_stats.py     -> results/graph_stats.txt

Each setting is run 5 times and the median is used. The runs are done in
rounds: one round runs every setting of a graph once.

Notes
-----
- Dangling nodes (no outgoing edges): their rank is shared equally
  between all nodes, so the ranks still add up to 1.
- Speedup is calculated against the serial program.
