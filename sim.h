#pragma once

#define G             1.0
#define EPSILON       5.0
#define DT            0.1
#define N_BODIES      2000
#define CENTRAL_MASS  10.0

typedef struct {
    double x, y;
    double vx, vy;
    double mass;
    double density;   /* normalised neighbour count in radius 50, [0,1] */
} Body;

void sim_init(Body *bodies, int n);
void sim_init_collision(Body *bodies, int n);
void sim_step(Body *bodies, int n, double dt);
