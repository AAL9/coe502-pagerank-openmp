/* pagerank_omp.c - PageRank with OpenMP
 *
 * build: gcc -O2 -fopenmp -o pagerank_omp pagerank_omp.c -lm
 * run:   ./pagerank_omp <graph file> <max iterations> <tolerance>
 *                       <threads> <static|dynamic> <chunk> [ranks file]
 *
 * chunk 0 with static = default static (one block of nodes per thread).
 * Same as pagerank_serial.c, plus the two omp pragmas.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <omp.h>

#define DAMPING 0.85

/* the graph */
int N, M;          /* number of nodes and edges */
int *outdeg;       /* outdeg[u] = number of edges going out of u */
int *in_start;     /* in_start[v] = where the list of v starts in in_src */
int *in_src;       /* nodes that link to v: in_src[in_start[v]] ... in_src[in_start[v+1]-1] */

/* reads the edge list file and fills the arrays above */
void read_graph(char *filename)
{
    FILE *f = fopen(filename, "r");
    if (f == NULL) {
        printf("Error: cannot open %s\n", filename);
        exit(1);
    }

    char line[1024];
    N = 0;
    M = 0;

    /* the first line that is not a comment has N and M */
    while (fgets(line, sizeof(line), f) != NULL) {
        if (line[0] == '#') continue;
        if (sscanf(line, "%d %d", &N, &M) == 2) break;
    }
    if (N <= 0 || M <= 0) {
        printf("Error: could not read N and M\n");
        exit(1);
    }

    int *src = malloc(M * sizeof(int));      /* the edges as they are in the file */
    int *dst = malloc(M * sizeof(int));
    int *indeg = calloc(N, sizeof(int));     /* number of edges coming into v */
    int *filled = calloc(N, sizeof(int));    /* how many we already stored for v */
    outdeg = calloc(N, sizeof(int));
    in_start = malloc((N + 1) * sizeof(int));
    in_src = malloc(M * sizeof(int));
    if (!src || !dst || !indeg || !filled || !outdeg || !in_start || !in_src) {
        printf("Error: not enough memory\n");
        exit(1);
    }

    /* read the edges and count the degrees */
    int count = 0;
    while (fgets(line, sizeof(line), f) != NULL) {
        int u, v;
        if (line[0] == '#') continue;
        if (sscanf(line, "%d %d", &u, &v) != 2) continue;     /* empty line */
        if (u < 0 || u >= N || v < 0 || v >= N || count == M) {
            printf("Error: bad edge or too many edges in the file\n");
            exit(1);
        }
        src[count] = u;
        dst[count] = v;
        count++;
        outdeg[u]++;
        indeg[v]++;
    }
    fclose(f);
    if (count != M) {
        printf("Error: expected %d edges but found %d\n", M, count);
        exit(1);
    }

    /* the list of v starts where the list of v-1 ends */
    in_start[0] = 0;
    for (int v = 0; v < N; v++)
        in_start[v + 1] = in_start[v] + indeg[v];

    /* put every edge u->v into the list of v */
    for (int e = 0; e < M; e++) {
        int u = src[e];
        int v = dst[e];
        in_src[in_start[v] + filled[v]] = u;
        filled[v]++;
    }

    free(src);
    free(dst);
    free(indeg);
    free(filled);
}

int main(int argc, char *argv[])
{
    if (argc < 7) {
        printf("Usage: %s <graph file> <max iterations> <tolerance> "
               "<threads> <static|dynamic> <chunk> [ranks file]\n", argv[0]);
        return 1;
    }
    int max_iter = atoi(argv[2]);
    double tol = atof(argv[3]);
    int threads = atoi(argv[4]);
    char *sched = argv[5];
    int chunk = atoi(argv[6]);

    omp_set_num_threads(threads);

    /* the main loop has schedule(runtime), so the schedule is chosen here */
    if (strcmp(sched, "static") == 0) {
        omp_set_schedule(omp_sched_static, chunk);
    } else if (strcmp(sched, "dynamic") == 0) {
        omp_set_schedule(omp_sched_dynamic, chunk);
    } else {
        printf("Error: schedule must be static or dynamic\n");
        return 1;
    }

    read_graph(argv[1]);                 /* not timed, not parallel */

    double *pr_old = malloc(N * sizeof(double));
    double *pr_new = malloc(N * sizeof(double));
    for (int v = 0; v < N; v++)
        pr_old[v] = 1.0 / N;

    int iterations = 0;
    double max_change = 0.0;

    double t_start = omp_get_wtime();

    for (int iter = 0; iter < max_iter; iter++) {

        /* rank of the dangling nodes (no outgoing edges) */
        double dangling = 0.0;
        #pragma omp parallel for schedule(static) reduction(+:dangling)
        for (int u = 0; u < N; u++)
            if (outdeg[u] == 0)
                dangling += pr_old[u];

        double base = (1.0 - DAMPING) / N + DAMPING * dangling / N;

        /* rank update: pr_old is only read, each thread writes its own
         * pr_new[v]. max_change is a reduction. */
        max_change = 0.0;
        #pragma omp parallel for schedule(runtime) reduction(max:max_change)
        for (int v = 0; v < N; v++) {
            double sum = 0.0;
            for (int k = in_start[v]; k < in_start[v + 1]; k++) {
                int u = in_src[k];                    /* u links to v */
                sum += pr_old[u] / outdeg[u];
            }
            pr_new[v] = base + DAMPING * sum;

            double change = fabs(pr_new[v] - pr_old[v]);
            if (change > max_change) max_change = change;
        }

        /* swap (done by one thread) */
        double *tmp = pr_old;
        pr_old = pr_new;
        pr_new = tmp;

        iterations++;
        if (max_change < tol) break;
    }

    double seconds = omp_get_wtime() - t_start;

    /* after the swap the final ranks are in pr_old */
    double rank_sum = 0.0;
    for (int v = 0; v < N; v++)
        rank_sum += pr_old[v];

    printf("Graph            : %s\n", argv[1]);
    printf("Nodes, edges     : %d, %d\n", N, M);
    printf("Threads          : %d\n", threads);
    printf("Schedule         : %s, chunk %d\n", sched, chunk);
    printf("Iterations       : %d\n", iterations);
    printf("Final max change : %e\n", max_change);
    printf("Sum of ranks     : %.12f\n", rank_sum);
    printf("Time (seconds)   : %f\n", seconds);
    /* same numbers in one line, to collect them in results.csv */
    printf("CSV,%s,%d,%d,omp,%d,%s,%d,%d,%e,%.12f,%f\n",
           argv[1], N, M, threads, sched, chunk, iterations, max_change, rank_sum, seconds);

    /* save the ranks if a file name was given (used for the correctness check) */
    if (argc >= 8) {
        FILE *out = fopen(argv[7], "w");
        for (int v = 0; v < N; v++)
            fprintf(out, "%.15e\n", pr_old[v]);
        fclose(out);
    }
    return 0;
}
