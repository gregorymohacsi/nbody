#pragma once
#include <math.h>

typedef struct { double x, y; } Vec2;

static inline Vec2 vec2_add(Vec2 a, Vec2 b)      { return (Vec2){a.x+b.x, a.y+b.y}; }
static inline Vec2 vec2_sub(Vec2 a, Vec2 b)      { return (Vec2){a.x-b.x, a.y-b.y}; }
static inline Vec2 vec2_scale(Vec2 a, double s)  { return (Vec2){a.x*s, a.y*s}; }
static inline double vec2_dot(Vec2 a, Vec2 b)    { return a.x*b.x + a.y*b.y; }
static inline double vec2_length(Vec2 a)         { return sqrt(a.x*a.x + a.y*a.y); }
static inline double vec2_distance(Vec2 a, Vec2 b) { return vec2_length(vec2_sub(a, b)); }

static inline Vec2 vec2_normalize(Vec2 a) {
    double len = vec2_length(a);
    if (len < 1e-12) return (Vec2){0, 0};
    return vec2_scale(a, 1.0 / len);
}
