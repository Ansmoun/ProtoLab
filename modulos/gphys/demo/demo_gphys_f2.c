/* demo_gphys_f2.c — demo de aceptación F2 (MANIFIESTO-PARIDAD):
 * "Raycasts/shapecasts: disparo acierta objetivo por celda".
 * Un muro de celdas estáticas (1 por celda) con un HUECO: el disparo
 * que pasa por el hueco ACIERTA el objetivo detrás; los disparos por
 * las celdas del muro golpean LA CELDA (id, punto y normal correctos);
 * un disparo al cielo no acierta nada. Frame ×2 idéntico byte a byte. */
#include "gphys.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (línea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

#define FILAS 8
#define CELDA 4.0f

static GPWorld* mundo(void) {
    GPConfig cfg = {0};
    cfg.gravityY = 0.0f; /* escena estática: la gravedad no interviene */
    GPWorld* w = GP_WorldNew(&cfg);

    /* muro en x=20: una caja estática POR CELDA, hueco en la fila 3 */
    for (int f = 0; f < FILAS; f++) {
        if (f == 3) continue;                    /* el hueco */
        GPBodyDesc d = {0};
        d.shape = GP_SHAPE_BOX;
        d.type = GP_STATIC;
        d.x = 20.0f;
        d.y = (float)f * CELDA;
        d.hx = CELDA * 0.5f;
        d.hy = CELDA * 0.5f;
        GP_AddBody(w, &d);
    }

    /* objetivo detrás del muro, alineado con el hueco (fila 3) */
    GPBodyDesc t = {0};
    t.shape = GP_SHAPE_BOX;
    t.type = GP_STATIC;
    t.x = 28.0f;
    t.y = 3.0f * CELDA;
    t.hx = 1.0f;
    t.hy = 1.0f;
    GP_AddBody(w, &t);
    return w;
}

int main(void) {
    printf("== gphys F2: disparo acierta objetivo por celda ==\n");
    GPWorld* w = mundo();
    GPHit h;

    /* ids 1-based: celdas del muro 1..7 (hueco en f=3), objetivo 8 */
    uint32_t objetivo = GP_BodyCount(w);
    CHECK(objetivo == FILAS, "muro de 7 celdas + objetivo");

    /* 1. disparo por el hueco: ACIERTA el objetivo (cruzando la celda) */
    uint32_t id = GP_Raycast(w, 0.0f, 3.0f * CELDA, 1.0f, 0.0f, 100.0f, &h);
    CHECK(id == objetivo, "disparo por el hueco acierta el objetivo");
    CHECK(fabsf(h.x - 27.0f) < 0.001f, "impacto en la cara izquierda del objetivo");
    CHECK(fabsf(h.dist - 27.0f) < 0.001f, "distancia recorrida = 27");
    CHECK(h.nx < 0.0f && fabsf(h.ny) < 0.001f, "normal hacia el tirador");

    /* 2. disparo a una CELDA del muro: golpea la celda, no el objetivo */
    id = GP_Raycast(w, 0.0f, 0.0f, 1.0f, 0.0f, 100.0f, &h);
    CHECK(id == 1, "disparo a la celda 0 golpea la celda 0 (id 1)");
    CHECK(fabsf(h.x - 18.0f) < 0.001f, "impacto en la cara del muro (x=18)");
    CHECK(fabsf(h.dist - 18.0f) < 0.001f, "el muro para el disparo");
    id = GP_Raycast(w, 0.0f, 7.0f * CELDA, 1.0f, 0.0f, 100.0f, &h);
    CHECK(id == 7, "disparo a la última celda golpea esa celda (id 7)");

    /* 3. disparo centrado en la celda vecina al hueco: golpea esa celda
     * (los ids se compactan: la celda f=4 es el id 4) */
    id = GP_Raycast(w, 0.0f, 4.0f * CELDA, 1.0f, 0.0f, 100.0f, &h);
    CHECK(id == 4, "celda sobre el hueco golpeada (id 4)");

    /* 4. al cielo: nada */
    id = GP_Raycast(w, 0.0f, -50.0f, 1.0f, 0.0f, 100.0f, &h);
    CHECK(id == 0, "disparo fuera de la escena no acierta");

    /* 5. determinismo: la misma escena reconstruida responde IGUAL */
    GPWorld* w2 = mundo();
    GPHit h2;
    int igual = 1;
    for (int f = 0; f < FILAS; f++) {
        float oy = (float)f * CELDA;
        uint32_t a = GP_Raycast(w, 0.0f, oy, 1.0f, 0.0f, 100.0f, &h);
        uint32_t b = GP_Raycast(w2, 0.0f, oy, 1.0f, 0.0f, 100.0f, &h2);
        if (a != b || memcmp(&h, &h2, sizeof h) != 0) igual = 0;
    }
    CHECK(igual, "traza de disparos ×2 idéntica byte a byte");
    GP_WorldFree(w2);
    GP_WorldFree(w);

    printf(g_fail == 0 ? "checks=%d fallos=0\nDEMO_OK\n"
                       : "checks=%d fallos=%d\nDEMO_FALLA\n", g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}
