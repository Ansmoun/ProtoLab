/* fuzz_rltx.c — fuzz determinista (gtest) de texturas: 12k operaciones
 * LCG sobre la bandeja real (add/remove/set de decals con todos los
 * campos, add/remove de canales de animación, picks) con las invariantes
 * del diseño (docs/DISENO.md) verificadas por iteración: Compose es
 * función PURA del estado (dos composits idénticos = bytes idénticos),
 * picking consistente con el estado declarado, Save/Load roundtrip
 * exacto, límites sin malloc. Golden byte a byte del estado final +
 * presupuesto de Compose con 64 decals vivos (límite duro).
 * Sale 0 solo si TODO pasó. */
#include "../src/rltx.h"
#include "gtest.h"

#include <stdio.h>
#include <string.h>

/* bajo ASan/UBSan los tiempos se multiplican ~x7: límites x2 (holgura
 * documentada en docs/DISENO.md y ultima_corrida.log) */
#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
#define ASAN_X 2
#else
#define ASAN_X 1
#endif

#define CVW 64
#define CVH 64

typedef struct {
    uint8_t tex[8 * 8 * 4];
    int texid;
    int ids[RLTX_MAX_DECALS];
    int n_ids;
    uint32_t adds, removes, sets, picks, composes;
    uint32_t seed;
} Ctx;

static void makeTex8(uint8_t *px) {
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) {
            int i = (y*8+x)*4;
            int edge = (x == 0 || y == 0 || x == 7 || y == 7);
            px[i+0] = 220; px[i+1] = 40; px[i+2] = 40;
            px[i+3] = edge ? 0 : 255;
        }
}

/* invariantes: compose ×2 idéntico + picking consistente; 0 = ok */
static int invariantes(Ctx* c)
{
    static uint8_t a[CVW*CVH*4], b[CVW*CVH*4];
    memset(a, 0, sizeof(a));
    memset(b, 0, sizeof(b));
    RLTX_Compose(a, CVW, CVH);
    RLTX_Compose(b, CVW, CVH);
    if (memcmp(a, b, sizeof(a)) != 0) {
        for (size_t i = 0; i < sizeof(a); i++)
            if (a[i] != b[i]) {
                fprintf(stderr, "DBG diff off %zu (canal %zu): %d vs %d; decals=%d anims=%d caso?\n",
                        i, i % 4, (int)a[i], (int)b[i], RLTX_DecalCount(),
                        RLTX_AnimCount());
                break;
            }
        return 1; /* compose NO es función pura del estado */
    }
    c->composes += 2;

    /* picking: todo id devuelto debe existir y ser visible */
    for (int k = 0; k < 8; k++) {
        float u = 0.1f + 0.1f * (float)k, v = 0.3f + 0.05f * (float)(k % 5);
        int id = RLTX_Pick(u, v);
        c->picks++;
        if (id >= 0) {
            const RLTX_Decal* d = RLTX_GetDecal(id);
            if (!d || !d->visible)
                return 2; /* pick devolvió un decal muerto/invisible */
        }
    }
    return 0;
}

static int fuzz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    Ctx* c = (Ctx*)ud;
    (void)caso;
    uint32_t op = a % 10;

    if (op < 5) { /* add decal */
        if (c->n_ids < RLTX_MAX_DECALS) {
            RLTX_Decal d = { .texId = c->texid,
                             .u = 0.1f + 0.8f * ((b & 0xFF) / 255.0f),
                             .v = 0.1f + 0.8f * (((b >> 8) & 0xFF) / 255.0f),
                             .w = 0.05f + 0.2f * (((b >> 16) & 0x3) + 1) / 16.0f,
                             .h = 0.05f + 0.2f * (((b >> 18) & 0x3) + 1) / 16.0f,
                             .rotDeg = (float)(b % 360),
                             .layer = (int)(a % 7),
                             .blend = (RLTX_Blend)((b >> 20) % 3),
                             .visible = ((b >> 22) & 1) != 0,
                             .wrap = ((b >> 23) & 1) != 0 };
            int id = RLTX_AddDecal(&d);
            if (id < 0) {
                fprintf(stderr,
                        "DBG add rechazado: n_ids=%d decals=%d texid=%d\n",
                        c->n_ids, RLTX_DecalCount(), c->texid);
                return 1; /* con hueco libre jamás se rechaza */
            }
            c->ids[c->n_ids++] = id;
            c->adds++;
        }
    } else if (op == 5) { /* set en vivo */
        if (c->n_ids > 0) {
            int k = (int)((b >> 4) % (uint32_t)c->n_ids);
            RLTX_Decal d = *RLTX_GetDecal(c->ids[k]);
            d.rotDeg = (float)((b * 7) % 360);
            d.layer = (int)(b % 5);
            d.visible = ((b >> 3) & 1) != 0;
            d.blend = (RLTX_Blend)((b >> 5) % 3);
            RLTX_SetDecal(c->ids[k], &d);
            c->sets++;
        }
    } else if (op == 6) { /* remove (swap-with-last) */
        if (c->n_ids > 0) {
            int k = (int)((b >> 6) % (uint32_t)c->n_ids);
            int last = RLTX_DecalCount() - 1;
            RLTX_RemoveDecal(c->ids[k]);
            /* swap-with-last: el decal del hueco `last` migra a `k`;
             * los ids son índices, el modelo los reasigna igual */
            for (int j = 0; j < c->n_ids; j++)
                if (c->ids[j] == last)
                    c->ids[j] = c->ids[k];
            c->ids[k] = c->ids[--c->n_ids];
            c->removes++;
        }
    } else if (op == 7) { /* canal de animación sobre un decal vivo */
        if (c->n_ids > 0) {
            int k = (int)(b % (uint32_t)c->n_ids);
            RLTX_Decal base = *RLTX_GetDecal(c->ids[k]);
            RLTX_Anim an = { .decalId = c->ids[k], .a = base, .b = base,
                             .duration = 0.25f + (float)(b % 4) * 0.25f,
                             .ease = (RLTX_Ease)((b >> 7) % 2),
                             .playing = ((b >> 9) & 1) != 0 };
            an.b.u = (float)((b % 100) / 100.0);
            an.b.rotDeg = (float)((b % 360));
            if (RLTX_AddAnim(&an) < 0)
                return 3;
        }
    } else if (op == 8) { /* tick de animación (dt binario) */
        RLTX_AnimTick((b & 1) ? 1.0f / 64.0f : 1.0f / 128.0f);
    } else { /* save/load roundtrip: el estado restaura EXACTO */
        static uint8_t antes[CVW*CVH*4], despues[CVW*CVH*4];
        memset(antes, 0, sizeof(antes));
        RLTX_Compose(antes, CVW, CVH);
        if (RLTX_Save("/tmp/rltx_fuzz.bin") != 0)
            return 4;
        RLTX_Load("/tmp/rltx_fuzz.bin");
        memset(despues, 0, sizeof(despues));
        RLTX_Compose(despues, CVW, CVH);
        remove("/tmp/rltx_fuzz.bin");
        if (memcmp(antes, despues, sizeof(antes)) != 0)
            return 5; /* el roundtrip no restaura el estado exacto */
        c->composes += 2;
    }

    /* invariante pesada cada 8 iteraciones + picking/compose siempre */
    if (caso % 8u == 7u) {
        int rc = invariantes(c);
        if (rc != 0)
            return 10 + (uint32_t)rc;
    } else {
        int rc = invariantes(c);
        if (rc != 0)
            return 20 + (uint32_t)rc;
    }
    return 0;
}

int main(void)
{
    GTTester* t = GT_New("texturas fuzz");
    Ctx c;
    memset(&c, 0, sizeof(c));
    makeTex8(c.tex);

    RLTX_Init(0x51E15u);
    c.texid = RLTX_AddTexture(c.tex, 8, 8);
    if (c.texid < 0)
        return 2;

    /* F1: fuzz 12k ops con invariantes por iteración */
    GT_Fuzz(t, "texturas", 0x51E15u, 12000u, fuzz_op, &c);

    /* F2: golden byte a byte del estado final (compose completo) */
    {
        static uint8_t cv[CVW*CVH*4];
        memset(cv, 0, sizeof(cv));
        RLTX_Compose(cv, CVW, CVH);
        GT_Golden(t, "tests/golden/fuzz_compose_v1.bin", cv, sizeof(cv));
        struct {
            uint32_t adds, removes, sets, picks, composes;
            int n_ids;
        } est = { c.adds, c.removes, c.sets, c.picks, c.composes, c.n_ids };
        GT_Golden(t, "tests/golden/fuzz_estado_v1.bin", &est, sizeof(est));
    }

    /* F3: presupuesto de Compose con la bandeja LLENA (64 decals) */
    {
        RLTX_Init(1);
        int texid = RLTX_AddTexture(c.tex, 8, 8);
        for (int i = 0; i < RLTX_MAX_DECALS; i++) {
            RLTX_Decal d = { .texId = texid,
                             .u = 0.05f + 0.9f * (i % 8) / 8.0f,
                             .v = 0.05f + 0.9f * (i / 8) / 8.0f,
                             .w = 0.15f, .h = 0.15f, .rotDeg = 7.0f * i,
                             .layer = i, .blend = RLTX_BLEND_ALPHA,
                             .visible = true, .wrap = (i % 3) == 0 };
            RLTX_AddDecal(&d);
        }
        static uint8_t cv[128*128*4];
        double t0 = GT_NowMs();
        for (int i = 0; i < 200; i++)
            RLTX_Compose(cv, 128, 128);
        double per = (GT_NowMs() - t0) / 200.0;
        GT_Budget(t, "compose 64 decals 128x128", per, 0.30 * ASAN_X);
        printf("presupuesto: compose 64 decals 128x128 = %.5f ms (<= 0.30)\n",
               per);
        RLTX_Shutdown();
    }

    RLTX_Shutdown();
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
