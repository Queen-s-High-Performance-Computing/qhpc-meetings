/* Each thread adds to its own counter. No counter is shared.
 *
 * usage: sharing <threads> <spacing>
 *
 * spacing is the distance in bytes between one thread's counter and the
 * next thread's counter in memory. It must be a multiple of 8, and 8 means
 * the counters sit side by side.
 */

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX_THREADS 64
#define MAX_SPACING 1024
#define ADDS 200000000LL

/* One block of memory that holds every thread's counter. */
static _Alignas(MAX_SPACING) char memory[MAX_THREADS * MAX_SPACING];

static void *worker(void *arg) {
    /* volatile makes every add a real write to memory. */
    volatile long long *counter = (volatile long long *)arg;
    for (long long i = 0; i < ADDS; i++) (*counter)++;
    return NULL;
}

static double now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: %s <threads> <spacing>\n", argv[0]);
        return 1;
    }
    int num_threads = atoi(argv[1]);
    int spacing = atoi(argv[2]);
    if (num_threads < 1 || num_threads > MAX_THREADS) {
        fprintf(stderr, "threads must be between 1 and %d\n", MAX_THREADS);
        return 1;
    }
    if (spacing < 8 || spacing > MAX_SPACING || spacing % 8 != 0) {
        fprintf(stderr, "spacing must be a multiple of 8 between 8 and %d\n",
                MAX_SPACING);
        return 1;
    }

    pthread_t threads[MAX_THREADS];
    double t0 = now();
    for (int i = 0; i < num_threads; i++)
        pthread_create(&threads[i], NULL, worker, &memory[i * spacing]);
    for (int i = 0; i < num_threads; i++) pthread_join(threads[i], NULL);
    double t1 = now();

    long long total = 0;
    for (int i = 0; i < num_threads; i++)
        total += *(long long *)&memory[i * spacing];

    printf("threads=%d spacing=%d  %s  seconds=%.2f\n", num_threads, spacing,
           total == (long long)num_threads * ADDS ? "CORRECT" : "WRONG", t1 - t0);
    return 0;
}
