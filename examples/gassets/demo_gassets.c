/* gassets — demo headless multi-fase: hot-reload de un mod.
 * Determinista. Sin raylib. */
#include "gassets.h"

#include <stdio.h>
#include <string.h>

typedef struct { char eventos[64][32]; int n; } Log;

static void r_log(int id, uint32_t ver, void *user)
{
    Log *l = (Log *)user;
    snprintf(l->eventos[l->n++], sizeof l->eventos[0], "%s v%u", GA_Name(id), ver);
}

int main(void)
{
    GAConfig cfg = { 0, 0 };
    if (GA_Init(&cfg) != 0) return 1;

    printf("FASE 1: montar el manifiesto — atlas <- tex <- material, ui <- atlas\n");
    int atlas = GA_Id("atlas.pak");
    int tex   = GA_Id("tex/hero.png");
    int mat   = GA_Id("mat/hero.mat");
    int ui    = GA_Id("ui/hud.png");
    GA_Depend(tex, atlas);
    GA_Depend(mat, tex);
    GA_Depend(ui, atlas);
    printf("ids: atlas=%d tex=%d mat=%d ui=%d\n", atlas, tex, mat, ui);
    printf("GA_Find(\"tex/hero.png\")=%d (id estable)\n", GA_Find("tex/hero.png"));

    printf("FASE 2: carga inicial — cada asset se publica v1\n");
    GA_Publish(atlas, "ATLASBYTES", 10);
    GA_Publish(tex,   "HEROPNG", 7);
    GA_Publish(mat,   "MATERIAL", 8);
    GA_Publish(ui,    "HUDPNG", 6);
    printf("versiones: atlas=%u tex=%u mat=%u ui=%u  sucios=%u\n",
           GA_Version(atlas), GA_Version(tex), GA_Version(mat), GA_Version(ui),
           GA_Stats()->dirtyNow);
    Log l0 = { { { 0 } }, 0 };
    GA_DrainReloads(r_log, &l0);
    printf("carga consumida en orden de id:\n");
    for (int i = 0; i < l0.n; i++) printf("  %s\n", l0.eventos[i]);

    printf("FASE 3: el mod pisa el atlas v2 — la suciedad se propaga transitiva\n");
    GA_Publish(atlas, "ATLASBYTES-V2-MOD", 17);
    printf("sucios=%u (tex, mat y ui por dependencia; atlas ya republished)\n",
           GA_Stats()->dirtyNow);
    printf("atlas sucio=%d tex sucia=%d mat sucio=%d ui sucia=%d\n",
           GA_IsDirty(atlas), GA_IsDirty(tex), GA_IsDirty(mat), GA_IsDirty(ui));
    uint32_t sz = 0;
    const char *ab = (const char *)GA_Bytes(atlas, &sz);
    printf("bytes vigentes del atlas: '%.*s' (%u bytes, v%u)\n",
           ab ? (int)sz : 0, ab ? ab : "", sz, GA_Version(atlas));
    Log l1 = { { { 0 } }, 0 };
    GA_DrainReloads(r_log, &l1);
    printf("recarga consumida en orden de id:\n");
    for (int i = 0; i < l1.n; i++) printf("  %s\n", l1.eventos[i]);

    printf("FASE 4: determinismo — dos mundos gemelos, memcmp\n");
    GA_Shutdown();
    {
        static char ca[2048], cb[2048];
        memset(ca, 0, sizeof ca); memset(cb, 0, sizeof cb);
        for (int w = 0; w < 2; w++) {
            char *dst = w ? cb : ca;
            size_t off = 0;
            GAConfig c2 = { 16, 0 };
            if (GA_Init(&c2) != 0) { printf("DEMO_ERROR init\n"); return 1; }
            int a = GA_Id("atlas"), t = GA_Id("tex"), m = GA_Id("mat");
            GA_Depend(t, a); GA_Depend(m, t);
            GA_Publish(a, "A1", 2);
            GA_Publish(t, "T1", 2);
            GA_Publish(a, "A2", 2);      /* segunda versión: propaga a t y m */
            Log lm = { { { 0 } }, 0 };
            GA_DrainReloads(r_log, &lm);
            for (int i = 0; i < lm.n; i++)
                off += (size_t)snprintf(dst + off, 40, "%s\n", lm.eventos[i]);
            off += (size_t)snprintf(dst + off, 40, "v=%u,%u,%u r=%u,%u,%u\n",
                    GA_Version(a), GA_Version(t), GA_Version(m),
                    GA_Reloads(a), GA_Reloads(t), GA_Reloads(m));
            GA_Shutdown();
        }
        int ig = memcmp(ca, cb, sizeof ca) == 0;
        printf("mundos gemelos: %s\n", ig ? "IDÉNTICOS (memcmp)" : "DIVERGENTES");
        if (!ig) { printf("A=|%s|\nB=|%s|\n", ca, cb); return 1; }
    }

    printf("DEMO_OK\n");
    GA_Shutdown();
    return 0;
}
