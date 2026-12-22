/* rl_ai_raylib.h — capa fina de DIBUJO de IA (11).
 * El nucleo (rl_ai_core.c) decide; esto solo pinta el resultado.
 * Parametrizado: colores por estado, tamano, cono de vision on/off.
 */
#ifndef RL_AI_RAYLIB_H
#define RL_AI_RAYLIB_H

#include "rl_ai.h"
#include "raylib.h"
#include <math.h>

#ifndef RL_AI_PI
#define RL_AI_PI 3.14159265358979f
#endif

typedef struct RL_AI_DrawCfg {
    float  size;            /* radio del agente en px */
    bool   drawCone;        /* pintar cono de vision  */
    Color  colIdle, colWander, colSeek, colFlee;
} RL_AI_DrawCfg;

static inline RL_AI_DrawCfg RL_AI_DrawCfgDefault(void) {
    RL_AI_DrawCfg c;
    c.size = 8.0f;
    c.drawCone = false;
    c.colIdle   = (Color){ 120, 120, 130, 255 };
    c.colWander = (Color){  90, 160, 230, 255 };
    c.colSeek   = (Color){ 240, 200,  70, 255 };
    c.colFlee   = (Color){ 240,  70,  60, 255 };
    return c;
}

static inline Color RL_AI_StateColor(RL_AI_DrawCfg *c, RL_AI_State s) {
    switch (s) {
    case RL_AI_FLEE:   return c->colFlee;
    case RL_AI_SEEK:   return c->colSeek;
    case RL_AI_WANDER: return c->colWander;
    default:          return c->colIdle;
    }
}

/* Dibuja un agente (2D): triangulo orientado a su velocidad + estado. */
static inline void RL_AI_DrawAgent2D(int id, RL_AI_DrawCfg *c) {
    const float *pos = RL_AI_GetPos(id);
    const float *vel = RL_AI_GetVel(id);
    RL_AI_State st = RL_AI_GetState(id);
    Color col = RL_AI_StateColor(c, st);
    float ang = (fabsf(vel[0]) + fabsf(vel[1])) > 1e-4f
              ? atan2f(vel[1], vel[0]) : 0.0f;
    if (c->drawCone && st == RL_AI_SEEK) {
        float fov = 60.0f * (RL_AI_PI / 180.0f);
        DrawCircleSector((Vector2){ pos[0], pos[1] }, c->size * 4.0f,
                         (ang - fov) * (180.0f / RL_AI_PI),
                         (ang + fov) * (180.0f / RL_AI_PI),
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
static inline void RL_AI_DrawAll2D(RL_AI_DrawCfg *c) {
    for (int i = 0; i < RL_AI_AgentCount(); i++) RL_AI_DrawAgent2D(i, c);
}

#endif /* RL_AI_RAYLIB_H */
