/* gvfx — efectos de gameplay como datos (decals, trails, flashes).
 * Catálogo §6.10 F3 #12. Núcleo C99 headless: sin GPU, sin reloj, sin
 * azar, sin malloc tras Init. Ver docs/DESIGN.md. Compile-out:
 * -DGVFX_DISABLED apaga el módulo entero (stubs, ghost test).
 */
#ifndef GVFX_H
#define GVFX_H

#include <stdbool.h>
#include <stdint.h>

#ifndef GVFX_DISABLED

#define GV_MAX_DECALS 1024
#define GV_MAX_TRAILS 64
#define GV_TRAIL_POINTS 32
#define GV_MAX_FLASHES 64

typedef uint32_t GVColor; /* 0xRRGGBBAA (r en bits 24..31), casa */

typedef struct {
    float pos[3];
    float normal[3];
    float size;
    GVColor color;
    float ttl;
    float age;
} GVDecal;

typedef struct {
    float pos[3];
    float radius;
    GVColor color;
    float ttl;
    float age;
} GVFlash;

typedef struct {
    float pts[GV_TRAIL_POINTS][3];
    float ages[GV_TRAIL_POINTS];
    float ttls[GV_TRAIL_POINTS];
    uint32_t head; /* índice del punto MÁS VIEJO */
    uint32_t nPts;
    uint32_t id;
} GVTrail;

typedef struct {
    GVDecal decals[GV_MAX_DECALS];
    uint32_t nDecals;
    GVFlash flashes[GV_MAX_FLASHES];
    uint32_t nFlashes;
    GVTrail trails[GV_MAX_TRAILS];
    uint32_t nTrails;
    uint32_t nextId;
    uint32_t decalHighWater;
    uint32_t flashHighWater;
    uint32_t trailHighWater;
} GVFx;

typedef struct {
    float pos[3], normal[3];
    float size;
    GVColor color;
    float alpha; /* 1 - edad/ttl, fórmula canónica del oráculo */
} GVDecalView;

typedef struct {
    float pos[3];
    float radius;
    GVColor color;
    float intensity; /* (1 - edad/ttl)^2, fórmula canónica */
} GVFlashView;

typedef struct {
    uint32_t id;
    float pts[GV_TRAIL_POINTS][3]; /* del más VIEJO al más nuevo */
    float alphas[GV_TRAIL_POINTS]; /* 1 - edad/ttl por punto */
    uint32_t nPts;
} GVTrailView;

typedef struct {
    GVDecalView decals[GV_MAX_DECALS];
    uint32_t nDecals;
    GVFlashView flashes[GV_MAX_FLASHES];
    uint32_t nFlashes;
    GVTrailView trails[GV_MAX_TRAILS];
    uint32_t nTrails;
} GVView;

int GV_Init(GVFx* fx);
void GV_Clear(GVFx* fx);

/* 0 ok | -1 error (nulos, ttl/size/radio ≤ 0, cola llena). Sin efecto
 * parcial en error. */
int GV_Decal(GVFx* fx, const float pos[3], const float normal[3],
             float size, GVColor color, float ttl);
int GV_Flash(GVFx* fx, const float pos[3], float radius, GVColor color,
             float ttl);
int GV_TrailPoint(GVFx* fx, uint32_t id, const float pos[3], float ttl);

/* Envejece y compacta estable (orden de supervivientes intacto).
 * dt < 0 = -1 sin efecto; dt = 0 válido. */
int GV_Tick(GVFx* fx, float dt);

/* Solo lectura; deriva alpha/intensidad con las fórmulas canónicas. */
void GV_View(const GVFx* fx, GVView* out);

#else /* GVFX_DISABLED: stubs de la casa */

typedef uint32_t GVColor;
typedef struct { int _apagado; } GVFx;
typedef struct { int _apagado; } GVView;
int GV_Init(GVFx* fx);
void GV_Clear(GVFx* fx);
int GV_Decal(GVFx* fx, const float pos[3], const float normal[3], float size,
             GVColor color, float ttl);
int GV_Flash(GVFx* fx, const float pos[3], float radius, GVColor color,
             float ttl);
int GV_TrailPoint(GVFx* fx, uint32_t id, const float pos[3], float ttl);
int GV_Tick(GVFx* fx, float dt);
void GV_View(const GVFx* fx, GVView* out);

#endif /* GVFX_DISABLED */

#endif /* GVFX_H */
