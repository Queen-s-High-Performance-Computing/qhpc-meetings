/* Two threads, two locks, taken in opposite orders.
 *
 * This program hangs. Press Ctrl+C to get your terminal back.
 *
 * usage: deadlock
 */

#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

static pthread_mutex_t lock_a = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t lock_b = PTHREAD_MUTEX_INITIALIZER;

static void *first(void *arg) {
    (void)arg;
    pthread_mutex_lock(&lock_a);
    printf("first:  holding A, waiting for B\n");
    usleep(100000);
    pthread_mutex_lock(&lock_b);
    printf("first:  got both\n");
    pthread_mutex_unlock(&lock_b);
    pthread_mutex_unlock(&lock_a);
    return NULL;
}

static void *second(void *arg) {
    (void)arg;
    pthread_mutex_lock(&lock_b);
    printf("second: holding B, waiting for A\n");
    usleep(100000);
    pthread_mutex_lock(&lock_a);
    printf("second: got both\n");
    pthread_mutex_unlock(&lock_a);
    pthread_mutex_unlock(&lock_b);
    return NULL;
}

int main(void) {
    pthread_t t1, t2;
    pthread_create(&t1, NULL, first, NULL);
    pthread_create(&t2, NULL, second, NULL);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    printf("both threads finished\n");
    return 0;
}
