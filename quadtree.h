#pragma once
#include "sim.h"

#define THETA        0.5
#define QT_MAX_NODES (8 * N_BODIES)

typedef struct {
    double cx, cy;       /* bounding box centre */
    double half;         /* half-width of cell */
    double total_mass;
    double cm_x, cm_y;  /* centre of mass */
    int children[4];     /* -1 = no child; quadrant: (x>=cx)|(y>=cy)<<1 */
    int body_idx;        /* >= 0 for leaf representative, -1 for internal/empty */
} QTNode;

/* Build tree from bodies; returns root index into the pool. */
int  qt_build(const Body *bodies, int n);

/* Non-zero if the most recent build ran out of node capacity. */
int  qt_overflowed(void);

/* Compute accelerations for all n bodies via Barnes-Hut traversal. */
void qt_accel(int root, const Body *bodies, int n, double *ax, double *ay);

/* Estimate local density: count neighbours within radius for each body,
   normalise against max_neighbours, store in body->density. */
void qt_density(int root, Body *bodies, int n, double radius);
