/* Several threads add 1 to a shared counter, three different ways.
 *
 * Pick the way at compile time with -DMODE=0, -DMODE=1, or -DMODE=2.
 *   0 = no protection (wrong on purpose)
 *   1 = mutex
 *   2 = atomic (one line for you to write)
 *
 * usage: counter <adds_per_thread> <threads>
 */

#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifndef MODE
#define MODE 0
#endif

/* volatile stops the compiler from replacing the whole loop with one
 * big addition, which would hide the race. */
static volatile long plain_counter = 0;
static long mutex_counter = 0;
static atomic_long atomic_counter = 0;
static pthread_mutex_t counter_mutex = PTHREAD_MUTEX_INITIALIZER;

static void *worker(void *arg) {
    long adds = *(long *)arg;
    for (long i = 0; i < adds; i++) {
#if MODE == 0
        plain_counter++;
#elif MODE == 1
        pthread_mutex_lock(&counter_mutex);
        mutex_counter++;
        pthread_mutex_unlock(&counter_mutex);
#elif MODE == 2
        /* Your line: add 1 to atomic_counter. */
#else
#error "MODE must be 0, 1, or 2"
#endif
    }
    return NULL;
}

static double now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: %s <adds_per_thread> <threads>\n", argv[0]);
        return 1;
    }
    long adds = atol(argv[1]);
    int num_threads = atoi(argv[2]);

    pthread_t *threads = malloc(sizeof(pthread_t) * (size_t)num_threads);

    double t0 = now();
    for (int i = 0; i < num_threads; i++)
        pthread_create(&threads[i], NULL, worker, &adds);
    for (int i = 0; i < num_threads; i++) pthread_join(threads[i], NULL);
    double t1 = now();

    long expected = (long)num_threads * adds;
#if MODE == 0
    long actual = plain_counter;
#elif MODE == 1
    long actual = mutex_counter;
#else
    long actual = (long)atomic_counter;
#endif

    printf("mode=%d expected=%ld actual=%ld %s seconds=%.4f\n", MODE, expected,
           actual, expected == actual ? "CORRECT" : "WRONG", t1 - t0);

    free(threads);
    return 0;
}
