/* A program with one part that cannot be split up and one part that can.
 *
 * The serial part always runs on one thread. The parallel part is divided
 * evenly between the threads you ask for.
 *
 * usage: scaling <threads> [size]
 *
 * size is how much parallel work there is, measured in multiples of the
 * serial part. The default is 4.
 */

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define UNIT 150000000ULL

static double busy_work(unsigned long long steps) {
    double acc = 0.0;
    for (unsigned long long i = 0; i < steps; i++)
        acc += 1.0 / (1.0 + (double)(i % 997));
    return acc;
}

typedef struct {
    unsigned long long steps;
    double result;
} thread_arg_t;

static void *worker(void *arg) {
    thread_arg_t *t = (thread_arg_t *)arg;
    t->result = busy_work(t->steps);
    return NULL;
}

static double now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

int main(int argc, char **argv) {
    if (argc != 2 && argc != 3) {
        fprintf(stderr, "usage: %s <threads> [size]\n", argv[0]);
        return 1;
    }
    int num_threads = atoi(argv[1]);
    unsigned long long size = argc == 3 ? strtoull(argv[2], NULL, 10) : 4;
    if (num_threads < 1 || size < 1) {
        fprintf(stderr, "threads and size must both be at least 1\n");
        return 1;
    }

    double t0 = now();
    double total = busy_work(UNIT);
    double t1 = now();

    pthread_t *threads = malloc(sizeof(pthread_t) * (size_t)num_threads);
    thread_arg_t *args = malloc(sizeof(thread_arg_t) * (size_t)num_threads);
    for (int i = 0; i < num_threads; i++) {
        args[i].steps = size * UNIT / (unsigned long long)num_threads;
        pthread_create(&threads[i], NULL, worker, &args[i]);
    }
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
        total += args[i].result;
    }
    double t2 = now();

    printf("threads=%d size=%llu  serial=%.2fs parallel=%.2fs total=%.2fs\n",
           num_threads, size, t1 - t0, t2 - t1, t2 - t0);

    free(threads);
    free(args);
    return total > 0.0 ? 0 : 1;
}
