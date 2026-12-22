/* demo_gmat_r2.c — demo de aceptación R2 (MANIFIESTO-PARIDAD):
 * "3 materiales (opaco/alfa/aditivo) en 1 frame sin sorting manual".
 * El host envía los ítems EN ORDEN REVUELTO y gmat los ordena solo:
 * opacos cerca→lejos (SEQ), transparentes lejos→cerca (DEPTH), y la
 * pasada next_pass del cristal se dibuja INMEDIATAMENTE tras su base.
 * Frame ×2 idéntico byte a byte + FNV-1a del orden resultante. */
#include "gmat.h"

#include <stdio.h>
#include <string.h>

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (línea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

#define MAX_MATS 16
#define MAX_ITEMS 64

static GMatSystem s;
static GMatDef    mats[MAX_MATS];
static char       names[MAX_MATS * (GMAT_MAX_NAME + 1)];
static int        nexts[MAX_MATS];
static uint64_t   keys[MAX_ITEMS], tmpk[MAX_ITEMS];
static uint16_t   idxs[MAX_ITEMS], tmpi[MAX_ITEMS];

enum { M_DEFAULT = 0, M_WALL, M_CRYSTAL, M_FIRE, M_BRIGHTNESS };

static void registra(void) {
    GMatDef d;
    memset(&d, 0, sizeof d);

    d.name = "muro"; d.cls = GMAT_CL_OPAQUE;
    d.state.depth_write = true; d.state.cull_back = true;
    d.shader_id = 21;
    GMAT_Register(&s, &d, &(int){0});

    d.name = "cristal"; d.cls = GMAT_CL_ALPHA;
    d.state.blend = true; d.state.depth_write = false;
    d.shader_id = 22;
    GMAT_Register(&s, &d, &(int){0});

    d.name = "fuego"; d.cls = GMAT_CL_FX;      /* aditivo */
    d.state.blend = true; d.state.depth_write = false;
    d.shader_id = 23;
    GMAT_Register(&s, &d, &(int){0});

    d.name = "brillo"; d.cls = GMAT_CL_FX;     /* pasada aditiva del cristal */
    d.state.blend = true; d.state.depth_write = false;
    d.state.cull_back = false;
    d.shader_id = 24;
    GMAT_Register(&s, &d, &(int){0});

    GMAT_SetNextPass(&s, M_CRYSTAL, M_BRIGHTNESS);
}

static void weapon_frame(void) {
    /* UN frame, ítems en orden REVUELTO: sin sorting manual del host. */
    GMAT_Submit(&s, M_FIRE,   0.5f, GMAT_SORT_DEPTH, 0);
    GMAT_Submit(&s, M_WALL,    0.8f, GMAT_SORT_SEQ,   1);
    GMAT_Submit(&s, M_CRYSTAL, 0.9f, GMAT_SORT_DEPTH, 2);
    GMAT_Submit(&s, M_WALL,    0.2f, GMAT_SORT_SEQ,   3);
    GMAT_Submit(&s, M_CRYSTAL, 0.3f, GMAT_SORT_DEPTH, 4);
    GMAT_Submit(&s, M_FIRE,   0.7f, GMAT_SORT_DEPTH, 5);
    GMAT_Sort(&s);
}

static uint32_t fnv_order(void) {
    uint32_t h = 2166136261u;
    for (int i = 0; i < GMAT_QueueCount(&s); i++) {
        unsigned char b[6];
        int id = GMAT_QueueMat(&s, i);
        memcpy(b, &id, sizeof id);
        uint64_t k = GMAT_QueueKey(&s, i);
        memcpy(b + 4, &k, 2); /* 16 bits altos: clase */
        for (int j = 0; j < 6; j++) {
            h ^= b[j];
            h *= 16777619u;
        }
    }
    return h;
}

static void vuelca(unsigned char* buf, int cap, int* len) {
    int n = 0;
    for (int i = 0; i < GMAT_QueueCount(&s) && n < cap; i++) {
        int id = GMAT_QueueMat(&s, i);
        memcpy(buf + n, &id, sizeof id);
        n += (int)sizeof id;
    }
    const GMatStats* st = GMAT_Stats(&s);
    memcpy(buf + n, st, sizeof *st);
    n += (int)sizeof *st;
    *len = n;
}

int main(void) {
    printf("== gmat R2: opaco/alfa/aditivo en 1 frame, sin sorting manual ==\n");
    unsigned char a[512], b[512];
    int la = 0, lb = 0;

    /* frame 1 */
    GMAT_Init(&s, mats, MAX_MATS, names, sizeof names, nexts);
    GMAT_QueueInit(&s, keys, idxs, tmpk, tmpi, MAX_ITEMS);
    registra();
    weapon_frame();
    vuelca(a, sizeof a, &la);

    /* orden de dibujo observable (con cadenas next_pass) */
    printf("orden de dibujo:\n");
    for (int i = 0; i < GMAT_QueueCount(&s); i++) {
        int id = GMAT_QueueMat(&s, i);
        printf("  %d. %s (shader %u)", i, s.names + (size_t)id * (GMAT_MAX_NAME + 1),
               s.mats[id].shader_id);
        int nx = GMAT_NextPass(&s, id);
        while (nx >= 0) {
            printf(" -> %s (shader %u)", s.names + (size_t)nx * (GMAT_MAX_NAME + 1),
                   s.mats[nx].shader_id);
            nx = GMAT_NextPass(&s, nx);
        }
        printf("\n");
    }
    int draws = GMAT_Walk(&s);
    const GMatStats* st = GMAT_Stats(&s);
    printf("draws=%d cambios de estado=%u chain_draws=%u ooms=%u\n",
           draws, st->state_changes, st->chain_draws, st->ooms);

    /* frame 2: mundo idéntico reconstruido de cero */
    GMAT_Init(&s, mats, MAX_MATS, names, sizeof names, nexts);
    GMAT_QueueInit(&s, keys, idxs, tmpk, tmpi, MAX_ITEMS);
    registra();
    weapon_frame();
    vuelca(b, sizeof b, &lb);
    int draws2 = GMAT_Walk(&s);

    /* ---- checks ---- */
    CHECK(GMAT_Find(&s, "muro") == M_WALL, "muro opaco registrado");
    CHECK(GMAT_Find(&s, "cristal") == M_CRYSTAL, "cristal alfa registrado");
    CHECK(GMAT_Find(&s, "fuego") == M_FIRE, "fuego aditivo registrado");
    CHECK(GMAT_NextPass(&s, M_CRYSTAL) == M_BRIGHTNESS, "pasada del cristal encadenada");

    CHECK(GMAT_QueueCount(&s) == 6, "1 frame = 6 ítems en cola");
    CHECK(st->ooms == 0, "sin ooms");

    /* opacos primero, cerca->lejos (SEQ) */
    CHECK(GMAT_QueueMat(&s, 0) == M_WALL && GMAT_QueueMat(&s, 1) == M_WALL,
          "opacos primero sin sorting manual");
    CHECK(GMAT_QueueKey(&s, 0) < GMAT_QueueKey(&s, 1),
          "opaco cerca->lejos (front-to-back)");

    /* transparentes lejos->cerca (DEPTH): cristal.9, fuego.7, fuego.5, cristal.3 */
    CHECK(GMAT_QueueMat(&s, 2) == M_CRYSTAL, "transparente más lejos primero");
    CHECK(GMAT_QueueMat(&s, 3) == M_FIRE, "fuego 0.7 tras cristal 0.9");
    CHECK(GMAT_QueueMat(&s, 4) == M_FIRE, "fuego 0.5 tras fuego 0.7");
    CHECK(GMAT_QueueMat(&s, 5) == M_CRYSTAL, "cristal 0.3 al final");
    CHECK(GMAT_QueueKey(&s, 2) < GMAT_QueueKey(&s, 3) &&
          GMAT_QueueKey(&s, 3) < GMAT_QueueKey(&s, 4) &&
          GMAT_QueueKey(&s, 4) < GMAT_QueueKey(&s, 5),
          "transparentes lejos->cerca monótonos");

    /* cadena next_pass: 6 ítems + 2 eslabones de brillo */
    CHECK(draws == 8 && draws2 == 8, "draws = 6 ítems + 2 pasadas encadenadas");
    CHECK(st->chain_draws == 2, "chain_draws = 2 (brillo ×2, sin hueco de cola)");

    /* determinismo: frame ×2 idéntico byte a byte */
    CHECK(la == lb, "mismo tamaño de traza ×2");
    CHECK(memcmp(a, b, (size_t)la) == 0, "frame idéntico ×2 byte a byte");
    printf("golden FNV-1a del orden: %08x\n", fnv_order());

    printf(g_fail == 0 ? "checks=%d fallos=0\nDEMO_OK\n"
                       : "checks=%d fallos=%d\nDEMO_FALLA\n", g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}
