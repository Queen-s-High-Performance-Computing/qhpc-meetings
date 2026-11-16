/* Computes y = a * x + y two ways: a plain loop, and one written with
 * vector types by hand (for you to finish).
 *
 * usage: axpy
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define N 4096
#define REPEATS 200000

/* Four floats that the CPU treats as one value. Works with GCC and Clang
 * on both Intel/AMD and ARM processors. */
typedef float v4f __attribute__((vector_size(16)));

static double now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

__attribute__((noinline)) static void axpy_plain(float *restrict y,
                                                 const float *restrict x,
                                                 float a) {
    for (int i = 0; i < N; i++) y[i] = a * x[i] + y[i];
}

__attribute__((noinline)) static void axpy_by_hand(float *restrict y,
                                                   const float *restrict x,
                                                   float a) {
    v4f va = {a, a, a, a};
    for (int i = 0; i < N; i += 4) {
        v4f vx = {x[i], x[i + 1], x[i + 2], x[i + 3]};
        v4f vy = {y[i], y[i + 1], y[i + 2], y[i + 3]};

        /* Your line: compute a * x + y for all four elements at once,
         * and store the result in vy. Vector types accept the ordinary
         * * and + operators. */
        (void)va;
        (void)vx;

        y[i] = vy[0];
        y[i + 1] = vy[1];
        y[i + 2] = vy[2];
        y[i + 3] = vy[3];
    }
}

int main(void) {
    float *x = malloc(sizeof(float) * N);
    float *y1 = malloc(sizeof(float) * N);
    float *y2 = malloc(sizeof(float) * N);
    for (int i = 0; i < N; i++) {
        x[i] = 0.001f * (float)(i % 97);
        y1[i] = y2[i] = 0.0f;
    }

    double t0 = now();
    for (int r = 0; r < REPEATS; r++) axpy_plain(y1, x, 0.0001f);
    double t1 = now();
    for (int r = 0; r < REPEATS; r++) axpy_by_hand(y2, x, 0.0001f);
    double t2 = now();

    double s1 = 0.0, s2 = 0.0;
    for (int i = 0; i < N; i++) {
        s1 += (double)y1[i];
        s2 += (double)y2[i];
    }
    printf("plain    seconds=%.2f  sum=%.3f\n", t1 - t0, s1);
    printf("by hand  seconds=%.2f  sum=%.3f  %s\n", t2 - t1, s2,
           s1 == s2 ? "MATCH" : "DIFFERENT");

    free(x);
    free(y1);
    free(y2);
    return 0;
}
