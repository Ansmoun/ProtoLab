/* gassets — oráculo hot-reload: HOST de ficheros con reloj y lectura
 * INYECTADOS (disco en memoria): edición de una "textura" se recarga en
 * vivo, touch sin cambios NO publica, dos ficheros en el mismo tick van
 * en orden de registro, borrado y fallo de lectura no corrompen. */
#include "gassets_host.h"

#include <stdio.h>
#include <string.h>

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (línea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

/* --- disco en memoria: 4 ficheros de contenido fijo + mtime simulado --- */
#define NDISK 4
static const char *disk_name[NDISK] = {
    "build/tex/hero.png", "build/mat/hero.mat",
    "build/tex/hud.png", "build/tex/parallax.png"
};
static const char *disk_v1[NDISK] = { "HERO-PNG-V1", "MAT-V1", "HUD-V1", "PAR-V1" };
static const char *disk_v2[NDISK] = { "HERO-PNG-V2-EDITADO", "MAT-V2", "HUD-V1", "PAR-V1" };
static uint64_t disk_mtime[NDISK] = { 100, 100, 100, 100 };
static int      disk_present[NDISK] = { 1, 1, 1, 1 };
static int      disk_readfail[NDISK] = { 0, 0, 0, 0 };

static int fake_stat(const char *path, uint64_t *mt)
{
    for (int i = 0; i < NDISK; i++)
        if (strcmp(disk_name[i], path) == 0) {
            if (!disk_present[i]) return -1;
            *mt = disk_mtime[i];
            return 0;
        }
    return -1;
}

static int fake_read(const char *path, void *buf, uint32_t cap, uint32_t *sizeOut)
{
    for (int i = 0; i < NDISK; i++)
        if (strcmp(disk_name[i], path) == 0) {
            if (disk_readfail[i]) return -1;
            const char *src = disk_mtime[i] >= 200 ? disk_v2[i] : disk_v1[i];
            size_t n = strlen(src);
            if (n > cap) return -1;
            memcpy(buf, src, n);
            *sizeOut = (uint32_t)n;
            return 0;
        }
    return -1;
}

static void disk_reset(void)
{
    for (int i = 0; i < NDISK; i++) {
        disk_mtime[i] = 100;
        disk_present[i] = 1;
        disk_readfail[i] = 0;
    }
    disk_v2[0] = "HERO-PNG-V2-EDITADO";
    disk_v2[1] = "MAT-V2";
    disk_v2[2] = "HUD-V1";
    disk_v2[3] = "PAR-V1";
}

typedef struct { int log[32]; int n; } DrainLog;

static void r_log(int id, uint32_t ver, void *user)
{
    DrainLog *l = (DrainLog *)user;
    l->log[l->n++] = id * 100 + (int)(ver % 100);
}

int main(void)
{
    printf("== gassets hot-reload oráculo ==\n");

    /* 1. carga inicial: el primer tick ve los ficheros y publica v1 */
    int tex, mat, hud, par;
    {
        GAConfig cfg = { 0, 0 };
        GA_HOST_Config hc = { 0, 0 };
        CHECK(GA_Init(&cfg) == 0, "init pipeline");
        CHECK(GA_HOST_Init(&hc) == 0, "init host");
        GA_HOST_SetStatFn(fake_stat);
        GA_HOST_SetReadFn(fake_read);
        tex = GA_HOST_Watch("build/tex/hero.png");
        mat = GA_HOST_Watch("build/mat/hero.mat");
        hud = GA_HOST_Watch("build/tex/hud.png");
        par = GA_HOST_Watch("build/tex/parallax.png");
        CHECK(tex == 0 && mat == 1 && hud == 2 && par == 3, "ids en orden de registro");
        CHECK(GA_HOST_Watch("build/tex/hero.png") == GA_ERR_ARG, "watch duplicado");
        CHECK(GA_HOST_Watch("") == GA_ERR_ARG, "watch path vacío");
        CHECK(GA_Depend(mat, tex) == GA_OK, "mat depende de tex");
        uint32_t pub = 99;
        CHECK(GA_HOST_Tick(&pub) == GA_OK, "tick inicial");
        CHECK(pub == 4, "4 publicaciones iniciales");
        CHECK(GA_Version(tex) == 1 && GA_Version(mat) == 1, "v1 cargada");
        uint32_t sz = 0;
        const void *b = GA_Bytes(tex, &sz);
        CHECK(b && sz == strlen(disk_v1[0]) && memcmp(b, "HERO-PNG-V1", 11) == 0,
              "bytes v1 servidos");
        GA_DrainReloads(NULL, NULL);    /* la carga inicial se consume */
        CHECK(GA_Stats()->dirtyNow == 0, "limpio tras consumir la carga inicial");
    }

    /* 2. tick sin cambios: cero publicaciones, cero churn */
    {
        uint32_t pub = 99;
        GA_HOST_Tick(&pub);
        CHECK(pub == 0, "tick sin cambios = 0 publishes");
        CHECK(GA_Version(tex) == 1, "versión estable");
        CHECK(GA_Stats()->dirtyNow == 0, "nada sucio");
    }

    /* 3. el editor edita la textura (mtime 100→200, contenido v2): v2 en vivo */
    {
        disk_mtime[0] = 200;
        uint32_t pub = 0;
        GA_HOST_Tick(&pub);
        CHECK(pub == 1, "solo la editada publica");
        CHECK(GA_Version(tex) == 2, "textura v2 en vivo");
        CHECK(GA_IsDirty(tex) == 1, "textura sucia");
        CHECK(GA_IsDirty(mat) == 1, "dependiente sucio (transitivo)");
        CHECK(GA_IsDirty(hud) == 0, "no dependiente limpio");
        uint32_t sz = 0;
        const void *b = GA_Bytes(tex, &sz);
        CHECK(b && memcmp(b, "HERO-PNG-V2-EDITADO", 19) == 0, "bytes nuevos servidos");
        DrainLog l = { { 0 }, 0 };
        GA_DrainReloads(r_log, &l);
        CHECK(l.n == 2 && l.log[0] == tex * 100 + 2 && l.log[1] == mat * 100 + 1,
              "drain en orden de id; el dependiente reporta SU versión (1)");
        CHECK(GA_Reloads(tex) == 2 && GA_Reloads(hud) == 1, "contador de recargas");
    }

    /* 4. touch sin cambios (mtime 200→300, contenido IGUAL): cero publishes */
    {
        disk_mtime[0] = 300;
        uint32_t pub = 99;
        GA_HOST_Tick(&pub);
        CHECK(pub == 0, "touch sin cambios = 0 publishes (sin churn)");
        CHECK(GA_Version(tex) == 2, "versión intacta");
        CHECK(GA_Stats()->dirtyNow == 0, "nada sucio tras touch");
    }

    /* 5. dos ficheros editados en el MISMO tick: orden de registro */
    {
        disk_mtime[0] = 400;                        /* tex: V2→V3 */
        disk_mtime[2] = 400; disk_v2[2] = "HUD-V2"; /* hud: V1→V2 */
        disk_v2[0] = "HERO-PNG-V3";
        uint32_t pub = 0;
        GA_HOST_Tick(&pub);
        CHECK(pub == 2, "dos publicaciones en el mismo tick");
        CHECK(GA_Version(tex) == 3 && GA_Version(hud) == 2, "ambas en v2/v3");
        DrainLog l = { { 0 }, 0 };
        GA_HOST_Tick(&pub);
        CHECK(pub == 0, "el mismo tick repetido no republish");
        GA_DrainReloads(r_log, &l);
        CHECK(l.n == 3 && l.log[0] == tex * 100 + 3 && l.log[1] == mat * 100 + 1
              && l.log[2] == hud * 100 + 2, "orden de id determinista");
    }

    /* 6. fichero borrado: sin crash, error contado, estado intacto; al volver, recarga */
    {
        disk_present[3] = 0;
        uint32_t pub = 99;
        GA_HOST_Tick(&pub);
        CHECK(pub == 0, "borrado no publica");
        CHECK(GA_HOST_Errors() == 1, "error de stat contado");
        CHECK(GA_Version(par) == 1 && GA_Bytes(par, NULL) != NULL, "bytes anteriores intactos");
        disk_present[3] = 1; disk_mtime[3] = 500; disk_v2[3] = "PAR-V2-NUEVO";
        GA_HOST_Tick(&pub);
        CHECK(pub == 1 && GA_Version(par) == 2, "recreado: recarga en vivo");
        uint32_t sz = 0;
        const void *b = GA_Bytes(par, &sz);
        CHECK(b && memcmp(b, "PAR-V2-NUEVO", 12) == 0, "bytes del fichero nuevo");
        GA_DrainReloads(NULL, NULL);
    }

    /* 7. lectura fallida: sin publish, lastMtime NO avanza → reintenta y logra */
    {
        disk_readfail[2] = 1; disk_mtime[2] = 600; disk_v2[2] = "HUD-V3";
        uint32_t pub = 99;
        GA_HOST_Tick(&pub);
        CHECK(pub == 0 && GA_Version(hud) == 2, "fallo de lectura: sin publish");
        CHECK(GA_HOST_Errors() == 2, "error de lectura contado");
        disk_readfail[2] = 0;
        GA_HOST_Tick(&pub);
        CHECK(pub == 1 && GA_Version(hud) == 3, "reintento del siguiente tick logra v3");
        CHECK(GA_Bytes(hud, NULL) != NULL, "hud con bytes");
        GA_DrainReloads(NULL, NULL);
    }

    /* 8. techo de vigilados */
    {
        GA_HOST_Shutdown();
        GA_Shutdown();
        GAConfig cfg = { 8, 0 };
        GA_HOST_Config hc = { 2, 0 };
        GA_Init(&cfg); GA_HOST_Init(&hc);
        CHECK(GA_HOST_Watch("a") == 0 && GA_HOST_Watch("b") == 1, "2 vigilados");
        CHECK(GA_HOST_Watch("c") == GA_ERR_FULL, "techo de vigilados");
        GA_HOST_Shutdown(); GA_Shutdown();
        CHECK(GA_HOST_Watched() == 0, "watched tras shutdown");
        CHECK(GA_HOST_Tick(NULL) == GA_ERR_ARG, "tick tras shutdown");
    }

    /* 9. gemelos: dos sesiones completas con el mismo guion → logs idénticos */
    {
        static char ca[2048], cb[2048];
        memset(ca, 0, sizeof ca); memset(cb, 0, sizeof cb);
        for (int w = 0; w < 2; w++) {
            char *dst = w ? cb : ca;
            size_t off = 0;
            disk_reset();
            GAConfig cfg = { 16, 0 };
            GA_HOST_Config hc = { 8, 0 };
            GA_Init(&cfg); GA_HOST_Init(&hc);
            GA_HOST_SetStatFn(fake_stat);
            GA_HOST_SetReadFn(fake_read);
            int t = GA_HOST_Watch("build/tex/hero.png");
            GA_Depend(GA_Id("mat"), t);
            uint32_t pub = 0;
            GA_HOST_Tick(&pub);                       /* carga inicial */
            disk_mtime[0] = 200;                      /* edición */
            GA_HOST_Tick(&pub);
            DrainLog l = { { 0 }, 0 };
            GA_DrainReloads(r_log, &l);
            off += (size_t)snprintf(dst + off, 64, "pub=%u v=%u,%u\n", pub,
                    GA_Version(t), GA_Version(GA_Find("mat")));
            for (int i = 0; i < l.n; i++)
                off += (size_t)snprintf(dst + off, 32, "%d\n", l.log[i]);
            GA_HOST_Shutdown(); GA_Shutdown();
            disk_reset();
        }
        int ig = memcmp(ca, cb, sizeof ca) == 0;
        CHECK(ig, "mundos gemelos idénticos (memcmp)");
        if (!ig) printf("A=|%s|\nB=|%s|\n", ca, cb);
    }

    printf("checks=%d fallos=%d\n", g_checks, g_fail);
    if (g_fail == 0) printf("ORACULO_OK\n");
    return g_fail ? 1 : 0;
}
