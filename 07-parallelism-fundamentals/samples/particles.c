/* Moves a set of particles along the x direction, many times over.
 *
 * Each particle is one struct holding six numbers, and the particles are
 * stored as an array of those structs.
 *
 * usage: particles
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define N 1000000
#define STEPS 1000

typedef struct {
    float x, y, z;
    float vx, vy, vz;
} particle_t;

static double now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

int main(void) {
    particle_t *p = malloc(sizeof(particle_t) * N);
    for (int i = 0; i < N; i++) {
        p[i].x = p[i].y = p[i].z = 0.0f;
        p[i].vx = 1.0f;
        p[i].vy = p[i].vz = 0.0f;
    }
    const float dt = 0.01f;

    double t0 = now();
    for (int step = 0; step < STEPS; step++) {
        for (int i = 0; i < N; i++) p[i].x += p[i].vx * dt;
    }
    double t1 = now();

    double sum = 0.0;
    for (int i = 0; i < N; i++) sum += (double)p[i].x;
    printf("seconds=%.2f  sum=%.1f\n", t1 - t0, sum);

    free(p);
    return 0;
}
