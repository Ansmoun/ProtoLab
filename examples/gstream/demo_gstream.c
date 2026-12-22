/* gstream — demo del módulo 6 (sin ventana: el director decide, no dibuja;
 * la capa raylib consume las listas que este módulo entrega).
 *
 * Fases:
 *   1. frustum: delante se representa, detrás NO existe
 *   2. presupuesto: el tick carga N y punto (sin tirones)
 *   3. histéresis: ni un tick de thrashing en la frontera
 *   4. LOD: escalones por distancia, umbrales declarados
 *   5. streaming: un paseo por el mundo carga y descarga solo lo justo
 *   6. instancing: el conteo viaja con la sección
 *   7. determinismo: dos directores gemelos = mismas listas
 *   8. coste: 512 secciones dentro del presupuesto
 *
 * make demo && build/demo_gstream
 */
#define _POSIX_C_SOURCE 199309L

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gstream.h"

static int g_ok, g_total;

static void phase(const char* name, bool cond) {
    g_total++;
    printf("%s  %s\n", cond ? "PASS" : "FAIL", name);
    if (cond) g_ok++;
}

static GSTCamera cam(float px, float py, float pz, float fx, float fy,
                     float fz) {
    GSTCamera c = {0};
    c.px = px;
    c.py = py;
    c.pz = pz;
    c.fx = fx;
    c.fy = fy;
    c.fz = fz;
    return c;
}

static GSTSectionDesc seccion(float cx, float cy, float cz, float hx,
                              uint32_t lods) {
    GSTSectionDesc d = {0};
    d.minx = cx - hx;
    d.maxx = cx + hx;
    d.miny = cy - hx;
    d.maxy = cy + hx;
    d.minz = cz - hx;
    d.maxz = cz + hx;
    d.lodCount = lods;
    if (lods >= 2) d.lods[0] = 30;
    if (lods >= 3) d.lods[1] = 60;
    if (lods >= 4) d.lods[2] = 90;
    d.instances = 1;
    return d;
}

int main(void) {
    printf("== %s — demo ==\n\n", GSTREAM_VERSION);

    /* ---- 1. frustum -------------------------------------------------------- */
    GSTWorld* w = GST_New(NULL);
    GSTSectionDesc d = seccion(50, 0, 0, 5, 3);
    GSTSection* front = GST_AddSection(w, &d);
    d = seccion(-50, 0, 0, 5, 1);
    GSTSection* backward = GST_AddSection(w, &d);
    GSTCamera c = cam(0, 0, 0, 1, 0, 0);
    GST_Tick(w, &c); /* tick 1: encola y carga (la carga cierra el tick) */
    GST_Tick(w, &c); /* tick 2: ya cargadas -> visibilidad */
    bool ok = GST_VisibleCount(w) == 1 && GST_VisibleAt(w, 0) == front &&
              !backward->visible;
    printf("     (cámara a +X: %u sección visible de %u cargadas)\n",
           GST_VisibleCount(w), GST_LoadedCount(w));
    phase("1. frustum: lo que está detrás de la cámara NO se representa", ok);
    GST_Free(w);

    /* ---- 2. presupuesto ------------------------------------------------------ */
    GSTConfig cfg = {0};
    cfg.loadBudget = 1;
    cfg.loadDist = 100;
    cfg.unloadDist = 100;
    w = GST_New(&cfg);
    for (int i = 0; i < 6; i++) {
        d = seccion(10.0f * i, 0, 0, 2, 1);
        GST_AddSection(w, &d);
    }
    c = cam(0, 0, 0, 1, 0, 0);
    GST_Tick(w, &c);
    ok = GST_JustLoadedCount(w) == 1 && GST_LoadedCount(w) == 1;
    GST_Tick(w, &c);
    ok = ok && GST_LoadedCount(w) == 2;
    printf("     (presupuesto 1/tick: 2 ticks = %u cargadas, sin tirón)\n",
           GST_LoadedCount(w));
    phase("2. presupuesto: el director carga N secciones por tick y punto",
         ok);
    GST_Free(w);

    /* ---- 3. histéresis ---------------------------------------------------------- */
    cfg.loadBudget = 4;
    cfg.loadDist = 50;
    cfg.unloadDist = 80;
    w = GST_New(&cfg);
    d = seccion(40, 0, 0, 2, 1);
    GSTSection* s = GST_AddSection(w, &d);
    c = cam(0, 0, 0, 1, 0, 0);
    GST_Tick(w, &c);
    GSTCamera c2 = cam(-20, 0, 0, 1, 0, 0); /* distancia 60: zona gris */
    for (int i = 0; i < 10; i++) GST_Tick(w, &c2);
    ok = s->loaded && GST_JustUnloadedCount(w) == 0;
    GSTCamera c3 = cam(-60, 0, 0, 1, 0, 0); /* distancia 100: fuera */
    GST_Tick(w, &c3);
    ok = ok && !s->loaded && GST_JustUnloadedCount(w) == 1;
    printf("     (zona gris 50-80: cargada; a 100: descargada 1 vez)\n");
    phase("3. histéresis: entrar y salir de la frontera NO thrashea", ok);
    GST_Free(w);

    /* ---- 4. LOD --------------------------------------------------------------------- */
    w = GST_New(NULL);
    d = seccion(0, 0, 0, 2, 3);
    s = GST_AddSection(w, &d);
    uint32_t lod10 = 0, lod45 = 0, lod80 = 0;
    c = cam(10, 0, 0, -1, 0, 0);
    GST_Tick(w, &c);
    GST_Tick(w, &c);
    lod10 = s->lod;
    c = cam(45, 0, 0, -1, 0, 0);
    GST_Tick(w, &c);
    GST_Tick(w, &c);
    lod45 = s->lod;
    c = cam(80, 0, 0, -1, 0, 0);
    GST_Tick(w, &c);
    GST_Tick(w, &c);
    lod80 = s->lod;
    ok = lod10 == 0 && lod45 == 1 && lod80 == 2;
    printf("     (a 8 m -> LOD %u, a 43 m -> LOD %u, a 78 m -> LOD %u)\n",
           lod10, lod45, lod80);
    phase("4. LOD: escalones por distancia con umbrales declarados", ok);
    GST_Free(w);

    /* ---- 5. streaming: un paseo ------------------------------------------------------- */
    cfg.loadBudget = 2;
    cfg.loadDist = 80;
    cfg.unloadDist = 100;
    w = GST_New(&cfg);
    for (int i = 0; i < 32; i++) {
        /* filas de Z hasta 170: las lejanas quedan fuera del radio de carga */
        d = seccion(20.0f * (i % 8) - 70, 0, 60.0f * (i / 8) - 10, 8, 2);
        d.instances = (uint32_t)(i % 5) + 1;
        GST_AddSection(w, &d);
    }
    ok = true;
    uint32_t maxCargadas = 0, totalDescargadas = 0;
    for (int f = 0; f < 80; f++) {
        c = cam(-90.0f + f * 2.0f, 0, 0, 1, 0, 0);
        GST_Tick(w, &c);
        if (GST_JustLoadedCount(w) > 2) ok = false; /* presupuesto roto */
        if (GST_LoadedCount(w) > maxCargadas) maxCargadas = GST_LoadedCount(w);
        totalDescargadas += GST_JustUnloadedCount(w);
    }
    ok = ok && maxCargadas < 32 && totalDescargadas > 0;
    printf("     (paseo de 80 ticks: pico %u cargadas de 32, %u descargas)\n",
           maxCargadas, totalDescargadas);
    phase("5. streaming: el paseo carga y descarga solo lo que hace falta",
         ok);
    GST_Free(w);

    /* ---- 6. instancing ------------------------------------------------------------------- */
    w = GST_New(NULL);
    d = seccion(10, 0, 0, 2, 1);
    d.instances = 40; /* 40 copias del mismo recurso */
    GST_AddSection(w, &d);
    c = cam(0, 0, 0, 1, 0, 0);
    GST_Tick(w, &c);
    GST_Tick(w, &c);
    ok = GST_VisibleCount(w) == 1 && GST_VisibleAt(w, 0)->instances == 40;
    printf("     (1 sección visible con %u instancias: 1 draw batcheable)\n",
           GST_VisibleAt(w, 0)->instances);
    phase("6. instancing: el conteo viaja con la sección visible", ok);
    GST_Free(w);

    /* ---- 7. determinismo --------------------------------------------------------------------- */
    GSTWorld* w1 = GST_New(NULL);
    GSTWorld* w2 = GST_New(NULL);
    for (int i = 0; i < 32; i++) {
        d = seccion(20.0f * (i % 8) - 70, 0, 20.0f * (i / 8) - 10, 8,
                    1 + i % 3);
        d.instances = (uint32_t)(i + 1);
        GST_AddSection(w1, &d);
        GST_AddSection(w2, &d);
    }
    ok = true;
    for (int f = 0; f < 60; f++) {
        c = cam(-80.0f + f * 2.0f, 0, 0, 1, 0, 0);
        GST_Tick(w1, &c);
        GST_Tick(w2, &c);
        if (GST_VisibleCount(w1) != GST_VisibleCount(w2)) ok = false;
        for (uint32_t i = 0; i < GST_VisibleCount(w1); i++) {
            const GSTSection* a = GST_VisibleAt(w1, i);
            const GSTSection* b = GST_VisibleAt(w2, i);
            if (a->id != b->id || a->lod != b->lod) ok = false;
        }
    }
    printf("     (60 ticks en dos directores gemelos: listas idénticas)\n");
    phase("7. determinismo: misma cámara = mismas listas (contrato gnet)", ok);
    GST_Free(w1);
    GST_Free(w2);

    /* ---- 8. coste ------------------------------------------------------------------------------- */
    w = GST_New(NULL);
    for (int i = 0; i < 512; i++) {
        d = seccion(30.0f * (i % 16) - 240, 0, 30.0f * (i / 16) - 240, 10,
                    1 + i % 4);
        GST_AddSection(w, &d);
    }
    const int REPS = 2000;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    double t0 = (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
    for (int i = 0; i < REPS; i++) {
        c = cam((float)(i % 100) - 50, 0, 0, 1, 0, 0);
        GST_Tick(w, &c);
    }
    clock_gettime(CLOCK_MONOTONIC, &ts);
    double ms = (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6 - t0;
    ms /= REPS;
    printf("     (GST_Tick de 512 secciones = %.4f ms; contrato <= 0.05)\n",
           ms);
    phase("8. coste: tick O(secciones) dentro del presupuesto", ms <= 0.05);
    GST_Free(w);

    printf("\n%d/%d fases en verde%s\n", g_ok, g_total,
           g_ok == g_total ? "" : "  <<< HAY FALLOS");
    return g_ok == g_total ? 0 : 1;
}
