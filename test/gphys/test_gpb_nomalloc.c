/* test_gpb_nomalloc.c — medición honesta de asignaciones del vendor Box2D
 * durante GPB_Step (gancho --wrap). El contrato del módulo: el código
 * PROPIO no hace malloc por frame; aquí se mide también el vendor. */
#include "gphys_box2d.h"

#include <stdio.h>
#include <stdlib.h>

extern void* __real_malloc(size_t);
extern void __real_free(void*);

static long g_allocs = 0;
static int g_counting = 0;

void* __wrap_malloc(size_t n) {
    if (g_counting) g_allocs++;
    return __real_malloc(n);
}
void __wrap_free(void* p) { __real_free(p); }

int main(void) {
    printf("== gphys/Box2D: mallocs por frame del vendor (medido) ==\n");
    GPB_World* w = GPB_Create(-10.0f);
    int plano = GPB_Plane(w, 0.0f);
    int caja = GPB_Box(w, 0.0f, 5.0f, 0.5f, 0.5f, 1.0f);
    if (plano < 0 || caja < 0) { printf("FALLO: cuerpos\n"); return 1; }

    const float dt = 1.0f / 60.0f;
    /* bootstrap: frame 1 (puede asignar: aprovisiona arenas) */
    g_counting = 1; g_allocs = 0;
    GPB_Step(w, dt);
    long bootstrap = g_allocs;

    /* régimen: 300 frames; medir allocations totales */
    g_allocs = 0;
    for (int f = 0; f < 300; f++) GPB_Step(w, dt);
    long regimen = g_allocs;
    g_counting = 0;

    printf("bootstrap: %ld allocs; régimen 300 frames: %ld allocs (%.4g/frame)\n",
           bootstrap, regimen, (double)regimen / 300.0);
    printf(regimen == 0 ? "NOMALLOC_OK: cero asignaciones por frame\n"
                        : "NOMALLOC_MEDIDO: el vendor asigna (ver ESTADO)\n");
    GPB_Destroy(w);
    return 0;
}
