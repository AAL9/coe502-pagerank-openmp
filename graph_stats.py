# graph_stats.py - prints some numbers about each graph file:
# nodes, edges, dangling nodes and the largest in-degree.
# Output is saved in results/graph_stats.txt
DATA = "../data/"
FILES = ["pr_u10k_100k.txt", "pr_s10k_100k.txt", "pr_u100k_1m.txt",
         "pr_s100k_1m.txt", "pr_u500k_5m.txt", "pr_s500k_5m.txt"]

out = open("results/graph_stats.txt", "w")
for name in FILES:
    indeg = []
    outdeg = []
    n = 0
    m = 0
    for line in open(DATA + name):
        if line.startswith("#"):
            continue
        parts = line.split()
        if len(parts) != 2:
            continue
        if n == 0:                      # first line: N and M
            n = int(parts[0])
            m = int(parts[1])
            indeg = [0] * n
            outdeg = [0] * n
        else:
            outdeg[int(parts[0])] += 1
            indeg[int(parts[1])] += 1

    dangling = outdeg.count(0)
    # with schedule(static) and 4 threads, thread 0 gets the first quarter of the nodes
    first_quarter = 100.0 * sum(indeg[:n // 4]) / m
    text = name + "\n"
    text += "  nodes %d, edges %d, dangling nodes %d\n" % (n, m, dangling)
    text += "  largest in-degree: %d (node %d)\n" % (max(indeg), indeg.index(max(indeg)))
    text += "  incoming edges of the first quarter of the nodes: %.1f %%\n" % first_quarter
    print(text)
    out.write(text + "\n")
out.close()
