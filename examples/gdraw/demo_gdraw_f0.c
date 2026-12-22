#define _POSIX_C_SOURCE 199309L

/* demo_gdraw_f0 — demo headless de gdraw F0 (OMEGA).
 *
 * GUION que MUESTRA el sistema funcionando (no un cartel):
 *   1. una escena de depuración completa: caja del jugador (AABB), su
 *      OBB orientada, la esfera de ataque y líneas de raya
 *   2. los streams de la vista son DATOS: recuento exacto por tipo
 *   3. el texto flotante vive en el pool del frame (cadena + ancla)
 *   4. Begin descarga el frame (frame memory): el frame 2 solo tiene
 *      lo pedido en el frame 2
 *   5. determinismo ×2: la misma escena dos veces = streams byte a byte
 *   6. coste: frame de 680 prims dentro del presupuesto del roadmap
 *
 * make f0demo && build/demo_gdraw_f0   (EXIT 0 = demo en verde)
 */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gdraw.h"

static int g_phases_ok;
static int g_phases_total;

static void phase(const char* name, bool ok) {
    g_phases_total++;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
    if (ok) g_phases_ok++;
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static bool verts_equal(const GDVert* a, const GDVert* b, uint32_t n) {
    return n == 0 || memcmp(a, b, n * sizeof(GDVert)) == 0;
}

int main(void) {
    printf("== gdraw F0 — demo headless ==\n");

    /* 1. escena de depuración */
    GDDraw d;
    GD_Init(&d);
    GD_Begin(&d);
    float jmin[3] = {-0.4f, 0.f, -0.4f}, jmax[3] = {0.4f, 1.8f, 0.4f};
    GD_AABB(&d, jmin, jmax, 0x00FF00FFu);              /* caja del jugador */
    float center[3] = {0.f, 0.9f, 0.f};
    float rotationY[16] = {(float)cos(0.5), 0, -(float)sin(0.5), 0,
                       0, 1, 0, 0,
                       (float)sin(0.5), 0, (float)cos(0.5), 0,
                       0, 0, 0, 1};
    float half[3] = {0.35f, 0.35f, 0.35f};
    GD_OBB(&d, center, half, rotationY, 0x00FFFFFFu);      /* hitbox girada */
    float foco[3] = {0.f, 1.f, 0.f};
    GD_Sphere(&d, foco, 2.5f, 0xFFFF0080u);            /* radio de ataque */
    float r0[3] = {0.f, 1.f, 0.f}, r1[3] = {0.f, 1.f, -3.f};
    GD_Line(&d, r0, r1, 0xFF0000FFu);                  /* raya de mira */
    GD_Text(&d, foco, "JUGADOR", 0xFFFFFFFFu);         /* texto flotante */
    GD_End(&d);
    GDView v;
    GD_View(&d, &v);
    bool ok1 = v.nAabb == 24 && v.nObb == 24 &&
               v.nSphere == 3 * GD_SPHERE_SEG * 2 && v.nLines == 2 &&
               v.nText == 1;
    phase("1. escena de depuración (aabb+obb+esfera+línea+texto)", ok1);

    /* 2. streams como DATOS: presupuesto cobrado 12+12+36+1+1 = 62 */
    phase("2. streams como datos (presupuesto 62 prims)", v.nPrims == 62);

    /* 3. texto en el pool del frame */
    phase("3. texto flotante en el pool",
         v.nText == 1 && v.text[0].len == 7 &&
             memcmp(v.textPool + v.text[0].off, "JUGADOR", 7) == 0);

    /* 4. frame memory: el frame 2 solo tiene lo pedido ahora */
    uint64_t digest1 = 0;
    {
        GDView v1;
        GD_View(&d, &v1);
        digest1 = v1.nPrims;
    }
    GD_Begin(&d);
    float p0[3] = {0, 0, 0}, p1[3] = {1, 0, 0};
    GD_Line(&d, p0, p1, 7u);
    GD_End(&d);
    GD_View(&d, &v);
    phase("4. Begin descarga el frame (frame memory)",
         v.nAabb == 0 && v.nSphere == 0 && v.nText == 0 && v.nLines == 2 &&
             digest1 == 62);

    /* 5. determinismo ×2: la misma escena en dos GDDraw = byte a byte */
    GDDraw e1, e2;
    static const float MIN[3] = {-0.4f, 0.f, -0.4f};
    static const float MAX[3] = {0.4f, 1.8f, 0.4f};
    for (int run = 0; run < 2; run++) {
        GDDraw* g = run ? &e2 : &e1;
        GD_Init(g);
        GD_Begin(g);
        GD_AABB(g, MIN, MAX, 0x00FF00FFu);
        GD_Sphere(g, foco, 2.5f, 0xFFFF0080u);
        GD_Text(g, foco, "JUGADOR", 0xFFFFFFFFu);
        GD_End(g);
    }
    GDView w1, w2;
    GD_View(&e1, &w1);
    GD_View(&e2, &w2);
    phase("5. determinismo ×2 (streams byte a byte)",
         w1.nAabb == w2.nAabb && w1.nSphere == w2.nSphere &&
             verts_equal(w1.aabb, w2.aabb, w1.nAabb) &&
             verts_equal(w1.sphere, w2.sphere, w1.nSphere) &&
             memcmp(w1.textPool, w2.textPool, w1.textPoolLen) == 0);

    /* 6. coste: frame completo de 680 prims en presupuesto (0.3 ms) */
    float mI[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    float b[3] = {1, 1, 1};
    const int N = 2000;
    double t0 = now_ms();
    for (int i = 0; i < N; i++) {
        GD_Begin(&d);
        for (int k = 0; k < 500; k++) GD_Line(&d, p0, p1, 1u);
        for (int k = 0; k < 100; k++) GD_AABB(&d, MIN, MAX, 2u);
        for (int k = 0; k < 50; k++) GD_OBB(&d, foco, b, mI, 3u);
        for (int k = 0; k < 10; k++) GD_Sphere(&d, foco, 1.f, 4u);
        for (int k = 0; k < 20; k++) GD_Text(&d, foco, "coste", 5u);
        GD_End(&d);
    }
    double frameMs = (now_ms() - t0) / N;
    printf("presupuesto: frame de 680 prims = %.5f ms (<= 0.30)\n", frameMs);
    phase("6. frame de 680 prims en presupuesto (0.3 ms)", frameMs <= 0.30);

    printf("== %d/%d fases DEMO_OK ==\n", g_phases_ok, g_phases_total);
    return g_phases_ok == g_phases_total ? 0 : 1;
}
