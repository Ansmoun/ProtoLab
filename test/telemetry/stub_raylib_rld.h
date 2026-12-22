/* stub mínimo de raylib para validar la capa de dibujo rld SIN ventana.
 * Igual que la validación de ginput: compila, enlaza y CORRE contra un
 * doble de raylib; la GPU real se confirma en la máquina del admin. */
#ifndef STUB_RAYLIB_RLD_H
#define STUB_RAYLIB_RLD_H

#include <stdbool.h>

typedef struct { float x, y; } Vector2;
typedef struct { float x, y, z; } Vector3;
typedef struct { unsigned char r, g, b, a; } Color;

#define STUB_RLD_MAX 256

typedef struct { Vector2 a, b; Color c; } StubLine2;
typedef struct { Vector3 a, b; Color c; } StubLine3;
typedef struct { float x, y, r; Color c; } StubCircle;

static StubLine2 stub_l2[STUB_RLD_MAX]; static int stub_l2_n;
static StubLine3 stub_l3[STUB_RLD_MAX]; static int stub_l3_n;
static StubCircle stub_circ[STUB_RLD_MAX]; static int stub_circ_n;

static void stub_rld_reset(void)
{
    stub_l2_n = 0; stub_l3_n = 0; stub_circ_n = 0;
}

static void DrawLineEx(Vector2 a, Vector2 b, float thick, Color c)
{
    (void)thick;
    if (stub_l2_n < STUB_RLD_MAX) {
        stub_l2[stub_l2_n].a = a; stub_l2[stub_l2_n].b = b;
        stub_l2[stub_l2_n].c = c;
        stub_l2_n++;
    }
}

static void DrawCircleLines(int cx, int cy, float radius, Color c)
{
    if (stub_circ_n < STUB_RLD_MAX) {
        stub_circ[stub_circ_n].x = (float)cx; stub_circ[stub_circ_n].y = (float)cy;
        stub_circ[stub_circ_n].r = radius; stub_circ[stub_circ_n].c = c;
        stub_circ_n++;
    }
}

static void DrawLine3D(Vector3 a, Vector3 b, Color c)
{
    if (stub_l3_n < STUB_RLD_MAX) {
        stub_l3[stub_l3_n].a = a; stub_l3[stub_l3_n].b = b;
        stub_l3[stub_l3_n].c = c;
        stub_l3_n++;
    }
}

#endif /* STUB_RAYLIB_RLD_H */
