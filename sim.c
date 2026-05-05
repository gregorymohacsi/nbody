#define _USE_MATH_DEFINES
#include "sim.h"
#include "quadtree.h"
#include "vec2.h"
#include <math.h>
#include <stdlib.h>
#include <time.h>

#define DISK_RADIUS  300.0
#define BODY_MASS    1.0

static double rand_double(void) {
    return (double)rand() / RAND_MAX;
}

void sim_init(Body *bodies, int n) {
    srand((unsigned)time(NULL));

    bodies[0].x = 0; bodies[0].y = 0;
    bodies[0].vx = 0; bodies[0].vy = 0;
    bodies[0].mass = CENTRAL_MASS;
    bodies[0].density = 0.0;

    double total_mass = CENTRAL_MASS + BODY_MASS * (n - 1);

    for (int i = 1; i < n; i++) {
        double angle  = rand_double() * 2.0 * M_PI;
        double radius = DISK_RADIUS * sqrt(rand_double());

        bodies[i].x    = radius * cos(angle);
        bodies[i].y    = radius * sin(angle);
        bodies[i].mass = BODY_MASS;
        bodies[i].density = 0.0;

        double v = sqrt(G * total_mass / (radius + EPSILON));
        bodies[i].vx = -v * sin(angle);
        bodies[i].vy =  v * cos(angle);
    }
}

void sim_init_collision(Body *bodies, int n) {
    srand((unsigned)time(NULL));

    int half = n / 2;
    double disk_mass = CENTRAL_MASS + BODY_MASS * (half - 1);
    const double drift = 9.0;

    /* Disk A: centred at (-400, 0), counter-clockwise, drifting right */
    bodies[0].x = -400.0; bodies[0].y = 0.0;
    bodies[0].vx = drift;  bodies[0].vy = 0.0;
    bodies[0].mass = CENTRAL_MASS;
    bodies[0].density = 0.0;

    for (int i = 1; i < half; i++) {
        double angle  = rand_double() * 2.0 * M_PI;
        double radius = DISK_RADIUS * sqrt(rand_double());

        bodies[i].x    = -400.0 + radius * cos(angle);
        bodies[i].y    =          radius * sin(angle);
        bodies[i].mass = BODY_MASS;
        bodies[i].density = 0.0;

        double v = sqrt(G * disk_mass / (radius + EPSILON));
        bodies[i].vx = drift - v * sin(angle);
        bodies[i].vy =         v * cos(angle);
    }

    /* Disk B: centred at (+400, 0), clockwise, drifting left */
    bodies[half].x = 400.0;  bodies[half].y = 0.0;
    bodies[half].vx = -drift; bodies[half].vy = 0.0;
    bodies[half].mass = CENTRAL_MASS;
    bodies[half].density = 0.0;

    for (int i = half + 1; i < n; i++) {
        double angle  = rand_double() * 2.0 * M_PI;
        double radius = DISK_RADIUS * sqrt(rand_double());

        bodies[i].x    = 400.0 + radius * cos(angle);
        bodies[i].y    =         radius * sin(angle);
        bodies[i].mass = BODY_MASS;
        bodies[i].density = 0.0;

        double v = sqrt(G * disk_mass / (radius + EPSILON));
        bodies[i].vx = -drift + v * sin(angle);
        bodies[i].vy =         -v * cos(angle);
    }
}

void sim_step(Body *bodies, int n, double dt) {
    /* Leapfrog (kick-drift-kick) integration */
    static double ax[N_BODIES], ay[N_BODIES];

    int root = qt_build(bodies, n);
    qt_accel(root, bodies, n, ax, ay);

    /* Half kick */
    for (int i = 0; i < n; i++) {
        bodies[i].vx += ax[i] * dt * 0.5;
        bodies[i].vy += ay[i] * dt * 0.5;
    }

    /* Drift */
    for (int i = 0; i < n; i++) {
        bodies[i].x += bodies[i].vx * dt;
        bodies[i].y += bodies[i].vy * dt;
    }

    root = qt_build(bodies, n);
    qt_accel(root, bodies, n, ax, ay);
    qt_density(root, bodies, n, 50.0);

    /* Half kick */
    for (int i = 0; i < n; i++) {
        bodies[i].vx += ax[i] * dt * 0.5;
        bodies[i].vy += ay[i] * dt * 0.5;
    }
}
