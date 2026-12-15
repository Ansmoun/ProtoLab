/* gstream — ORÁCULO del módulo 6. Nada entra a main sin esta suite en verde. */
#define _POSIX_C_SOURCE 199309L

#include "gstream.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define CHECK(cond)                                                       \
    do {                                                                  \
        g_total++;                                                        \
        if (!(cond)) {                                                    \
            g_fallan++;                                                   \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);        \
        }                                                                 \
    } while (0)

static int g_total, g_fallan;

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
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

/* ---------------- 1. ciclo --------------------------------------------------- */

static void test_ciclo(void) {
    GSTWorld* w = GST_New(NULL);
    CHECK(w != NULL);
    CHECK(GST_AddSection(w, NULL) == NULL);
    GSTSectionDesc d = seccion(0, 0, 0, 5, 1);
    d.minx = d.maxx; /* AABB vacío: inválido */
    CHECK(GST_AddSection(w, &d) == NULL);
    d = seccion(0, 0, 0, 5, 1);
    GSTSection* s = GST_AddSection(w, &d);
    CHECK(s && s->id != 0);
    CHECK(GST_SectionCount(w) == 1);
    GST_RemoveSection(w, s);
    CHECK(GST_SectionCount(w) == 0);
    GST_Free(w);
    GST_Free(NULL);
}

/* ---------------- 2. frustum: delante visible, detrás no ---------------------- */

static void test_frustum(void) {
    GSTWorld* w = GST_New(NULL);
    GSTSectionDesc d = seccion(50, 0, 0, 5, 1);
    GSTSection* frente = GST_AddSection(w, &d);
    d = seccion(-50, 0, 0, 5, 1);
    GSTSection* atras = GST_AddSection(w, &d);
    GSTCamera c = cam(0, 0, 0, 1, 0, 0); /* mirando a +X */
    GST_Tick(w, &c);
    /* presupuesto 2: el primer tick encola Y carga ambas (a 50 < 80) */
    CHECK(GST_LoadedCount(w) == 2);
    GST_Tick(w, &c);
    CHECK(GST_LoadedCount(w) == 2);
    CHECK(GST_VisibleCount(w) == 1);
    CHECK(GST_VisibleAt(w, 0) == frente);
    CHECK(frente->visible && !atras->visible);
    /* girar la cámara 180°: la visibilidad se invierte, la carga NO cambia */
    GSTCamera c2 = cam(0, 0, 0, -1, 0, 0);
    GST_Tick(w, &c2);
    CHECK(GST_VisibleCount(w) == 1);
    CHECK(GST_VisibleAt(w, 0) == atras);
    /* fuera del far: a 600, no se carga */
    d = seccion(600, 0, 0, 5, 1);
    GSTSection* lejos = GST_AddSection(w, &d);
    GST_Tick(w, &c);
    CHECK(!lejos->loaded);
    CHECK(GST_VisibleCount(w) == 1); /* sigue solo el frente */
    GST_Free(w);
}

/* ---------------- 3. presupuesto de carga ------------------------------------- */

static void test_presupuesto(void) {
    GSTConfig cfg = {0};
    cfg.loadBudget = 1;
    cfg.loadDist = 100;
    cfg.unloadDist = 100;
    GSTWorld* w = GST_New(&cfg);
    for (int i = 0; i < 6; i++) {
        GSTSectionDesc d = seccion(10.0f * i, 0, 0, 2, 1);
        GST_AddSection(w, &d);
    }
    GSTCamera c = cam(0, 0, 0, 1, 0, 0);
    GST_Tick(w, &c);
    CHECK(GST_JustLoadedCount(w) == 1); /* presupuesto 1: SOLO una */
    CHECK(GST_LoadedCount(w) == 1);
    GST_Tick(w, &c);
    CHECK(GST_LoadedCount(w) == 2);
    GST_Tick(w, &c);
    CHECK(GST_LoadedCount(w) == 3);
    /* las colgadas de la cola siguen sin cargar */
    GSTSection* ultima = GST_SectionAt(w, 5);
    CHECK(!ultima->loaded);
    GST_Free(w);
}

/* ---------------- 4. histéresis: sin thrashing ---------------------------------- */

static void test_histeresis(void) {
    GSTConfig cfg = {0};
    cfg.loadDist = 50;
    cfg.unloadDist = 80;
    GSTWorld* w = GST_New(&cfg);
    GSTSectionDesc d = seccion(40, 0, 0, 2, 1);
    GSTSection* s = GST_AddSection(w, &d);
    GSTCamera c = cam(0, 0, 0, 1, 0, 0);
    GST_Tick(w, &c);
    GST_Tick(w, &c);
    CHECK(s->loaded);
    /* la cámara se aleja a distancia 60 (x=-20): más allá del loadDist (50),
     * DENTRO del unloadDist (80) */
    GSTCamera c2 = cam(-20, 0, 0, 1, 0, 0);
    for (int i = 0; i < 10; i++) GST_Tick(w, &c2);
    CHECK(s->loaded); /* la histéresis la MANTIENE cargada */
    /* a 100 (x=-60): fuera del unloadDist -> descarga y NO vuelve */
    GSTCamera c3 = cam(-60, 0, 0, 1, 0, 0);
    GST_Tick(w, &c3);
    CHECK(GST_JustUnloadedCount(w) == 1);
    CHECK(!s->loaded);
    CHECK(GST_JustLoadedCount(w) == 0);
    GST_Free(w);
}

/* ---------------- 5. LOD por distancia -------------------------------------------- */

static void test_lod(void) {
    GSTWorld* w = GST_New(NULL);
    GSTSectionDesc d = seccion(0, 0, 0, 2, 3); /* lods a 30 y 60 */
    GSTSection* s = GST_AddSection(w, &d);
    GSTCamera c1 = cam(10, 0, 0, -1, 0, 0); /* a ~8: LOD 0 */
    GST_Tick(w, &c1);
    GST_Tick(w, &c1);
    CHECK(s->visible && s->lod == 0);
    GSTCamera c2 = cam(45, 0, 0, -1, 0, 0); /* a ~43: LOD 1 */
    GST_Tick(w, &c2);
    GST_Tick(w, &c2);
    CHECK(s->visible && s->lod == 1);
    GSTCamera c3 = cam(80, 0, 0, -1, 0, 0); /* a ~78: LOD 2 */
    GST_Tick(w, &c3);
    GST_Tick(w, &c3);
    CHECK(s->visible && s->lod == 2);
    /* sección de UN escalón: siempre LOD 0 */
    GSTSectionDesc d2 = seccion(0, 0, 0, 2, 1);
    GSTSection* s2 = GST_AddSection(w, &d2);
    GST_Tick(w, &c1);
    GST_Tick(w, &c1);
    CHECK(s2->visible && s2->lod == 0);
    GST_Free(w);
}

/* ---------------- 6. determinismo --------------------------------------------------- */

static void test_determinismo(void) {
    GSTWorld* w1 = GST_New(NULL);
    GSTWorld* w2 = GST_New(NULL);
    for (int i = 0; i < 32; i++) {
        GSTSectionDesc d = seccion(20.0f * (i % 8) - 70, 0,
                                   20.0f * (i / 8) - 40, 8, 1 + i % 3);
        d.instances = (uint32_t)(i + 1);
        GST_AddSection(w1, &d);
        GST_AddSection(w2, &d);
    }
    for (int f = 0; f < 60; f++) {
        float x = -80.0f + f * 2.0f;
        GSTCamera c = cam(x, 5, 0, 1, 0, 0);
        GST_Tick(w1, &c);
        GST_Tick(w2, &c);
        CHECK(GST_VisibleCount(w1) == GST_VisibleCount(w2));
        for (uint32_t i = 0; i < GST_VisibleCount(w1); i++) {
            const GSTSection* a = GST_VisibleAt(w1, i);
            const GSTSection* b = GST_VisibleAt(w2, i);
            CHECK(a->id == b->id && a->lod == b->lod);
        }
        CHECK(GST_LoadedCount(w1) == GST_LoadedCount(w2));
    }
    GST_Free(w1);
    GST_Free(w2);
}

/* ---------------- 7. instancias y remove --------------------------------------------- */

static void test_instancias_remove(void) {
    GSTWorld* w = GST_New(NULL);
    GSTSectionDesc d = seccion(10, 0, 0, 2, 1);
    d.instances = 7;
    GSTSection* s = GST_AddSection(w, &d);
    CHECK(s->instances == 7);
    GSTCamera c = cam(0, 0, 0, 1, 0, 0);
    GST_Tick(w, &c);
    GST_Tick(w, &c);
    CHECK(GST_VisibleCount(w) == 1);
    CHECK(GST_VisibleAt(w, 0)->instances == 7);
    GST_RemoveSection(w, s);
    CHECK(GST_VisibleCount(w) == 0); /* resultados invalidados honestamente */
    GST_Free(w);
}

/* ---------------- 7b. consultas de secciones ------------------------------ */

static void test_consultas(void) {
    GSTWorld* w = GST_New(NULL);
    GSTSectionDesc cerca = seccion(5, 0, 0, 3, 1);
    GSTSectionDesc lejos = seccion(90, 0, 0, 3, 1);
    GSTSection* sc = GST_AddSection(w, &cerca);
    GST_AddSection(w, &lejos);
    GSTCamera c = cam(0, 0, 0, 1, 0, 0);
    GST_Tick(w, &c); /* cerca carga (radio 80), lejos queda fuera */
    CHECK(GST_JustLoadedCount(w) == 1);
    CHECK(GST_JustLoadedAt(w, 0) == sc);
    CHECK(GST_JustUnloadedCount(w) == 0);
    float dCerca = GST_SectionDist(w, sc); /* cámara en 0, AABB desde x=2 */
    CHECK(dCerca > 1.5f && dCerca < 2.5f);
    /* fuera de radio: descarga con histéresis (lista = SOLO este tick) */
    GSTCamera lejosCam = cam(200, 0, 0, 1, 0, 0);
    GST_Tick(w, &lejosCam);
    CHECK(GST_JustUnloadedCount(w) == 1);
    CHECK(GST_SectionDist(w, GST_SectionAt(w, 0)) > 90.0f);
    GST_Tick(w, &lejosCam);
    CHECK(GST_JustUnloadedCount(w) == 0); /* ya no hay novedad */
    GST_Free(w);
}

/* ---------------- 8. presupuesto de coste ---------------------------------------------- */

static void test_coste(void) {
    GSTWorld* w = GST_New(NULL);
    for (int i = 0; i < 512; i++) {
        GSTSectionDesc d =
            seccion(30.0f * (i % 16) - 240, 0, 30.0f * (i / 16) - 240, 10,
                    1 + i % 4);
        GST_AddSection(w, &d);
    }
    const int REPS = 2000;
    double t0 = now_ms();
    for (int i = 0; i < REPS; i++) {
        GSTCamera c = cam((float)(i % 100) - 50, 0, 0, 1, 0, 0);
        GST_Tick(w, &c);
    }
    double ms = (now_ms() - t0) / REPS;
    printf("     (GST_Tick de 512 secciones = %.4f ms; contrato <= 0.05)\n",
           ms);
    CHECK(ms <= 0.05);
    GST_Free(w);
}

int main(void) {
    printf("== %s — oráculo ==\n\n", GSTREAM_VERSION);
    test_ciclo();
    test_frustum();
    test_presupuesto();
    test_histeresis();
    test_lod();
    test_determinismo();
    test_instancias_remove();
    test_consultas();
    test_coste();
    printf("\ngstream oráculo: %d pasan, %d fallan\n", g_total - g_fallan,
           g_fallan);
    return g_fallan ? 1 : 0;
}
