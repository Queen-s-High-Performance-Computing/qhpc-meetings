/* Bank transfers between accounts, done by several threads at once.
 *
 * No money enters or leaves the bank, so the total across all accounts
 * must be the same at the end as at the start. The program checks that.
 *
 * usage: race <accounts> <threads> <transfers_per_thread> <spin>
 *
 * spin makes each thread pause for a moment between reading a balance
 * and writing it back. 0 means no pause.
 */

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

static long *balances;
static int num_accounts;

static void spin(unsigned long units) {
    volatile unsigned long x = 0;
    for (unsigned long i = 0; i < units; i++) x += i;
}

/* A small random-number generator that each thread runs on its own state. */
static unsigned int next_random(unsigned int *state) {
    *state = *state * 1103515245u + 12345u;
    return (*state >> 16) & 0x7fffu;
}

typedef struct {
    long transfers;
    unsigned long spin_units;
    unsigned int seed;
} thread_arg_t;

static void *worker(void *arg) {
    thread_arg_t *t = (thread_arg_t *)arg;
    for (long i = 0; i < t->transfers; i++) {
        int src = (int)(next_random(&t->seed) % (unsigned int)num_accounts);
        int dst = (int)(next_random(&t->seed) % (unsigned int)num_accounts);
        if (src == dst) continue;
        long amount = 1 + (long)(next_random(&t->seed) % 10);

        long src_bal = balances[src];
        spin(t->spin_units);
        balances[src] = src_bal - amount;

        long dst_bal = balances[dst];
        spin(t->spin_units);
        balances[dst] = dst_bal + amount;
    }
    return NULL;
}

int main(int argc, char **argv) {
    if (argc != 5) {
        fprintf(stderr,
                "usage: %s <accounts> <threads> <transfers_per_thread> <spin>\n",
                argv[0]);
        return 1;
    }
    num_accounts = atoi(argv[1]);
    int num_threads = atoi(argv[2]);
    long transfers = atol(argv[3]);
    unsigned long spin_units = strtoul(argv[4], NULL, 10);
    if (num_accounts < 2 || num_threads < 1) {
        fprintf(stderr, "need at least 2 accounts and 1 thread\n");
        return 1;
    }

    balances = malloc(sizeof(long) * (size_t)num_accounts);
    for (int i = 0; i < num_accounts; i++) balances[i] = 1000;
    long initial_total = 1000L * num_accounts;

    pthread_t *threads = malloc(sizeof(pthread_t) * (size_t)num_threads);
    thread_arg_t *args = malloc(sizeof(thread_arg_t) * (size_t)num_threads);
    for (int i = 0; i < num_threads; i++) {
        args[i].transfers = transfers;
        args[i].spin_units = spin_units;
        args[i].seed = (unsigned int)(i + 1) * 2654435761u;
        pthread_create(&threads[i], NULL, worker, &args[i]);
    }
    for (int i = 0; i < num_threads; i++) pthread_join(threads[i], NULL);

    long final_total = 0;
    for (int i = 0; i < num_accounts; i++) final_total += balances[i];

    printf("start=%ld end=%ld drift=%ld  %s\n", initial_total, final_total,
           final_total - initial_total,
           final_total == initial_total ? "TOTAL HELD" : "TOTAL BROKEN");

    free(balances);
    free(threads);
    free(args);
    return 0;
}
