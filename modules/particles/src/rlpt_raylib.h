// rlpt_raylib.h — capa fina de Particulas (1): dibuja lo que el nucleo
// simulo. Nada de decision aqui. 2D: circulos con color/alpha de la curva.
// 3D: GetParticle recorrida por el consumidor (billboard a su eleccion).
#ifndef RLPT_RAYLIB_H
#define RLPT_RAYLIB_H

#ifndef RLPT_DISABLED
#include "rlpt.h"
#include "raylib.h"

// dibuja todas las vivas en 2D (modo mundo: llamar dentro de BeginMode2D).
// additive != 0 -> blending aditivo (chispas); 0 -> alpha normal (smoke).
static void RLPT_Draw2D(int additive)
{
    if (additive) BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < RLPT_ParticleCount(); i++) {
        const RLPT_Particle *p = RLPT_GetParticle(i);
        if (!p) continue;
        float size, rgba[4];
        RLPT_ParticleSize(p, &size);
        RLPT_ParticleColor(p, rgba);
        unsigned char a = (unsigned char)(rgba[3] * 255.0f);
        Color c = { (unsigned char)(rgba[0] * 255.0f),
                    (unsigned char)(rgba[1] * 255.0f),
                    (unsigned char)(rgba[2] * 255.0f), a };
        DrawCircle((int)p->pos[0], (int)p->pos[1], size > 0.5f ? size : 0.5f, c);
    }
    if (additive) EndBlendMode();
}

// lectura 3D por si el consumidor quiere billboards: una particula como
// Vector3/float; la decision de textura y blending es SUYA (no del nucleo).
static Vector3 RLPT_Pos3(const RLPT_Particle *p)
{
    Vector3 v = { p ? p->pos[0] : 0.0f, p ? p->pos[1] : 0.0f, p ? p->pos[2] : 0.0f };
    return v;
}

#else
// ghost: sin cuerpo, compila fuera
typedef struct RLPT_RaylibGhost { int unused; } RLPT_RaylibGhost;
#endif // RLPT_DISABLED
#endif // RLPT_RAYLIB_H
