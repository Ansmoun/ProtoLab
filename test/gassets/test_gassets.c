/* gassets — oráculo: ids estables, versiones, dependencias transitivas, recarga */
#include "gassets.h"

#include <stdio.h>
#include <string.h>

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (línea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

typedef struct { int log[64]; int n; } DrainLog;

static void r_log(int id, uint32_t ver, void *user)
{
    DrainLog *l = (DrainLog *)user;
    l->log[l->n++] = id * 1000 + (int)(ver % 1000);
}

int main(void)
{
    printf("== gassets oráculo ==\n");

    /* 1. ids estables internados + nombres */
    {
        GAConfig cfg = { 0, 0 };
        CHECK(GA_Init(&cfg) == 0, "init");
        int a = GA_Id("textures/hero.png");
        CHECK(a == 0, "primer id = 0");
        CHECK(GA_Id("textures/hero.png") == a, "id estable (misma cadena)");
        CHECK(GA_Find("textures/hero.png") == a, "find");
        CHECK(GA_Find("no_existe") == -1, "find inexistente = -1");
        CHECK(strcmp(GA_Name(a), "textures/hero.png") == 0, "name");
        CHECK(GA_Id("") == GA_ERR_ARG, "nombre vacío");
        CHECK(GA_Id(NULL) == GA_ERR_ARG, "nombre NULL");
        CHECK(GA_Version(a) == 0, "versión inicial 0");
        GA_Shutdown();
        CHECK(GA_Find("x") == -1, "find tras shutdown");
    }

    /* 2. publish: versión sube, bytes copiados, dirty */
    {
        GAConfig cfg = { 0, 0 };
        GA_Init(&cfg);
        int a = GA_Id("tex");
        const char blob[] = "PIXELS1";
        CHECK(GA_Publish(a, blob, 7) == GA_OK, "publish");
        CHECK(GA_Version(a) == 1, "versión 1");
        uint32_t sz = 0;
        const void *b = GA_Bytes(a, &sz);
        CHECK(b && sz == 7 && memcmp(b, blob, 7) == 0, "bytes copiados");
        CHECK(GA_IsDirty(a) == 1, "dirty tras publish");
        CHECK(GA_Publish(a, NULL, 5) == GA_ERR_ARG, "bytes NULL con size");
        CHECK(GA_Publish(99, blob, 1) == GA_ERR_NOT_FOUND, "publish id malo");
        DrainLog l = { { 0 }, 0 };
        CHECK(GA_DrainReloads(r_log, &l) == GA_OK, "drain");
        CHECK(l.n == 1 && l.log[0] == a * 1000 + 1, "drain entrega id+versión");
        CHECK(GA_IsDirty(a) == 0, "limpio tras drain");
        CHECK(GA_Reloads(a) == 1, "contador de recargas");
        GA_Shutdown();
    }

    /* 3. dependencias: propagación transitiva + anti-ciclo + idempotente */
    {
        GAConfig cfg = { 0, 0 };
        GA_Init(&cfg);
        int atlas = GA_Id("atlas"), tex = GA_Id("tex"), mat = GA_Id("mat");
        CHECK(GA_Depend(tex, atlas) == GA_OK, "tex depende de atlas");
        CHECK(GA_Depend(tex, atlas) == GA_OK, "dependencia idempotente");
        CHECK(GA_Stats()->depEdges == 1, "una sola arista");
        CHECK(GA_Depend(mat, tex) == GA_OK, "mat depende de tex");
        CHECK(GA_Depend(atlas, mat) == GA_ERR_ARG, "ciclo rechazado");
        CHECK(GA_Depend(atlas, atlas) == GA_ERR_ARG, "auto-dependencia");
        CHECK(GA_Publish(atlas, "A", 1) == GA_OK, "publish atlas");
        CHECK(GA_IsDirty(tex) == 1, "tex sucia por dependencia");
        CHECK(GA_IsDirty(mat) == 1, "mat sucia TRANSITIVAMENTE");
        CHECK(GA_Stats()->dirtyNow == 3, "3 sucios");
        DrainLog l = { { 0 }, 0 };
        GA_DrainReloads(r_log, &l);
        /* ORDEN DE CONSUMO = orden de id: atlas(0), tex(1), mat(2) —
           NO el orden en que se ensuciaron */
        CHECK(l.n == 3 && l.log[0] == atlas * 1000 + 1 && l.log[1] == tex * 1000
              && l.log[2] == mat * 1000, "consumo en orden de id (el dependiente sucio reporta SU versión)");
        CHECK(GA_Depend(-1, atlas) == GA_ERR_NOT_FOUND, "dependencia id malo");
        GA_Shutdown();
    }

    /* 4. determinismo: dos mundos gemelos memcmp */
    {
        static char ca[2048], cb[2048];
        memset(ca, 0, sizeof ca); memset(cb, 0, sizeof cb);
        for (int w = 0; w < 2; w++) {
            char *dst = w ? cb : ca;
            size_t off = 0;
            GAConfig cfg = { 64, 0 };
            GA_Init(&cfg);
            int ids[6];
            for (int i = 0; i < 6; i++) {
                char nm[16]; snprintf(nm, sizeof nm, "asset%d", i);
                ids[i] = GA_Id(nm);
            }
            GA_Depend(ids[1], ids[0]);
            GA_Depend(ids[2], ids[1]);
            GA_Depend(ids[4], ids[3]);
            GA_Publish(ids[0], "X", 1);        /* ensucia 1 y 2 */
            GA_Publish(ids[3], "Y", 1);        /* ensucia 4 */
            GA_Publish(ids[5], "Z", 1);        /* ensucia 5 */
            DrainLog l = { { 0 }, 0 };
            GA_DrainReloads(r_log, &l);
            for (int k = 0; k < l.n; k++)
                off += (size_t)snprintf(dst + off, 32, "%d\n", l.log[k]);
            for (int i = 0; i < 6; i++)
                off += (size_t)snprintf(dst + off, 32, "%u:%u\n",
                                        GA_Version(ids[i]), GA_Reloads(ids[i]));
            GA_Shutdown();
        }
        CHECK(memcmp(ca, cb, sizeof ca) == 0, "mundos gemelos idénticos (memcmp)");
    }

    /* 5. límites y defectos */
    {
        GAConfig cfg = { 3, 2 };
        GA_Init(&cfg);
        CHECK(GA_Id("a") == 0 && GA_Id("b") == 1 && GA_Id("c") == 2, "3 assets");
        CHECK(GA_Id("d") == GA_ERR_FULL, "4º asset = FULL");
        static char b1[5], b2[640], b3[650];
        memset(b1, '1', sizeof b1);
        memset(b2, '2', sizeof b2);
        memset(b3, 'z', sizeof b3);
        CHECK(GA_Publish(0, b1, sizeof b1) == GA_OK, "publish 1");
        CHECK(GA_Publish(1, b2, sizeof b2) == GA_OK, "publish 2");
        CHECK(GA_Publish(2, b3, sizeof b3) == GA_OK, "publish 3");
        CHECK(GA_Stats()->assets == 3, "stats assets");
        GA_Shutdown();
        CHECK(GA_Publish(0, "x", 1) == GA_ERR_NOT_FOUND, "publish tras shutdown");
    }

    /* 6. defecto 1024 assets */
    {
        GAConfig cfg = { 0, 0 };
        GA_Init(&cfg);
        char nm[16];
        int last = -1;
        for (int i = 0; i < 1024; i++) { snprintf(nm, sizeof nm, "a%d", i);
                                         last = GA_Id(nm); }
        CHECK(last == 1023, "1024 assets por defecto");
        CHECK(GA_Id("sobrante") == GA_ERR_FULL, "1025º = FULL");
        GA_Shutdown();
    }

    printf("== %d/%d checks %s ==\n", g_checks - g_fail, g_checks,
           g_fail ? "FALLOS" : "ok");
    return g_fail ? 1 : 0;
}
