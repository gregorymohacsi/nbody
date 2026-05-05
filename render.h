#pragma once
#include <SDL3/SDL.h>
#include "sim.h"

typedef struct {
    int body_count;
    double fps;
    double speed_multiplier;
    const char *mode;
    int quadtree_overflow;
} RenderHUD;

void render_frame(SDL_Renderer *renderer, const Body *bodies, int n,
                  int win_w, int win_h, int density_mode,
                  double cam_x, double cam_y, double zoom);

void render_hud(SDL_Renderer *renderer, int win_w, int win_h,
                const RenderHUD *hud);
