# CLAUDE.md — nbody gravity simulator

## Project Goal

A real-time N-body gravity simulator in C with SDL3 rendering. The aim is something that looks alive — watch a galaxy form, collapse, collide. Fun, not practical.

## Dev Environment

- **OS**: Windows with MSYS2/GCC
- **SDL3**: Already installed, available via `pkg-config`
- **Build**: `make` from project root
- **Run**: `./nbody` (or `nbody.exe` on Windows)

## Build

```bash
make
./nbody
```

## Project Structure

```
nbody/
├── CLAUDE.md
├── Makefile
├── main.c          # SDL3 init/teardown, game loop, input
├── vec2.h          # Inline 2D vector math
├── sim.h           # Body struct, constants, function declarations
├── sim.c           # Physics: leapfrog integration, BH gravity
├── quadtree.h      # QTNode struct, qt_build / qt_accel declarations
├── quadtree.c      # Barnes-Hut quadtree — pool allocator, O(n log n) gravity
├── render.h
└── render.c        # SDL3 rendering with additive blending
```

## Architecture

### vec2.h
Inline 2D vector math only — no .c file needed:
- `vec2_add`, `vec2_sub`, `vec2_scale`, `vec2_dot`
- `vec2_length`, `vec2_normalize`
- `vec2_distance`

### sim.h / sim.c
```c
typedef struct {
    double x, y;       // position
    double vx, vy;     // velocity
    double mass;
    double density;    // normalised neighbour count [0,1], computed each step
} Body;
```
- `sim_init(Body *bodies, int n)` — rotating single disk
- `sim_init_collision(Body *bodies, int n)` — two counter-rotating disks drifting toward each other
- `sim_step(Body *bodies, int n, double dt)` — one leapfrog step (KDK); force + density via Barnes-Hut

### quadtree.h / quadtree.c
- Pool allocator: flat static array of `QTNode[16000]`, reset to zero each frame — no malloc/free in the hot path
- `QTNode`: bounding box (cx, cy, half), total mass, centre of mass, 4 child indices (-1 = absent), body index (-1 for internal)
- `qt_build(bodies, n)` — computes tight bounding box, inserts all bodies; centre of mass aggregated bottom-up during insert
- `qt_accel(root, bodies, n, ax, ay)` — per-body tree walk; opening criterion `(2·half / dist) < θ=0.5`; softened force at leaf or when criterion passes
- `qt_density(root, bodies, n, radius)` — per-body neighbour count within radius using AABB pruning; normalised against 20 and stored in `body->density`

### render.h / render.c
- `SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD)` — additive blending so dense clusters glow naturally
- Two colour modes (toggle D): speed (slow=blue → fast=yellow/white) and density (sparse=red → medium=orange → dense=blue-white)
- Bloom pass: each body rendered as a 7×7 soft rect at alpha 15 before the sharp point pass
- Central heavy bodies (mass > 5) rendered as 5×5 bright white rect with larger bloom

### main.c
- SDL3 window 1280x720, black background
- Target 60fps via `SDL_Delay`
- Input: `ESC`/Q = quit, `SPACE` = pause, `+`/`-` = speed, `R` = reset disk, `G` = galaxy collision, `D` = toggle density colour

## Physics Constants

```c
#define G         1.0    // gravitational constant (sim units)
#define EPSILON   5.0    // softening factor (prevents singularity at close range)
#define DT        0.1    // base timestep
#define N_BODIES  2000   // bumped from 300; BH tree keeps this at 60fps
#define THETA     0.5    // Barnes-Hut opening criterion (in quadtree.h)
```

Leapfrog (Störmer-Verlet) integration — NOT Euler. Leapfrog is symplectic so energy doesn't slowly bleed away over time, which matters a lot for visual stability.

## Initial Conditions

Rotating disk:
- Bodies distributed randomly within a circle of radius ~300 units
- Velocities set for approximate circular orbit: `v = sqrt(G * M_total / r)`, perpendicular to radius vector
- One central heavy body, mass = 10x normal body mass, at origin
- Normal body mass = 1.0

## Development Phases

### Phase 1 — Working sim ✓ COMPLETE
- [x] Project scaffold
- [x] vec2.h math
- [x] Direct O(n²) gravity + leapfrog
- [x] SDL3 rendering with additive blending
- [x] Rotating disk initial conditions
- [x] Basic input (pause, quit, speed)

### Phase 2 — Scale up ✓ COMPLETE (2026-05-01)
- [x] Barnes-Hut quadtree (O(n log n)) — `quadtree.h` / `quadtree.c`
- [x] Pool allocator: 16 000-node flat array, zero malloc in hot path
- [x] N_BODIES bumped to 2000; builds clean, zero warnings

### Phase 3 — Scenarios & polish ✓ COMPLETE (2026-05-01)
- [x] Galaxy collision: two counter-rotating disks (`sim_init_collision`, press G)
- [x] Color by local density — tree-walk neighbour count, normalised, stored in `body->density`
- [x] Bloom post-process: 7×7 soft rect at alpha 15 before body points, additive blend

### Phase 4 — Rabbit holes (optional)
- [ ] 3D positions projected to 2D with rotating camera
- [ ] "Render mode": path-traced image of the particle field (option 3 crossover)

## Notes

- Keep it single-file friendly where possible — this is a fun project, not an enterprise codebase
- Prefer `double` for physics, `float` is fine for render coords
- The softening epsilon is the most important tuning knob — too small = explosions, too large = boring blobs
- If bodies escape to infinity, the initial velocity scaling is off — check the `sqrt(G * M / r)` term
