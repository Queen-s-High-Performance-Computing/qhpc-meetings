/* Three loops over the same array. Each one prints how long it took.
 *
 * As written, the compiler vectorizes none of them, each for a different
 * reason.
 *
 * usage: vectorize
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define N 4096
#define REPEATS 200000

static double now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

/* noinline hides the body of this function from the loop that calls it,
 * the way a function in a separate library would be hidden. */
__attribute__((noinline)) static float brighten(float x) {
    return x * 1.5f + 0.25f;
}

/* Loop 1: change every element. */
static void loop1(float *restrict out, const float *restrict in) {
    for (int i = 0; i < N; i++) out[i] = brighten(in[i]);
}

/* Loop 2: add up every element. */
static float loop2(const float *in) {
    float sum = 0.0f;
    for (int i = 0; i < N; i++) sum += in[i];
    return sum;
}

/* Loop 3: running total, where each element includes all the ones before. */
static void loop3(float *restrict out, const float *restrict in) {
    out[0] = in[0];
    for (int i = 1; i < N; i++) out[i] = out[i - 1] + in[i];
}

int main(void) {
    float *in = malloc(sizeof(float) * N);
    float *out = malloc(sizeof(float) * N);
    for (int i = 0; i < N; i++) in[i] = 0.001f * (float)(i % 97);

    /* volatile keeps the compiler from skipping the repeats. */
    volatile float keep = 0.0f;

    double t0 = now();
    for (int r = 0; r < REPEATS; r++) {
        loop1(out, in);
        keep = out[r % N];
    }
    double t1 = now();
    printf("loop 1 (change each)    seconds=%.2f  check=%.4f\n", t1 - t0,
           (double)out[N - 1]);

    float sum = 0.0f;
    t0 = now();
    for (int r = 0; r < REPEATS; r++) {
        sum = loop2(in);
        keep = sum;
    }
    t1 = now();
    printf("loop 2 (add up)         seconds=%.2f  check=%.4f\n", t1 - t0,
           (double)sum);

    t0 = now();
    for (int r = 0; r < REPEATS; r++) {
        loop3(out, in);
        keep = out[r % N];
    }
    t1 = now();
    printf("loop 3 (running total)  seconds=%.2f  check=%.4f\n", t1 - t0,
           (double)out[N - 1]);

    (void)keep;
    free(in);
    free(out);
    return 0;
}
