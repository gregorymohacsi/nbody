#include "render.h"
#include "sim.h"
#include <math.h>
#include <stdio.h>

#define SPEED_MAX 8.0

static void speed_color(const Body *b, Uint8 *r, Uint8 *g, Uint8 *bout) {
    double t = sqrt(b->vx * b->vx + b->vy * b->vy) / SPEED_MAX;
    if (t > 1.0) t = 1.0;
    *r    = (Uint8)(20  + t * 235);
    *g    = (Uint8)(60  + t * 160);
    *bout = (Uint8)(255 - t * 155);
}

static void density_color(const Body *b, Uint8 *r, Uint8 *g, Uint8 *bout) {
    double t = b->density;
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    /* sparse: dim red (80,10,10) → medium: orange (220,120,20) → dense: blue-white (180,220,255) */
    double rv, gv, bv;
    if (t < 0.5) {
        double u = t * 2.0;
        rv = 80  + u * (220 -  80);
        gv = 10  + u * (120 -  10);
        bv = 10  + u * ( 20 -  10);
    } else {
        double u = (t - 0.5) * 2.0;
        rv = 220 + u * (180 - 220);
        gv = 120 + u * (220 - 120);
        bv =  20 + u * (255 -  20);
    }
    *r    = (Uint8)rv;
    *g    = (Uint8)gv;
    *bout = (Uint8)bv;
}

void render_frame(SDL_Renderer *renderer, const Body *bodies, int n,
                  int win_w, int win_h, int density_mode,
                  double cam_x, double cam_y, double zoom) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);

    float cx = win_w / 2.0f;
    float cy = win_h / 2.0f;

    /* Bloom pass: large soft rects at low alpha before sharp body dots */
    for (int i = 0; i < n; i++) {
        float px = cx + (float)((bodies[i].x - cam_x) * zoom);
        float py = cy + (float)((bodies[i].y - cam_y) * zoom);

        Uint8 r, g, b;
        if (density_mode)
            density_color(&bodies[i], &r, &g, &b);
        else
            speed_color(&bodies[i], &r, &g, &b);

        if (bodies[i].mass > 5.0) {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 15);
            float size = (float)(13.0 * zoom);
            if (size < 5.0f) size = 5.0f;
            SDL_FRect bloom = {px - size * 0.5f, py - size * 0.5f, size, size};
            SDL_RenderFillRect(renderer, &bloom);
        } else {
            SDL_SetRenderDrawColor(renderer, r, g, b, 15);
            float size = (float)(7.0 * zoom);
            if (size < 3.0f) size = 3.0f;
            SDL_FRect bloom = {px - size * 0.5f, py - size * 0.5f, size, size};
            SDL_RenderFillRect(renderer, &bloom);
        }
    }

    /* Sharp body pass */
    for (int i = 0; i < n; i++) {
        float px = cx + (float)((bodies[i].x - cam_x) * zoom);
        float py = cy + (float)((bodies[i].y - cam_y) * zoom);

        if (bodies[i].mass > 5.0) {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            float size = (float)(5.0 * zoom);
            if (size < 3.0f) size = 3.0f;
            SDL_FRect rect = {px - size * 0.5f, py - size * 0.5f, size, size};
            SDL_RenderFillRect(renderer, &rect);
        } else {
            Uint8 r, g, b;
            if (density_mode)
                density_color(&bodies[i], &r, &g, &b);
            else
                speed_color(&bodies[i], &r, &g, &b);
            SDL_SetRenderDrawColor(renderer, r, g, b, 255);
            SDL_RenderPoint(renderer, px, py);
        }
    }
}

static void hud_line(SDL_Renderer *renderer, float x, float y, const char *text) {
    SDL_SetRenderDrawColor(renderer, 220, 235, 255, 255);
    SDL_RenderDebugText(renderer, x, y, text);
}

void render_hud(SDL_Renderer *renderer, int win_w, int win_h,
                const RenderHUD *hud) {
    if (!hud) return;

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    SDL_FRect panel = {12.0f, 12.0f, 230.0f, 88.0f};
    if (win_w < 260) panel.w = (float)(win_w - 24);
    if (win_h < 112) panel.h = (float)(win_h - 24);

    SDL_SetRenderDrawColor(renderer, 8, 12, 18, 185);
    SDL_RenderFillRect(renderer, &panel);
    SDL_SetRenderDrawColor(renderer, 80, 110, 145, 220);
    SDL_RenderRect(renderer, &panel);

    const float x = panel.x + 10.0f;
    float y = panel.y + 9.0f;
    char text[80];

    snprintf(text, sizeof text, "Bodies: %d", hud->body_count);
    hud_line(renderer, x, y, text);
    y += 14.0f;

    snprintf(text, sizeof text, "FPS: %.1f", hud->fps);
    hud_line(renderer, x, y, text);
    y += 14.0f;

    snprintf(text, sizeof text, "Speed: %.2fx", hud->speed_multiplier);
    hud_line(renderer, x, y, text);
    y += 14.0f;

    snprintf(text, sizeof text, "Mode: %s", hud->mode ? hud->mode : "unknown");
    hud_line(renderer, x, y, text);
    y += 14.0f;

    snprintf(text, sizeof text, "Quadtree: %s", hud->quadtree_overflow ? "OVERFLOW" : "OK");
    if (hud->quadtree_overflow)
        SDL_SetRenderDrawColor(renderer, 255, 120, 80, 255);
    else
        SDL_SetRenderDrawColor(renderer, 150, 255, 180, 255);
    SDL_RenderDebugText(renderer, x, y, text);
}
