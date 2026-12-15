/* rlia_raylib.h — capa fina de DIBUJO de IA (11).
 * El nucleo (rlia_core.c) decide; esto solo pinta el resultado.
 * Parametrizado: colores por estado, tamano, cono de vision on/off.
 */
#ifndef RLIA_RAYLIB_H
#define RLIA_RAYLIB_H

#include "rlia.h"
#include "raylib.h"
#include <math.h>

#ifndef RLIA_PI
#define RLIA_PI 3.14159265358979f
#endif

typedef struct RLIA_DrawCfg {
    float  size;            /* radio del agente en px */
    bool   drawCone;        /* pintar cono de vision  */
    Color  colIdle, colWander, colSeek, colFlee;
} RLIA_DrawCfg;

static inline RLIA_DrawCfg RLIA_DrawCfgDefault(void) {
    RLIA_DrawCfg c;
    c.size = 8.0f;
    c.drawCone = false;
    c.colIdle   = (Color){ 120, 120, 130, 255 };
    c.colWander = (Color){  90, 160, 230, 255 };
    c.colSeek   = (Color){ 240, 200,  70, 255 };
    c.colFlee   = (Color){ 240,  70,  60, 255 };
    return c;
}

static inline Color RLIA_StateColor(RLIA_DrawCfg *c, RLIA_State s) {
    switch (s) {
    case RLIA_FLEE:   return c->colFlee;
    case RLIA_SEEK:   return c->colSeek;
    case RLIA_WANDER: return c->colWander;
    default:          return c->colIdle;
    }
}

/* Dibuja un agente (2D): triangulo orientado a su velocidad + estado. */
static inline void RLIA_DrawAgent2D(int id, RLIA_DrawCfg *c) {
    const float *pos = RLIA_GetPos(id);
    const float *vel = RLIA_GetVel(id);
    RLIA_State st = RLIA_GetState(id);
    Color col = RLIA_StateColor(c, st);
    float ang = (fabsf(vel[0]) + fabsf(vel[1])) > 1e-4f
              ? atan2f(vel[1], vel[0]) : 0.0f;
    if (c->drawCone && st == RLIA_SEEK) {
        float fov = 60.0f * (RLIA_PI / 180.0f);
        DrawCircleSector((Vector2){ pos[0], pos[1] }, c->size * 4.0f,
                         (ang - fov) * (180.0f / RLIA_PI),
                         (ang + fov) * (180.0f / RLIA_PI),
                         12, (Color){ col.r, col.g, col.b, 40 });
    }
    Vector2 tip = { pos[0] + cosf(ang) * c->size * 1.6f,
                    pos[1] + sinf(ang) * c->size * 1.6f };
    Vector2 l   = { pos[0] + cosf(ang + 2.5f) * c->size,
                    pos[1] + sinf(ang + 2.5f) * c->size };
    Vector2 r   = { pos[0] + cosf(ang - 2.5f) * c->size,
                    pos[1] + sinf(ang - 2.5f) * c->size };
    DrawTriangle(tip, l, r, col);
    DrawCircleLines((int)pos[0], (int)pos[1], c->size * 0.7f, col);
}

/* Dibuja todos los agentes. */
static inline void RLIA_DrawAll2D(RLIA_DrawCfg *c) {
    for (int i = 0; i < RLIA_AgentCount(); i++) RLIA_DrawAgent2D(i, c);
}

#endif /* RLIA_RAYLIB_H */
