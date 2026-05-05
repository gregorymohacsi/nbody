#include "quadtree.h"
#include <math.h>

static QTNode pool[QT_MAX_NODES];
static int    pool_size;
static int    pool_overflowed;

static int new_node(double cx, double cy, double half) {
    if (pool_size >= QT_MAX_NODES) {
        pool_overflowed = 1;
        return -1;
    }

    int idx = pool_size++;
    QTNode *n = &pool[idx];
    n->cx = cx; n->cy = cy; n->half = half;
    n->total_mass = 0.0;
    n->cm_x = 0.0; n->cm_y = 0.0;
    n->children[0] = n->children[1] = n->children[2] = n->children[3] = -1;
    n->body_idx = -1;
    return idx;
}

static void add_body_mass(QTNode *n, const Body *body) {
    double new_mass = n->total_mass + body->mass;
    n->cm_x = (n->cm_x * n->total_mass + body->x * body->mass) / new_mass;
    n->cm_y = (n->cm_y * n->total_mass + body->y * body->mass) / new_mass;
    n->total_mass = new_mass;
}

/* Quadrant index: bit0 = (x >= cx), bit1 = (y >= cy) */
static int quadrant(double cx, double cy, double bx, double by) {
    return (bx >= cx) | ((by >= cy) << 1);
}

static void child_center(double cx, double cy, double half, int q,
                          double *ccx, double *ccy) {
    double h = half * 0.5;
    *ccx = cx + ((q & 1) ? h : -h);
    *ccy = cy + ((q & 2) ? h : -h);
}

static int insert_body(int node_idx, const Body *bodies, int bi) {
    if (node_idx < 0) return 0;

    QTNode *n = &pool[node_idx];

    if (n->total_mass == 0.0) {
        n->total_mass = bodies[bi].mass;
        n->cm_x = bodies[bi].x;
        n->cm_y = bodies[bi].y;
        n->body_idx = bi;
        return 1;
    }

    if (n->body_idx >= 0) {
        if (n->half < 1e-6) {
            add_body_mass(n, &bodies[bi]);
            return 1;
        }

        int existing = n->body_idx;
        int qe = quadrant(n->cx, n->cy, bodies[existing].x, bodies[existing].y);
        double ccx, ccy;
        child_center(n->cx, n->cy, n->half, qe, &ccx, &ccy);
        int child = new_node(ccx, ccy, n->half * 0.5);
        if (child < 0) {
            add_body_mass(n, &bodies[bi]);
            return 1;
        }

        n = &pool[node_idx];
        n->total_mass = bodies[existing].mass;
        n->cm_x = bodies[existing].x;
        n->cm_y = bodies[existing].y;
        n->children[qe] = child;
        n->body_idx = -1;
        insert_body(child, bodies, existing);
        n = &pool[node_idx];
    }

    int q = quadrant(n->cx, n->cy, bodies[bi].x, bodies[bi].y);
    if (n->children[q] == -1) {
        double ccx, ccy;
        child_center(n->cx, n->cy, n->half, q, &ccx, &ccy);
        n->children[q] = new_node(ccx, ccy, n->half * 0.5);
        if (n->children[q] < 0) return 0;
        n = &pool[node_idx];
    }

    if (!insert_body(n->children[q], bodies, bi)) return 0;
    n = &pool[node_idx];
    add_body_mass(n, &bodies[bi]);
    return 1;
}

int qt_build(const Body *bodies, int n) {
    pool_size = 0;
    pool_overflowed = 0;

    if (n <= 0) return -1;

    double min_x = bodies[0].x, max_x = bodies[0].x;
    double min_y = bodies[0].y, max_y = bodies[0].y;
    for (int i = 1; i < n; i++) {
        if (bodies[i].x < min_x) min_x = bodies[i].x;
        if (bodies[i].x > max_x) max_x = bodies[i].x;
        if (bodies[i].y < min_y) min_y = bodies[i].y;
        if (bodies[i].y > max_y) max_y = bodies[i].y;
    }

    double cx   = (min_x + max_x) * 0.5;
    double cy   = (min_y + max_y) * 0.5;
    double half = fmax(max_x - min_x, max_y - min_y) * 0.5 + 1.0;

    int root = new_node(cx, cy, half);
    for (int i = 0; i < n; i++)
        insert_body(root, bodies, i);
    return root;
}

int qt_overflowed(void) {
    return pool_overflowed;
}

/* Accumulate gravitational acceleration on body bi from subtree at node_idx. */
static void body_accel(int node_idx, const Body *bodies, int bi,
                        double *ax, double *ay) {
    if (node_idx < 0) return;
    const QTNode *n = &pool[node_idx];
    if (n->total_mass == 0.0) return;
    if (n->body_idx == bi && n->total_mass == bodies[bi].mass) return;

    double dx    = n->cm_x - bodies[bi].x;
    double dy    = n->cm_y - bodies[bi].y;
    double dist2 = dx*dx + dy*dy;
    double dist  = sqrt(dist2);

    /* Treat as point mass if leaf or if cell is sufficiently far away */
    if (n->body_idx >= 0 || (dist > 0.0 && (n->half * 2.0) / dist < THETA)) {
        double sdist2 = dist2 + EPSILON*EPSILON;
        double sdist  = sqrt(sdist2);
        double mag    = G * n->total_mass / (sdist2 * sdist);
        *ax += mag * dx;
        *ay += mag * dy;
    } else {
        for (int i = 0; i < 4; i++)
            body_accel(n->children[i], bodies, bi, ax, ay);
    }
}

void qt_accel(int root, const Body *bodies, int n, double *ax, double *ay) {
    for (int i = 0; i < n; i++) {
        ax[i] = 0.0; ay[i] = 0.0;
        body_accel(root, bodies, i, &ax[i], &ay[i]);
    }
}

/* Count bodies within radius r of bodies[bi] using the existing tree.
   Prunes cells whose nearest corner is farther than r. */
static int count_in_radius(int node_idx, const Body *bodies, int bi, double r2) {
    if (node_idx < 0) return 0;
    const QTNode *n = &pool[node_idx];
    if (n->total_mass == 0.0) return 0;

    double bx = bodies[bi].x, by = bodies[bi].y;
    /* Nearest point in this cell's AABB to the query body */
    double nx = fmax(n->cx - n->half, fmin(bx, n->cx + n->half));
    double ny = fmax(n->cy - n->half, fmin(by, n->cy + n->half));
    double dx = nx - bx, dy = ny - by;
    if (dx*dx + dy*dy > r2) return 0; /* cell entirely outside radius */

    if (n->body_idx >= 0) { /* leaf */
        if (n->body_idx == bi) return 0;
        double ex = bodies[n->body_idx].x - bx;
        double ey = bodies[n->body_idx].y - by;
        return (ex*ex + ey*ey <= r2) ? 1 : 0;
    }

    int count = 0;
    for (int i = 0; i < 4; i++)
        count += count_in_radius(n->children[i], bodies, bi, r2);
    return count;
}

void qt_density(int root, Body *bodies, int n, double radius) {
    double r2 = radius * radius;
    for (int i = 0; i < n; i++) {
        double d = (double)count_in_radius(root, bodies, i, r2) / 20.0;
        bodies[i].density = d > 1.0 ? 1.0 : d;
    }
}
