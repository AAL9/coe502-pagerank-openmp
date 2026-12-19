# plot_results.py - reads results/results.csv, writes results/summary.csv
# and the plots (needs matplotlib).
#
# For every setting the median of the runs is used.
# Speedup          S = T1 / Tp    (T1 = time of the serial program)
# Efficiency       E = S / P
# Serial fraction  e = (1/S - 1/P) / (1 - 1/P)    (only for P > 1, in summary.csv)
import csv
import os
from statistics import median
import matplotlib.pyplot as plt

SIZES = ["10k_100k", "100k_1m", "500k_5m"]
THREADS = [1, 2, 4, 8, 16]
MAIN_CHUNK = {"static": 0, "dynamic": 64}     # same as CHUNK in run_experiments.sh

# collect the times of all runs of each setting
times = {}
for row in csv.DictReader(open("results/results.csv")):
    graph = os.path.basename(row["graph"])
    key = (graph, row["program"], int(row["threads"]), row["schedule"], int(row["chunk"]))
    if key not in times:
        times[key] = []
    times[key].append(float(row["seconds"]))

med = {}
for key in times:
    med[key] = median(times[key])


def serial_time(graph):
    return med[(graph, "serial", 1, "serial", 0)]


def serial_fraction(s, p):
    return (1 / s - 1 / p) / (1 - 1 / p)


# summary table
out = open("results/summary.csv", "w", newline="")
w = csv.writer(out)
w.writerow(["graph", "program", "threads", "schedule", "chunk", "runs",
            "median_seconds", "speedup", "efficiency", "serial_fraction"])
for key in sorted(med):
    graph, program, p, sched, chunk = key
    t = med[key]
    s = serial_time(graph) / t
    e = s / p
    f = ""
    if p > 1:
        f = round(serial_fraction(s, p), 4)
    w.writerow([graph, program, p, sched, chunk, len(times[key]),
                round(t, 6), round(s, 3), round(e, 3), f])
out.close()

# one figure per graph size: time, speedup and efficiency (the fourth box is the legend)
for size in SIZES:
    fig, grid = plt.subplots(2, 2, figsize=(11, 8))
    axes = [grid[0][0], grid[0][1], grid[1][0]]
    for kind, kind_name, color in [("u", "uniform", "tab:blue"), ("s", "skewed", "tab:red")]:
        graph = "pr_" + kind + size + ".txt"
        t1 = serial_time(graph)
        for sched, marker, line in [("static", "o", "-"), ("dynamic", "s", "--")]:
            t_list, s_list, e_list = [], [], []
            for p in THREADS:
                t = med[(graph, "omp", p, sched, MAIN_CHUNK[sched])]
                t_list.append(t)
                s_list.append(t1 / t)
                e_list.append(t1 / t / p)
            label = kind_name + ", " + sched
            axes[0].plot(THREADS, t_list, color=color, marker=marker, linestyle=line, label=label)
            axes[1].plot(THREADS, s_list, color=color, marker=marker, linestyle=line, label=label)
            axes[2].plot(THREADS, e_list, color=color, marker=marker, linestyle=line, label=label)
        axes[0].axhline(t1, color=color, linestyle=":", linewidth=1, label=kind_name + ", serial")
    axes[1].plot(THREADS, THREADS, color="gray", linestyle=":", label="ideal speedup")
    axes[2].axhline(1.0, color="gray", linestyle=":")

    titles = ["Execution time", "Speedup", "Efficiency"]
    ylabels = ["seconds", "T1 / Tp", "speedup / threads"]
    for i in range(3):
        axes[i].set_title(titles[i])
        axes[i].set_ylabel(ylabels[i])
        axes[i].set_xlabel("Threads")
        axes[i].set_xscale("log", base=2)
        axes[i].set_xticks(THREADS)
        axes[i].set_xticklabels(THREADS)
        axes[i].grid(True, alpha=0.3)

    # one legend for the three plots, in the fourth box
    handles, labels = axes[0].get_legend_handles_labels()
    h, l = axes[1].get_legend_handles_labels()
    handles.append(h[-1])
    labels.append(l[-1])
    grid[1][1].axis("off")
    grid[1][1].legend(handles, labels, loc="center", fontsize=12)

    fig.suptitle("Graph size: " + size)
    fig.tight_layout()
    fig.savefig("results/plot_" + size + ".png", dpi=150)
    plt.close(fig)

print("summary.csv and the plots are in the results folder")
