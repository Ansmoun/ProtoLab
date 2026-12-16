/* rld_raylib.h — capa fina de dibujo del debug draw (P-08, módulo 14).
 *
 * SOLO DIBUJA lo que el núcleo rld decidió: recorre las primitivas vivas
 * y las traduce a llamadas raylib. No decide nada (S2/S5: la capa aplica).
 * Header-only: incluye "raylib.h" ANTES que este archivo (real o stub).
 * El núcleo rld no depende de raylib.
 *
 *   RLD_Draw2D(void)  → LINE2/CIRCLE2/BOX2 (modo 2D, tras EndMode2D no)
 *   RLD_Draw3D(void)  → LINE3/BOX3 (dentro de BeginMode3D)
 *
 * Poligonización fija: el círculo lo dibuja DrawCircleLines de raylib;
 * BOX3 = 12 aristas exactas del AABB. Color = paleta + alpha_q8 del frame.
 */
#ifndef RLD_RAYLIB_H
#define RLD_RAYLIB_H

#include "rld.h"

static inline Color RLD_ColorOf(const RLD_Prim* p)
{
    int rgb = RLD_ColorRGB(p->color);
    if (rgb < 0) rgb = 0xFFFFFF;
    Color c;
    c.r = (unsigned char)((rgb >> 16) & 0xFF);
    c.g = (unsigned char)((rgb >> 8) & 0xFF);
    c.b = (unsigned char)(rgb & 0xFF);
    c.a = p->alpha_q8;
    return c;
}

static inline void RLD_Draw2D(void)
{
    int n = RLD_Count();
    for (int i = 0; i < n; i++) {
        RLD_Prim p;
        if (!RLD_Get(i, &p)) continue;
        Color c = RLD_ColorOf(&p);
        switch (p.type) {
        case RLD_LINE2:
            DrawLineEx((Vector2){p.a[0], p.a[1]}, (Vector2){p.b[0], p.b[1]}, 1.0f, c);
            break;
        case RLD_CIRCLE2:
            DrawCircleLines((int)p.a[0], (int)p.a[1], p.b[0], c);
            break;
        case RLD_BOX2: {
            Vector2 v0 = {p.a[0], p.a[1]}, v1 = {p.b[0], p.a[1]};
            Vector2 v2 = {p.b[0], p.b[1]}, v3 = {p.a[0], p.b[1]};
            DrawLineEx(v0, v1, 1.0f, c);
            DrawLineEx(v1, v2, 1.0f, c);
            DrawLineEx(v2, v3, 1.0f, c);
            DrawLineEx(v3, v0, 1.0f, c);
            break;
        }
        default:
            break; /* 3D: solo en RLD_Draw3D */
        }
    }
}

static inline void RLD_Draw3D(void)
{
    int n = RLD_Count();
    for (int i = 0; i < n; i++) {
        RLD_Prim p;
        if (!RLD_Get(i, &p)) continue;
        if (p.type != RLD_LINE3 && p.type != RLD_BOX3) continue;
        Color c = RLD_ColorOf(&p);
        if (p.type == RLD_LINE3) {
            DrawLine3D((Vector3){p.a[0], p.a[1], p.a[2]},
                       (Vector3){p.b[0], p.b[1], p.b[2]}, c);
        } else {
            /* 12 aristas del AABB */
            Vector3 v[8];
            for (int k = 0; k < 8; k++) {
                v[k].x = (k & 1) ? p.b[0] : p.a[0];
                v[k].y = (k & 2) ? p.b[1] : p.a[1];
                v[k].z = (k & 4) ? p.b[2] : p.a[2];
            }
            static const int edges[12][2] = {
                {0,1},{1,3},{3,2},{2,0}, /* cara inferior */
                {4,5},{5,7},{7,6},{6,4}, /* cara superior */
                {0,4},{1,5},{2,6},{3,7}  /* verticales */
            };
            for (int e = 0; e < 12; e++) DrawLine3D(v[edges[e][0]], v[edges[e][1]], c);
        }
    }
}

#endif /* RLD_RAYLIB_H */
