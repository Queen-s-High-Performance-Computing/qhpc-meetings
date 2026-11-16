/* Measures how long one memory access takes, on average.
 *
 * The program allocates a large block of memory and hops through it in a
 * random order, so the CPU cannot guess the next address in advance.
 *
 * Where the program runs and where its memory lives are decided by how you
 * start it, not by anything in this file.
 *
 * usage: latency <megabytes>
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define HOPS 20000000L

static double now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s <megabytes>\n", argv[0]);
        return 1;
    }
    size_t n = (size_t)atol(argv[1]) * 1024 * 1024 / sizeof(long long);
    long long *next = malloc(n * sizeof(long long));
    if (n < 2 || !next) {
        fprintf(stderr, "could not allocate that much memory\n");
        return 1;
    }

    /* Build one big loop through every slot, in a shuffled order. */
    for (size_t i = 0; i < n; i++) next[i] = (long long)i;
    unsigned long long state = 12345;
    for (size_t i = n - 1; i > 0; i--) {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        size_t j = (size_t)(state >> 33) % i;
        long long tmp = next[i];
        next[i] = next[j];
        next[j] = tmp;
    }

    long long at = 0;
    double t0 = now();
    for (long i = 0; i < HOPS; i++) at = next[at];
    double t1 = now();

    printf("megabytes=%s  nanoseconds_per_access=%.1f  (ended at %lld)\n",
           argv[1], (t1 - t0) / (double)HOPS * 1e9, at);

    free(next);
    return 0;
}
