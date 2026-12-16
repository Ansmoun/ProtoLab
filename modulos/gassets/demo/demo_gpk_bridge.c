/* gassets+gpack — demo headless: la cadena mod → base → pipeline.
 * Determinista. Sin raylib. */
#define _POSIX_C_SOURCE 200809L
#include "gassets_gpk.h"

#include <stdio.h>
#include <string.h>

typedef struct { char ev[32][48]; int n; } Log;

static void r_log(int id, uint32_t ver, void *u)
{
    Log *l = (Log *)u;
    snprintf(l->ev[l->n++], sizeof l->ev[0], "%s v%u", GA_Name(id), ver);
}

static GPKPack *pack1(uint8_t *buf, uint32_t cap, uint32_t *ps,
                      const char *n, const char *d, uint32_t ds)
{
    GPKBuilder *b = GPKB_New();
    if (!b || GPKB_Add(b, n, d, ds) != 0) { GPKB_Free(b); return NULL; }
    *ps = GPKB_TotalSize(b);
    FILE *f = fmemopen(buf, cap, "wb");
    if (!f || GPKB_Write(b, f) != 0) { fclose(f); GPKB_Free(b); return NULL; }
    fclose(f);
    GPKB_Free(b);
    return GPK_Mount(buf, *ps);
}

int main(void)
{
    uint8_t bb[2048], mb[2048];
    uint32_t bs = 0, ms = 0;
    GPKPack *base = pack1(bb, sizeof bb, &bs, "atlas.pak", "ATLAS-BASE", 10);
    GPKPack *mod  = pack1(mb, sizeof mb, &ms, "atlas.pak", "ATLAS-DEL-MOD", 13);
    if (!base || !mod) { printf("DEMO_ERROR packs\n"); return 1; }

    printf("FASE 1: montar las fuentes — base y mod (último montado gana)\n");
    GAConfig cfg = { 0, 0 };
    if (GA_Init(&cfg) != 0) return 1;
    GA_GPK_RegisterSource(base);
    GA_GPK_RegisterSource(mod);
    int atlas = GA_Id("atlas.pak");
    printf("fuentes=%d  atlas está en fuente %d (el mod)\n",
           GA_GPK_SourceCount(), GA_GPK_WhereIs(atlas));

    printf("FASE 2: importar — el parche pisa la base\n");
    if (GA_GPK_Import(atlas) != GA_OK) { printf("DEMO_ERROR import\n"); return 1; }
    uint32_t sz = 0;
    const char *ab = (const char *)GA_Bytes(atlas, &sz);
    printf("atlas: '%.*s' (%u bytes, v%u)\n", ab ? (int)sz : 0, ab ? ab : "",
           sz, GA_Version(atlas));

    printf("FASE 3: quitar el mod — la base vuelve (hot-unmount del parche)\n");
    GA_GPK_ResetSources();
    GA_GPK_RegisterSource(base);
    if (GA_GPK_Import(atlas) != GA_OK) { printf("DEMO_ERROR import2\n"); return 1; }
    sz = 0;
    ab = (const char *)GA_Bytes(atlas, &sz);
    printf("atlas: '%.*s' (%u bytes, v%u)\n", ab ? (int)sz : 0, ab ? ab : "",
           sz, GA_Version(atlas));
    Log l = { { { 0 } }, 0 };
    GA_DrainReloads(r_log, &l);
    for (int i = 0; i < l.n; i++) printf("  recarga: %s\n", l.ev[i]);

    printf("FASE 4: determinismo — dos mundos gemelos, memcmp\n");
    GA_Shutdown();
    {
        static char ca[1024], cb[1024];
        memset(ca, 0, sizeof ca); memset(cb, 0, sizeof cb);
        for (int w = 0; w < 2; w++) {
            char *dst = w ? cb : ca;
            size_t off = 0;
            uint8_t b1[2048], m1[2048];
            uint32_t s1 = 0, s2 = 0;
            GPKPack *pb = pack1(b1, sizeof b1, &s1, "atlas.pak", "ATLAS-BASE", 10);
            GPKPack *pm = pack1(m1, sizeof m1, &s2, "atlas.pak", "ATLAS-DEL-MOD", 13);
            GAConfig c2 = { 0, 0 };
            if (GA_Init(&c2) != 0) return 1;
            GA_GPK_RegisterSource(pb);
            GA_GPK_RegisterSource(pm);
            int a = GA_Id("atlas.pak");
            GA_GPK_Import(a);
            Log lw = { { { 0 } }, 0 };
            GA_DrainReloads(r_log, &lw);
            for (int i = 0; i < lw.n; i++)
                off += (size_t)snprintf(dst + off, 56, "%s\n", lw.ev[i]);
            GPK_Unmount(pb); GPK_Unmount(pm);
            GA_Shutdown();
        }
        int ig = memcmp(ca, cb, sizeof ca) == 0;
        printf("mundos gemelos: %s\n", ig ? "IDÉNTICOS (memcmp)" : "DIVERGENTES");
        if (!ig) { printf("A=|%s|\nB=|%s|\n", ca, cb); return 1; }
    }

    printf("DEMO_OK\n");
    GPK_Unmount(base); GPK_Unmount(mod);
    GA_Shutdown();
    return 0;
}
