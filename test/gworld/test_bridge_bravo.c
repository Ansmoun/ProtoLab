#define _POSIX_C_SOURCE 200809L
/* B18 — PUENTE BRAVO: gtime(22) + gloc(23) + gtiles(24) + gpack(25) +
 * gjob(26) + gworld(27) + gassets(28) en UN frame determinista.
 *
 * Escenario: entidades (gworld) se mueven por un mapa de tiles (gtiles)
 * con velocidades servidas desde un asset (gassets) montado desde un
 * paquete GPK1 (gpack); el paso fijo lo marca gtime, la simulación corre
 * como trabajos con prerequisito en gjob, y las etiquetas del frame vienen
 * de gloc. Toda la salida de un escenario se captura en un buffer; el
 * escenario corre DOS veces (con Shutdown/Free de TODOS los módulos entre
 * ambas, lección de ENGINE.md) y los dos buffers se comparan byte a byte.
 * C99 puro, solo APIs públicas.
 */
#include "gtime.h"
#include "gloc.h"
#include "gtiles.h"
#include "gpack.h"
#include "gjob.h"
#include "gworld.h"
#include "gassets.h"
#include "gassets_gpk.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (linea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

#define FRAMES 12
#define N_ENT  3

typedef struct { float x, y, vx, vy; } Pos;

static GTLWorld *g_tl;

typedef struct {
    int moved;      /* entidades que se movieron este paso */
    int bounced;    /* choques contra solido este paso     */
} SimPartial;

typedef struct {
    int moves;      /* acumulado por reduce                */
    int bounces;
    int timerFires; /* disparos del timer de gtime         */
    int reloads;    /* consumos de recarga de gassets      */
    char reloadOrder[64]; /* ids consumidos, en orden      */
    SimPartial sim;
} BridgeCtx;

/* ---------------------------------------------------------------- captura */
typedef struct { char buf[8192]; size_t n; } Cap;

static void cap_put(Cap *c, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int left = (int)(sizeof c->buf - c->n - 1);
    int w = vsnprintf(c->buf + c->n, (size_t)left, fmt, ap);
    va_end(ap);
    if (w > 0 && (size_t)w < (size_t)left) c->n += (size_t)w;
}

/* ------------------------------------------------------------------ gjob */
static void on_timer(GTMWorld *w, uint32_t handle, void *ud)
{
    (void)w; (void)handle;
    ((BridgeCtx *)ud)->timerFires++;
}

static int job_sim(void *user, void *ctx, void **out)
{
    (void)user;
    BridgeCtx *b = (BridgeCtx *)ctx;
    int moved = 0, bounced = 0;
    for (GWEntity e = GW_QueryFirst(0); e; e = GW_QueryNext(0, e)) {
        Pos *p = (Pos *)GW_Get(e, 0);
        if (!p || p->vx == 0.0f) continue;
        GTLRect box = { p->x - 3.0f, p->y - 3.0f, 6.0f, 6.0f };
        uint8_t blk = GTL_MoveBox(g_tl, 0, &box,
                                  p->vx * (float)(1.0 / 60.0), 0.0f,
                                  &p->x, NULL);
        if (blk & GTL_BLOCK_X) {
            p->vx = -p->vx;
            bounced++;
        } else {
            moved++;
        }
    }
    b->sim.moved = moved;
    b->sim.bounced = bounced;
    *out = &b->sim;
    return 0;
}

static int job_report(void *user, void *ctx, void **out)
{
    (void)user;
    BridgeCtx *b = (BridgeCtx *)ctx;
    static SimPartial rep;
    rep = b->sim;
    *out = &rep;
    return 0;
}

static void on_reduce(void *partial, void *user)
{
    BridgeCtx *b = (BridgeCtx *)user;
    SimPartial *p = (SimPartial *)partial;
    if (p) { b->moves += p->moved; b->bounces += p->bounced; }
}

static void on_reload(int id, uint32_t newVersion, void *user)
{
    BridgeCtx *b = (BridgeCtx *)user;
    b->reloads++;
    size_t len = strlen(b->reloadOrder);
    if (len + 12 < sizeof b->reloadOrder)
        snprintf(b->reloadOrder + len, 12, "%d/%u ", id, (unsigned)(newVersion % 1000));
}

/* ---------------------------------------------------- paquete GPK en RAM */
static GPKPack *build_pack(uint8_t *buf, uint32_t cap, uint32_t *packSize)
{
    GPKBuilder *b = GPKB_New();
    if (!b) return NULL;
    const uint8_t speeds[N_ENT] = { 16, 12, 20 };
    int rc = 0;
    rc |= GPKB_Add(b, "tiles.bin", speeds, N_ENT);
    rc |= GPKB_Add(b, "lang.es.txt", "frame.caption=MUNDO\nent.label=ENTIDAD\n", 38);
    *packSize = GPKB_TotalSize(b);
    if (rc != 0 || *packSize > cap) { GPKB_Free(b); return NULL; }
    FILE *f = fmemopen(buf, cap, "wb");
    if (!f || GPKB_Write(b, f) != 0) { if (f) fclose(f); GPKB_Free(b); return NULL; }
    fclose(f);
    GPKB_Free(b);
    return GPK_Mount(buf, *packSize);
}

/* ------------------------------------------------------------- escenario */
static size_t run_scenario(Cap *cap)
{
    BridgeCtx b;
    memset(&b, 0, sizeof b);
    cap->n = 0;

    /* gtime: reloj de pasos fijos + capas */
    GTMConfig tc = { 1.0 / 60.0, 5, 1.0 };
    GTMWorld *tm = GTM_New(&tc);
    CHECK(tm != NULL, "gtime: mundo creado");
    CHECK(GTM_AddLayer(tm, "sim", 1.0) >= 0, "gtime: capa sim");
    CHECK(GTM_AddLayer(tm, "anim", 2.0) >= 0, "gtime: capa anim");

    /* gworld: entidades + componente Pos (tipo 0) */
    GWConfig wc = { 64, 8 };
    CHECK(GW_Init(&wc) == 0, "gworld: init");
    GWCompType posType = { sizeof(Pos), 64, "pos" };
    CHECK(GW_RegisterType(&posType) == 0, "gworld: tipo pos registrado");

    /* gtiles: mapa 16x16, tile de 8px, borde + muro central solidos */
    GTLConfig glc = { 16, 16, 2, 7, 8, 8, 0, 0, 64, 64 };
    GTLWorld *tl = GTL_New(&glc);
    g_tl = tl;
    CHECK(tl != NULL, "gtiles: mapa creado");
    uint16_t tFloor = GTL_AddTile(tl, 0, 0);
    uint16_t tWall  = GTL_AddTile(tl, 1, 0);
    GTL_SetSolid(tl, tWall, true, false);
    GTL_Fill(tl, 0, 0, 0, 15, 15, tFloor, 0);
    GTL_Fill(tl, 0, 0, 0, 15, 0, tWall, 0);
    GTL_Fill(tl, 0, 0, 15, 15, 15, tWall, 0);
    GTL_Fill(tl, 0, 0, 1, 0, 14, tWall, 0);
    GTL_Fill(tl, 0, 15, 1, 15, 14, tWall, 0);
    GTL_Fill(tl, 0, 6, 2, 7, 13, tWall, 0);
    CHECK(GTL_SolidAt(tl, 0, 0, 0) && GTL_SolidAt(tl, 0, 6, 5) &&
          !GTL_SolidAt(tl, 0, 3, 5), "gtiles: solidos donde toca");

    /* gpack: paquete GPK1 en RAM con velocidades y idioma es */
    uint8_t packBuf[4096];
    uint32_t packSize = 0;
    GPKPack *pack = build_pack(packBuf, sizeof packBuf, &packSize);
    CHECK(pack != NULL, "gpack: paquete GPK1 montado");
    CHECK(GPK_Find(pack, "tiles.bin") >= 0, "gpack: entrada tiles presente");

    /* gassets: ids estables + dependencia + import desde el paquete */
    GAConfig ac = { 0, 0 };
    CHECK(GA_Init(&ac) == 0, "gassets: init");
    int idManifest = GA_Id("manifest.txt");
    int idTiles    = GA_Id("tiles.bin");
    int idLang     = GA_Id("lang.es.txt");
    CHECK(idManifest >= 0 && idTiles >= 0 && idLang >= 0, "gassets: ids estables");
    CHECK(GA_Depend(idTiles, idManifest) == 0, "gassets: tiles depende de manifest");
    CHECK(GA_Publish(idManifest, "MANIFEST-V1", 11) == 0, "gassets: manifest v1 publicado");
    CHECK(GA_GPK_RegisterSource(pack) == 0, "gassets: fuente GPK registrada");
    CHECK(GA_GPK_Import(idTiles) == 0, "gassets: tiles importado del paquete");
    CHECK(GA_GPK_Import(idLang) == 0, "gassets: idioma importado del paquete");
    CHECK(GA_GPK_WhereIs(idLang) == 0, "gassets: lang servido por la fuente 0");

    /* gloc: idiomas (es viene del asset publicado, en literal) */
    GLCConfig lc = { 0, 0 };
    GLCWorld *lo = GLC_New(&lc);
    CHECK(lo != NULL, "gloc: mundo creado");
    uint32_t langSize = 0;
    const char *spanish_lang = (const char *)GA_Bytes(idLang, &langSize);
    CHECK(spanish_lang != NULL && langSize > 0, "gassets: bytes del idioma es");
    int spanish_load_result = GLC_LoadLanguage(lo, "es", spanish_lang);
    CHECK(spanish_load_result == 2, "gloc: es cargado desde el asset");
    CHECK(GLC_LoadLanguage(lo, "en", "frame.caption=WORLD\nent.label=ENTITY\n") == 2,
          "gloc: en cargado literal");
    CHECK(GLC_SetLanguage(lo, "es") && GLC_SetFallbackLanguage(lo, "en"),
          "gloc: es activo con fallback en");

    /* gjob: scheduler con prerequisito report<-sim */
    GJConfig jc = { 16, 0 };
    CHECK(GJ_Init(&jc) == 0, "gjob: init");
    GJJob jSim = { "sim", job_sim, NULL, 1, 0 };
    int idSim = GJ_Define(&jSim);
    CHECK(idSim >= 0, "gjob: trabajo sim definido");
    GJJob jRep = { "report", job_report, NULL, 1, (uint32_t)idSim + 1 };
    CHECK(GJ_Define(&jRep) >= 0, "gjob: trabajo report con prereq sim");

    /* entidades: velocidades servidas por el asset */
    const uint8_t *speeds = (const uint8_t *)GA_Bytes(idTiles, &langSize);
    CHECK(speeds != NULL && langSize == N_ENT, "gassets: velocidades desde el asset");
    GWEntity ents[N_ENT];
    for (int i = 0; i < N_ENT; i++) {
        ents[i] = GW_Spawn();
        CHECK(ents[i] != 0, "gworld: entidad spawneada");
        Pos p = { 40.0f + 2.0f * (float)i, 40.0f, (float)speeds[i], 0.0f };
        CHECK(GW_Attach(ents[i], 0, &p) == 0, "gworld: pos adjunta");
    }
    GTM_TimerSetCallback(tm, GTM_TimerStart(tm, 0, 0.05, 2), on_timer, &b);

    /* bucle: gtime marca pasos fijos; cada paso corre los trabajos */
    for (int f = 0; f < FRAMES; f++) {
        GTM_Tick(tm, 1.0 / 30.0);
        uint32_t steps = GTM_StepsThisFrame(tm);
        cap_put(cap, "F%d t=%.4f steps=%u a=%.3f", f, GTM_Time(tm),
                (unsigned)steps, GTM_Alpha(tm));
        for (uint32_t s = 0; s < steps; s++) {
            GJ_FrameBegin();
            b.sim.moved = 0; b.sim.bounced = 0;
            CHECK(GJ_RunAll(&b) == 0, "gjob: frame sin aplazos");
            CHECK(GJ_Reduce(on_reduce, &b, &b) == 0, "gjob: reduce en orden fijo");
        }
        cap_put(cap, " mov=%d bnc=%d", b.moves, b.bounces);
        for (int i = 0; i < N_ENT; i++) {
            Pos *p = (Pos *)GW_Get(ents[i], 0);
            cap_put(cap, " e%d=%.2f,%.0f", i, p ? p->x : -1.0f, p ? p->y : -1.0f);
        }
        cap_put(cap, " %s=%s", GLC_Text(lo, "ent.label"), GLC_Text(lo, "frame.caption"));
        GTLRect view = { 32, 32, 48, 16 };
        GTLQuad quads[64];
        int qn = GTL_Cull(tl, 0, &view, GTM_LayerTime(tm, 1), quads, 64);
        cap_put(cap, " quads=%d", qn);
        cap_put(cap, " ver=%u\n", GA_Version(idTiles));

        /* recarga caliente a mitad: manifest v2 -> sucio transitivo en tiles */
        if (f == 1) {
            CHECK(GA_Publish(idManifest, "MANIFEST-V2", 11) == 0, "gassets: manifest v2");
            CHECK(GA_IsDirty(idTiles), "gassets: sucio transitivo");
            b.reloadOrder[0] = '\0';
            int dr = GA_DrainReloads(on_reload, &b);
            CHECK(dr == GA_OK && b.reloads == 3, "gassets: 3 recargados en orden de id");
        }
    }
    cap_put(cap, " fim t=%.4f fires=%d reloads=%d [%s] live=%u\n",
            GTM_Time(tm), b.timerFires, b.reloads, b.reloadOrder,
            (unsigned)GW_Stats()->live);

    /* apagado COMPLETO en orden inverso de dependencia */
    g_tl = NULL;
    GTL_Free(tl);
    GLC_Free(lo);
    GW_Shutdown();
    GJ_Shutdown();
    GA_GPK_ResetSources();
    GA_Shutdown();
    GPK_Unmount(pack);
    GTM_Free(tm);
    return cap->n;
}

int main(int argc, char **argv)
{
#if defined(__APPLE__)
    printf("1..0 # fmemopen no disponible\n");
    return 0;
#else
    printf("== B18 puente BRAVO: 7 modulos, 1 frame ==\n");
    setvbuf(stdout, NULL, _IONBF, 0);

    Cap a, b2;
    size_t la = run_scenario(&a);
    size_t lb = run_scenario(&b2);
    if (argc > 1 && strcmp(argv[1], "--volcar") == 0) {
        fwrite(a.buf, 1, la, stdout);
        return 0;
    }

    printf("captura A: %zu bytes, captura B: %zu bytes\n", la, lb);
    CHECK(la == lb, "gemelas: misma longitud");
    CHECK(memcmp(a.buf, b2.buf, la) == 0, "gemelas: captura byte a byte");
    if (memcmp(a.buf, b2.buf, la) != 0) {
        printf("--- A ---\n%s--- B ---\n%s", a.buf, b2.buf);
    }
    CHECK(g_fail == 0, "sin fallos internos");
    printf("checks=%d fail=%d\n", g_checks, g_fail);
    printf(la == lb && !memcmp(a.buf, b2.buf, la) && g_fail == 0
               ? "PUENTE BRAVO: OK\n" : "PUENTE BRAVO: FALLO\n");
    return (la == lb && !memcmp(a.buf, b2.buf, la) && g_fail == 0) ? 0 : 1;
#endif
}
