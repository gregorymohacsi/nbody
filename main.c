#include <SDL3/SDL.h>
#include <stdio.h>
#include "sim.h"
#include "quadtree.h"
#include "render.h"
#include "quadtree.h"

#define WIN_W  1280
#define WIN_H   720
#define TARGET_FPS 60

static const char *TITLE_DISK      = "nbody: rotating disk  [L-drag=spawn/fling  R-drag=pan  wheel=zoom  R/G=scenes  D=density]";
static const char *TITLE_COLLISION = "nbody: galaxy collision  [L-drag=spawn/fling  R-drag=pan  wheel=zoom  R/G=scenes  D=density]";

static void screen_to_world(float sx, float sy, int win_w, int win_h,
                            double cam_x, double cam_y, double zoom,
                            double *wx, double *wy) {
    *wx = cam_x + ((double)sx - win_w * 0.5) / zoom;
    *wy = cam_y + ((double)sy - win_h * 0.5) / zoom;
}

static void spawn_body(Body *bodies, int *next_spawn, double x, double y,
                       double vx, double vy) {
    int idx = *next_spawn;
    bodies[idx].x = x;
    bodies[idx].y = y;
    bodies[idx].vx = vx;
    bodies[idx].vy = vy;
    bodies[idx].mass = CENTRAL_MASS * 2.5;
    bodies[idx].density = 0.0;

    idx++;
    if (idx >= N_BODIES) idx = 1;
    *next_spawn = idx;
}

int main(void) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow(TITLE_DISK, WIN_W, WIN_H, 0);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) {
        fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    static Body bodies[N_BODIES];
    sim_init(bodies, N_BODIES);

    int paused       = 0;
    int scenario     = 0;   /* 0 = rotating disk, 1 = galaxy collision */
    int density_mode = 0;   /* 0 = speed colour, 1 = density colour */
    int next_spawn   = 1;
    int left_dragging = 0;
    int right_dragging = 0;
    double drag_start_x = 0.0, drag_start_y = 0.0;
    double cam_x = 0.0, cam_y = 0.0;
    double zoom = 1.0;
    double speed_mult = 1.0;
    const double SPEED_STEP    = 1.5;
    const double SPEED_MIN     = 0.1;
    const double SPEED_MAX_MULT = 16.0;

    int running = 1;
    Uint64 frame_ns = 1000000000ULL / TARGET_FPS;
    Uint64 fps_window_start = SDL_GetTicksNS();
    int fps_frames = 0;
    double fps = 0.0;

    while (running) {
        Uint64 frame_start = SDL_GetTicksNS();

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                running = 0;
            } else if (e.type == SDL_EVENT_KEY_DOWN) {
                switch (e.key.key) {
                case SDLK_ESCAPE:
                case SDLK_Q:
                    running = 0;
                    break;
                case SDLK_SPACE:
                    paused = !paused;
                    break;
                case SDLK_PLUS:
                case SDLK_EQUALS:
                    speed_mult *= SPEED_STEP;
                    if (speed_mult > SPEED_MAX_MULT) speed_mult = SPEED_MAX_MULT;
                    break;
                case SDLK_MINUS:
                    speed_mult /= SPEED_STEP;
                    if (speed_mult < SPEED_MIN) speed_mult = SPEED_MIN;
                    break;
                case SDLK_R:
                    sim_init(bodies, N_BODIES);
                    scenario = 0;
                    next_spawn = 1;
                    cam_x = 0.0; cam_y = 0.0; zoom = 1.0;
                    SDL_SetWindowTitle(window, TITLE_DISK);
                    break;
                case SDLK_G:
                    sim_init_collision(bodies, N_BODIES);
                    scenario = 1;
                    next_spawn = 1;
                    cam_x = 0.0; cam_y = 0.0; zoom = 1.0;
                    SDL_SetWindowTitle(window, TITLE_COLLISION);
                    break;
                case SDLK_D:
                    density_mode = !density_mode;
                    break;
                }
            } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                if (e.button.button == SDL_BUTTON_LEFT) {
                    int rw, rh;
                    SDL_GetRenderOutputSize(renderer, &rw, &rh);
                    screen_to_world(e.button.x, e.button.y, rw, rh, cam_x, cam_y, zoom,
                                    &drag_start_x, &drag_start_y);
                    left_dragging = 1;
                } else if (e.button.button == SDL_BUTTON_RIGHT) {
                    right_dragging = 1;
                }
            } else if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) {
                if (e.button.button == SDL_BUTTON_LEFT && left_dragging) {
                    int rw, rh;
                    double wx, wy;
                    SDL_GetRenderOutputSize(renderer, &rw, &rh);
                    screen_to_world(e.button.x, e.button.y, rw, rh, cam_x, cam_y, zoom,
                                    &wx, &wy);
                    spawn_body(bodies, &next_spawn, drag_start_x, drag_start_y,
                               (wx - drag_start_x) * 0.15,
                               (wy - drag_start_y) * 0.15);
                    left_dragging = 0;
                } else if (e.button.button == SDL_BUTTON_RIGHT) {
                    right_dragging = 0;
                }
            } else if (e.type == SDL_EVENT_MOUSE_MOTION) {
                if (right_dragging) {
                    cam_x -= e.motion.xrel / zoom;
                    cam_y -= e.motion.yrel / zoom;
                }
            } else if (e.type == SDL_EVENT_MOUSE_WHEEL) {
                double old_zoom = zoom;
                if (e.wheel.y > 0.0f)
                    zoom *= 1.15;
                else if (e.wheel.y < 0.0f)
                    zoom /= 1.15;
                if (zoom < 0.1) zoom = 0.1;
                if (zoom > 8.0) zoom = 8.0;

                if (zoom != old_zoom) {
                    float mx, my;
                    int rw, rh;
                    double before_x, before_y, after_x, after_y;
                    SDL_GetMouseState(&mx, &my);
                    SDL_GetRenderOutputSize(renderer, &rw, &rh);
                    screen_to_world(mx, my, rw, rh, cam_x, cam_y, old_zoom,
                                    &before_x, &before_y);
                    screen_to_world(mx, my, rw, rh, cam_x, cam_y, zoom,
                                    &after_x, &after_y);
                    cam_x += before_x - after_x;
                    cam_y += before_y - after_y;
                }
            }
        }
        if (!paused) {
            int steps = (int)(speed_mult + 0.5);
            if (steps < 1) steps = 1;
            double dt = DT * speed_mult / steps;
            for (int s = 0; s < steps; s++)
                sim_step(bodies, N_BODIES, dt);
        }

        int rw, rh;
        SDL_GetRenderOutputSize(renderer, &rw, &rh);
        render_frame(renderer, bodies, N_BODIES, rw, rh, density_mode,
                     cam_x, cam_y, zoom);
        const char *hud_mode = scenario
            ? (density_mode ? "collision density" : "collision speed")
            : (density_mode ? "disk density" : "disk speed");
        RenderHUD hud = {
            .body_count = N_BODIES,
            .fps = fps,
            .speed_multiplier = paused ? 0.0 : speed_mult,
            .mode = hud_mode,
            .quadtree_overflow = qt_overflowed()
        };
        render_hud(renderer, rw, rh, &hud);
        SDL_RenderPresent(renderer);

        Uint64 elapsed = SDL_GetTicksNS() - frame_start;
        if (elapsed < frame_ns)
            SDL_DelayNS(frame_ns - elapsed);

        fps_frames++;
        Uint64 fps_now = SDL_GetTicksNS();
        Uint64 fps_elapsed = fps_now - fps_window_start;
        if (fps_elapsed >= 250000000ULL) {
            fps = (double)fps_frames * 1000000000.0 / (double)fps_elapsed;
            fps_frames = 0;
            fps_window_start = fps_now;
        }
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
