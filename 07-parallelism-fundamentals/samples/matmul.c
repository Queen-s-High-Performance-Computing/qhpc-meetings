/* Multiplies two n x n matrices, working through them in square blocks.
 *
 * usage: matmul <n> <block>
 *
 * block is the side length of each block, in elements. Setting block equal
 * to n means one block covering everything, which is the plain textbook
 * loop. The checksum must not change when block changes.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static int smaller(int a, int b) { return a < b ? a : b; }

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: %s <n> <block>\n", argv[0]);
        return 1;
    }
    int n = atoi(argv[1]);
    int block = atoi(argv[2]);
    if (n < 1 || block < 1) {
        fprintf(stderr, "n and block must both be at least 1\n");
        return 1;
    }

    double *a = malloc(sizeof(double) * (size_t)n * (size_t)n);
    double *b = malloc(sizeof(double) * (size_t)n * (size_t)n);
    double *c = calloc((size_t)n * (size_t)n, sizeof(double));
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            a[i * n + j] = (double)((i + j) % 13);
            b[i * n + j] = (double)((i - j + n) % 7);
        }
    }

    double t0 = now();
    for (int jj = 0; jj < n; jj += block) {
        for (int kk = 0; kk < n; kk += block) {
            for (int i = 0; i < n; i++) {
                for (int j = jj; j < smaller(jj + block, n); j++) {
                    double sum = c[i * n + j];
                    for (int k = kk; k < smaller(kk + block, n); k++)
                        sum += a[i * n + k] * b[k * n + j];
                    c[i * n + j] = sum;
                }
            }
        }
    }
    double t1 = now();

    double checksum = 0.0;
    for (int i = 0; i < n * n; i++) checksum += c[i];

    printf("n=%d block=%d  seconds=%.2f  checksum=%.0f\n", n, block, t1 - t0,
           checksum);

    free(a);
    free(b);
    free(c);
    return 0;
}
