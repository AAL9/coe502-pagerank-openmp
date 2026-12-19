/* compare_ranks.c - compares two rank files (one rank per line).
 * Usage: compare_ranks <file1> <file2> <tolerance>
 * Prints the biggest difference and PASS or FAIL. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

int main(int argc, char *argv[])
{
    if (argc < 4) {
        printf("Usage: %s <file1> <file2> <tolerance>\n", argv[0]);
        return 1;
    }
    FILE *f1 = fopen(argv[1], "r");
    FILE *f2 = fopen(argv[2], "r");
    double tol = atof(argv[3]);
    if (f1 == NULL || f2 == NULL) {
        printf("FAIL: cannot open the rank files\n");
        return 1;
    }

    double a, b, max_diff = 0.0;
    int count = 0;
    while (fscanf(f1, "%lf", &a) == 1) {
        if (fscanf(f2, "%lf", &b) != 1) {
            printf("FAIL: the files have different lengths\n");
            return 1;
        }
        double diff = fabs(a - b);
        if (diff > max_diff) max_diff = diff;
        count++;
    }
    if (fscanf(f2, "%lf", &b) == 1) {
        printf("FAIL: the files have different lengths\n");
        return 1;
    }
    fclose(f1);
    fclose(f2);

    if (count > 0 && max_diff < tol)
        printf("%d ranks compared, max difference %.3e -> PASS\n", count, max_diff);
    else
        printf("%d ranks compared, max difference %.3e -> FAIL\n", count, max_diff);
    return 0;
}
