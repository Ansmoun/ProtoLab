/* demo_gstream_f0 — demo HEADLESS de las features F0 (determinista).
 *
 * Corre en cualquier sandbox (sin raylib): guion de ticks con cámara que
 * avanza y MUESTRA las tres features del pase F0 con números exactos:
 *   1. prioridad por distancia: la cola se REORDENA cada tick (2 clases:
 *      real > precarga; desempate por índice)
 *   2. presupuesto de IO por coste: el tick raciona (loadCost/ioBudget,
 *      anti-hambre) y GST_IoLeft reporta lo que queda
 *   3. precarga predictiva: banda (loadDist, preloadDist] con sesgo por
 *      velocidad — lo que está EN la dirección de marcha se adelanta
 *
 *   make f0demo && ./build/demo_gstream_f0        (8 fases, EXIT 0/1)
 *
 * La demo visual (raylib) de v0.2 sigue en ../../examples/gstream/demo_visual.c (make glshot).
 */
#include <stdio.h>
#include <string.h>

#include "gstream.h"

static int g_ok, g_total;

static void phase(const char* name, bool ok, const char* detalle) {
    g_total++;
    printf("%s  %s  (%s)\n", ok ? "PASS" : "FAIL", name, detalle);
    if (ok) g_ok++;
}

static GSTSection* mk(GSTWorld* w, float z, uint32_t cost) {
    GSTSectionDesc d = {0};
    d.minx = d.miny = -5;
    d.maxx = d.maxy = 5;
    d.minz = z - 5;
    d.maxz = z + 5;
    d.loadCost = cost;
    return GST_AddSection(w, &d);
}

static GSTCamera cam_at(float z) {
    GSTCamera c = {0};
    c.px = 0;
    c.py = 0;
    c.pz = z;
    c.fx = 0;
    c.fy = 0;
    c.fz = 1;
    return c;
}

static void tick0(GSTWorld* w) {
    GSTCamera c = cam_at(0);
    GST_Tick(w, &c);
}

int main(void) {
    printf("== gstream F0: prioridad · presupuesto de IO · precarga ==\n\n");

    /* --- 1. prioridad por distancia: la cercana carga primero -------- */
    {
        GSTConfig cfg = {0};
        cfg.loadBudget = 1;
        GSTWorld* w = GST_New(&cfg);
        GSTSection* far_pos = mk(w, 50, 0);  /* dist 45, añadido PRIMERO */
        GSTSection* near = mk(w, 30, 0);  /* dist 25 */
        tick0(w);
        char d[128];
        snprintf(d, sizeof d, "FIFO cargaría 'lejos' (entró antes); "
                              "cargó id %u (dist 25)", near->id);
        phase("la cola se REORDENA: la cercana carga primero", near->loaded,
             d);
        snprintf(d, sizeof d, "cola: [id %u] (dist 45)", far_pos->id);
        phase("la lejana espera en cola, no se pierde",
             far_pos->queued && GST_QueueCount(w) == 1, d);
        tick0(w);
        phase("la lejana carga al tick siguiente", far_pos->loaded, "budget 1");
        GST_Free(w);
    }

    /* --- 2. clase real antes que precarga ---------------------------- */
    {
        GSTConfig cfg = {0};
        cfg.loadBudget = 1;
        cfg.preloadDist = 120;
        GSTWorld* w = GST_New(&cfg);
        GSTSection* pre = mk(w, 110, 0); /* dist 105: banda (80,120] */
        GSTSection* real = mk(w, 80, 0); /* dist 75: banda real */
        tick0(w);
        phase("la banda REAL manda: carga antes que la precarga (que entró "
             "antes)",
             real->loaded && pre->queued, "clase 0 > clase 1");
        GST_Free(w);
    }

    /* --- 3. presupuesto de IO raciona -------------------------------- */
    {
        GSTConfig cfg = {0};
        cfg.loadBudget = 10;
        cfg.ioBudget = 5;
        GSTWorld* w = GST_New(&cfg);
        GSTSection* a = mk(w, 25, 3); /* coste 3 */
        GSTSection* b = mk(w, 35, 3);
        GSTSection* c = mk(w, 45, 3);
        tick0(w);
        char d[128];
        snprintf(d, sizeof d, "ioBudget 5: 'a'(3) carga, 'b'(3) no cabe "
                              "(restan 2) y VUELVE a la cola");
        phase("el tick RACIONA por coste", a->loaded && !b->loaded &&
                                             b->queued, d);
        snprintf(d, sizeof d, "GST_IoLeft = %u", GST_IoLeft(w));
        phase("GST_IoLeft reporta lo que queda del tick",
             GST_IoLeft(w) == 2, d);
        tick0(w);
        tick0(w);
        snprintf(d, sizeof d, "a, b, c cargadas en ticks 1/2/3");
        phase("lo racionado carga con el presupuesto fresco del tick "
             "siguiente",
             b->loaded && c->loaded, d);
        GST_Free(w);
    }

    /* --- 4. anti-hambre ---------------------------------------------- */
    {
        GSTConfig cfg = {0};
        cfg.ioBudget = 2;
        GSTWorld* w = GST_New(&cfg);
        GSTSection* face = mk(w, 25, 5); /* coste 5 > presupuesto 2 */
        tick0(w);
        phase("anti-hambre: coste > presupuesto carga igual si NADA cargó "
             "este tick (overshoot ≤ 1 coste)",
             face->loaded && GST_IoLeft(w) == 0, "ioBudget 2, coste 5");
        GST_Free(w);
    }

    /* --- 5. precarga predictiva con sesgo ---------------------------- */
    {
        GSTConfig cfg = {0};
        cfg.loadBudget = 1;
        cfg.loadDist = 40;
        cfg.preloadDist = 120;
        GSTWorld* w = GST_New(&cfg);
        GSTSection* behind = mk(w, -90, 0); /* dist 85, detrás, idx menor */
        GSTSection* adelante = mk(w, 90, 0); /* dist 85, en la marcha */
        tick0(w); /* cámara quieta: v=0 → desempate por índice */
        phase("sin movimiento: desempate por índice (la de detrás carga)",
             behind->loaded && !adelante->loaded, "v=0, dist 85 = 85");
        { GSTCamera c = cam_at(10); GST_Tick(w, &c); } /* avanza +Z */
        phase("sesgo por velocidad: la sección EN la dirección de marcha se "
             "adelanta",
             adelante->loaded,
             "key(adelante)=75*0.75=56.25 < key(detrás)=95");
        GST_Free(w);
    }

    /* --- 6. histéresis de precarga ----------------------------------- */
    {
        GSTConfig cfg = {0};
        cfg.loadDist = 40;
        cfg.preloadDist = 120;
        GSTWorld* w = GST_New(&cfg);
        GSTSection* far_pos = mk(w, 150, 0); /* dist 145 > banda */
        tick0(w);
        phase("fuera de la banda de precarga: ni se encola",
             !far_pos->queued && !far_pos->loaded, "dist 145 > preloadDist 120");
        GST_Free(w);
    }

    /* --- 7. determinismo ×2 ------------------------------------------- */
    {
        GSTConfig cfg = {0};
        cfg.loadBudget = 2;
        cfg.ioBudget = 6;
        cfg.preloadDist = 110;
        char r1[8192] = "", r2[8192] = "";
        for (int run = 0; run < 2; run++) {
            GSTWorld* w = GST_New(&cfg);
            for (int k = 0; k < 12; k++) mk(w, (float)k * 12 - 20, (k % 3) + 1);
            char* out = run ? r2 : r1;
            size_t n = 0;
            for (int t = 1; t <= 30; t++) {
                float z = (float)(t - 1) * 3.0f;
                GSTCamera c = cam_at(z);
                GST_Tick(w, &c);
                n += (size_t)snprintf(out + n, sizeof r1 - n, "t%02d L:", t);
                for (uint32_t k = 0; k < GST_JustLoadedCount(w); k++)
                    n += (size_t)snprintf(out + n, sizeof r1 - n, "%u,",
                                          GST_JustLoadedAt(w, k)->id);
                n += (size_t)snprintf(out + n, sizeof r1 - n, " Q:");
                for (uint32_t k = 0; k < GST_QueueCount(w); k++)
                    n += (size_t)snprintf(out + n, sizeof r1 - n, "%u,",
                                          GST_QueueAt(w, k)->id);
                n += (size_t)snprintf(out + n, sizeof r1 - n, " IO:%u\n",
                                      GST_IoLeft(w));
            }
            GST_Free(w);
        }
        phase("determinismo ×2: misma cámara = misma cola y mismas cargas",
             strcmp(r1, r2) == 0, "run de 30 ticks byte a byte");
    }

    /* --- 8. la suite v0.2 sigue: frustum/LOD intactos ----------------- */
    {
        GSTConfig cfg = {0};
        GSTWorld* w = GST_New(&cfg);
        GSTSection* s = mk(w, 30, 0);
        GSTCamera c = cam_at(0);
        c.fx = 0; c.fy = 0; c.fz = 1;
        GST_Tick(w, &c);
        GST_Tick(w, &c); /* la recién cargada se ve al tick siguiente */
        char d[128];
        snprintf(d, sizeof d, "visible=%d lod=%u (delante del frustum)",
                 (int)s->visible, s->lod);
        phase("regresión: frustum y LOD de v0.2 intactos",
             s->visible && s->lod == 0, d);
        GST_Free(w);
    }

    printf("\ngstream F0 demo: %d/%d fases  EXIT %d\n", g_ok, g_total,
           g_ok == g_total ? 0 : 1);
    return g_ok == g_total ? 0 : 1;
}
