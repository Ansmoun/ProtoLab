/* test_gmat_nextpass.c — oráculo v0.2: next_pass encadenable (G2).
 * La cadena se dibuja INMEDIATAMENTE después de la base con el mismo
 * sort (no ocupa hueco de cola), cada eslabón aplica su estado a la
 * cache, y el registro rechaza auto-ciclos y cierres de ciclo. */
#include "gmat.h"

#include <stdio.h>
#include <string.h>

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (línea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

#define MAX_MATS 16

#define MAX_ITEMS_MATS 64

static GMatSystem s;
static GMatDef    mats[MAX_MATS];
static char       names[MAX_MATS * (GMAT_MAX_NAME + 1)];
static int        nexts[MAX_MATS];
static uint64_t   keys[MAX_ITEMS_MATS], tmpk[MAX_ITEMS_MATS];
static uint16_t   idxs[MAX_ITEMS_MATS], tmpi[MAX_ITEMS_MATS];

static GMatDef def_of(const char* name, GMatClass cls, uint32_t shader) {
    GMatDef d;
    memset(&d, 0, sizeof d);
    d.name = name;
    d.cls = cls;
    d.state.depth_write = true;
    d.state.cull_back = true;
    d.shader_id = shader;
    return d;
}

static void reset(void) {
    GMAT_Init(&s, mats, MAX_MATS, names, sizeof names, nexts);
    GMAT_QueueInit(&s, keys, idxs, tmpk, tmpi, MAX_ITEMS_MATS);
}

int main(void) {
    printf("== gmat next_pass oráculo ==\n");

    /* 1. registro y validaciones de la cadena */
    reset();
    int pared, outline, brillo;
    GMatDef d = def_of("pared", GMAT_CL_OPAQUE, 11);
    CHECK(GMAT_Register(&s, &d, &pared) == GMAT_OK, "registra pared");
    d = def_of("outline", GMAT_CL_OPAQUE, 12);
    d.state.cull_back = false;      /* un outline se dibuja sin cull */
    CHECK(GMAT_Register(&s, &d, &outline) == GMAT_OK, "registra outline");
    d = def_of("brillo", GMAT_CL_OPAQUE, 13);
    CHECK(GMAT_Register(&s, &d, &brillo) == GMAT_OK, "registra brillo");
    CHECK(GMAT_NextPass(&s, pared) == -1, "sin cadena por defecto");
    CHECK(GMAT_SetNextPass(&s, pared, pared) == GMAT_ERR_ARG, "auto-ciclo rechazado");
    CHECK(GMAT_SetNextPass(&s, pared, 99) == GMAT_ERR_ARG, "id inexistente rechazado");
    CHECK(GMAT_SetNextPass(&s, pared, outline) == GMAT_OK, "pared -> outline");
    CHECK(GMAT_SetNextPass(&s, outline, brillo) == GMAT_OK, "outline -> brillo");
    CHECK(GMAT_SetNextPass(&s, brillo, pared) == GMAT_ERR_ARG, "cierre de ciclo rechazado");
    CHECK(GMAT_SetNextPass(&s, pared, -1) == GMAT_OK, "desencadenar");
    CHECK(GMAT_NextPass(&s, pared) == -1, "cadena quitada");
    CHECK(GMAT_SetNextPass(&s, pared, outline) == GMAT_OK, "recadena");

    /* 2. la cadena NO ocupa hueco de cola y se dibuja pegada a la base */
    GMAT_Submit(&s, pared, 0.5f, GMAT_SORT_SEQ, 1);
    GMAT_Sort(&s);
    CHECK(GMAT_QueueCount(&s) == 1, "1 submit = 1 hueco de cola (la cadena no entra)");
    int draws = GMAT_Walk(&s);
    CHECK(draws == 3, "pared + outline + brillo = 3 draws");
    CHECK(s.stats.chain_draws == 2, "2 draws de cadena contados");

    /* 3. cache de estado: dos sumits de pared (misma cadena) repiten estados */
    uint32_t cambios_uno = s.stats.state_changes;
    GMAT_Submit(&s, pared, 0.6f, GMAT_SORT_SEQ, 2);
    GMAT_Sort(&s);
    draws = GMAT_Walk(&s);
    CHECK(draws == 6, "2 submits encadenados = 6 draws (re-walk completo)");
    CHECK(s.stats.state_changes == cambios_uno + 5,
          "segunda cadena: delta 5 (A,B,A + B,A; la cache agrupa A→A)");

    /* 4. sin cadena el comportamiento v0.1 es intacto */
    CHECK(GMAT_SetNextPass(&s, pared, -1) == GMAT_OK, "desencadena pared");
    GMAT_Submit(&s, pared, 0.7f, GMAT_SORT_SEQ, 3);
    GMAT_Sort(&s);
    draws = GMAT_Walk(&s);
    CHECK(draws == 3 && s.stats.chain_draws == 6,
          "3 ítems sin cadena = 3 draws; chain_draws acumulado 6 (2+4)");

    /* 5. modo transparente: la cadena hereda la posición (profundidad) */
    CHECK(GMAT_SetNextPass(&s, pared, outline) == GMAT_OK, "recadena");
    GMAT_Submit(&s, pared, 0.9f, GMAT_SORT_DEPTH, 4);
    GMAT_Sort(&s);
    CHECK(GMAT_QueueCount(&s) == 4, "la cadena NO ocupa huecos (4 ítems)");
    draws = GMAT_Walk(&s);
    CHECK(draws == 12 && s.stats.chain_draws == 14,
          "la cadena es por MATERIAL: 4 ítems × 3 = 12 draws");

    /* 6. determinismo: dos sistemas gemelos, mismo guion */
    {
        static GMatSystem s2s; static GMatDef m2[MAX_MATS];
        static char n2[MAX_MATS * (GMAT_MAX_NAME + 1)]; static int nx2[MAX_MATS];
        static uint64_t k2[MAX_ITEMS_MATS], tk2[MAX_ITEMS_MATS];
        static uint16_t i2[MAX_ITEMS_MATS], ti2[MAX_ITEMS_MATS];
        GMAT_Init(&s2s, m2, MAX_MATS, n2, sizeof n2, nx2);
        GMAT_QueueInit(&s2s, k2, i2, tk2, ti2, MAX_ITEMS_MATS);
        GMatDef a = def_of("pared", GMAT_CL_OPAQUE, 11), b = def_of("outline", GMAT_CL_OPAQUE, 12);
        int ia, ib;
        GMAT_Register(&s2s, &a, &ia);
        b.state.cull_back = false;
        GMAT_Register(&s2s, &b, &ib);
        GMAT_SetNextPass(&s2s, ia, ib);
        for (int i = 0; i < 10; i++)
            GMAT_Submit(&s2s, ia, 0.1f * i, GMAT_SORT_SEQ, (uint32_t)i);
        GMAT_Sort(&s2s);
        int d2 = GMAT_Walk(&s2s);
        CHECK(d2 == 20, "gemelo: 10 submits × cadena = 20 draws");
        CHECK(s2s.stats.chain_draws == 10, "gemelo: 10 draws de cadena");
        CHECK(s2s.stats.state_changes == 20,
              "gemelo: 20 transiciones (pared/outline alternan estado)");
    }

    printf("checks=%d fallos=%d\n", g_checks, g_fail);
    if (g_fail == 0) printf("ORACULO_OK\n");
    return g_fail ? 1 : 0;
}
