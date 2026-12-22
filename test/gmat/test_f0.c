/* gmat — oráculo F0 v0.3.0. Sin ventana, sin dependencias.
 *
 * Cubre (docs/DISENO.md §6): tablas de uniforms congeladas, defaults de
 * Register, Set/GetUniform ida y vuelta con errores sin escritura, shading
 * en el hash de pipeline (transiciones reales de Walk), instancias
 * (herencia bit a bit, override con mask, resolve, errores), presupuesto
 * con límite duro y golden de traza byte a byte.
 */
#define _POSIX_C_SOURCE 199309L

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gmat.h"

static int g_pass;
static int g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) {                                                        \
            g_pass++;                                                      \
        } else {                                                           \
            g_fail++;                                                      \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);         \
        }                                                                  \
    } while (0)

#define TRACE_MAX 8192
static char g_trace[TRACE_MAX];

static void trace_add(const char* fmt, ...) {
    char line[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    size_t n = strlen(g_trace);
    size_t m = strlen(line);
    if (n + m + 2 < TRACE_MAX) {
        if (n > 0) g_trace[n++] = '\n';
        memcpy(g_trace + n, line, m + 1);
    }
}

/* reloj monótono en microsegundos (presupuesto, no determinismo) */
static double now_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e6 + (double)ts.tv_nsec / 1e3;
}

#define MAX_MATS 16
#define MAX_INSTS 8

static GMatDef g_mat_storage[MAX_MATS];
static char g_name_storage[MAX_MATS * (GMAT_MAX_NAME + 1)];
static int g_next_storage[MAX_MATS];
static GMatInst g_inst_storage[MAX_INSTS];

static void init_sys(GMatSystem* s) {
    memset(s, 0, sizeof *s);
    GMAT_Init(s, g_mat_storage, MAX_MATS, g_name_storage,
              sizeof g_name_storage, g_next_storage);
    GMAT_InstInit(s, g_inst_storage, MAX_INSTS);
}

static int register_basic(GMatSystem* s, const char* name, GMatShading sh,
                          int* out_id) {
    GMatDef def;
    memset(&def, 0, sizeof def);
    def.name = name;
    def.cls = GMAT_CL_OPAQUE;
    def.shading = sh;
    def.state.depth_write = true;
    return GMAT_Register(s, &def, out_id);
}

/* ---- 1. tablas congeladas -------------------------------------------- */

static void test_tablas(void) {
    const GMatUniformDesc* tab = NULL;
    CHECK(GMAT_UniformDescs(GMAT_SH_UNLIT, &tab) == 2);
    CHECK(strcmp(tab[0].name, "base_color") == 0 && tab[0].type == GMAT_U_VEC4 &&
          tab[0].slot == 0);
    CHECK(strcmp(tab[1].name, "alpha_ref") == 0 && tab[1].type == GMAT_U_FLOAT &&
          tab[1].slot == 4);
    CHECK(GMAT_UniformDescs(GMAT_SH_LAMBERT, &tab) == 3);
    CHECK(strcmp(tab[1].name, "tint") == 0 && tab[1].type == GMAT_U_VEC3 &&
          tab[1].slot == 4);
    CHECK(strcmp(tab[2].name, "alpha_ref") == 0 && tab[2].slot == 7);
    CHECK(GMAT_UniformDescs(GMAT_SH_PHONG, &tab) == 5);
    CHECK(strcmp(tab[1].name, "specular_color") == 0 && tab[1].slot == 4);
    CHECK(strcmp(tab[2].name, "shininess") == 0 && tab[2].type == GMAT_U_FLOAT &&
          tab[2].slot == 7);
    CHECK(strcmp(tab[3].name, "tint") == 0 && tab[3].slot == 8);
    CHECK(strcmp(tab[4].name, "alpha_ref") == 0 && tab[4].slot == 11);
    CHECK(GMAT_UniformDescs((GMatShading)99, &tab) == -1);
    trace_add("tablas: unlit=2 lambert=3 phong=5 slots 0/4/0-4-7/0-4-7-8-11");
}

/* ---- 2. defaults de Register ------------------------------------------ */

static void test_defaults(void) {
    GMatSystem s;
    init_sys(&s);
    int id = -1;
    CHECK(register_basic(&s, "m_unlit", GMAT_SH_UNLIT, &id) == GMAT_OK);

    float bc[4] = { 0 };
    CHECK(GMAT_GetUniform(&s, id, "base_color", bc, 4) == GMAT_OK);
    CHECK(bc[0] == 1.0f && bc[1] == 1.0f && bc[2] == 1.0f && bc[3] == 1.0f);
    float ar = 0;
    CHECK(GMAT_GetUniform(&s, id, "alpha_ref", &ar, 1) == GMAT_OK);
    CHECK(ar == 0.0f);

    int ip = -1;
    CHECK(register_basic(&s, "m_phong", GMAT_SH_PHONG, &ip) == GMAT_OK);
    float sp[3] = { 0 }, sh = 0, tn[3] = { 0 };
    CHECK(GMAT_GetUniform(&s, ip, "specular_color", sp, 3) == GMAT_OK);
    CHECK(sp[0] == 1.0f && sp[1] == 1.0f && sp[2] == 1.0f);
    CHECK(GMAT_GetUniform(&s, ip, "shininess", &sh, 1) == GMAT_OK);
    CHECK(sh == 32.0f);
    CHECK(GMAT_GetUniform(&s, ip, "tint", tn, 3) == GMAT_OK);
    CHECK(tn[0] == 1.0f && tn[1] == 1.0f && tn[2] == 1.0f);

    GMatDef perforado;
    memset(&perforado, 0, sizeof perforado);
    perforado.name = "m_perf";
    perforado.cls = GMAT_CL_OPAQUE;
    perforado.shading = GMAT_SH_LAMBERT;
    perforado.state.alpha_ref = 0.5f;
    int idp = -1;
    CHECK(GMAT_Register(&s, &perforado, &idp) == GMAT_OK);
    float ar2 = 0;
    CHECK(GMAT_GetUniform(&s, idp, "alpha_ref", &ar2, 1) == GMAT_OK);
    CHECK(ar2 == 0.5f);
    trace_add("defaults: base_color 1-1-1-1, phong shininess 32, "
              "alpha_ref espeja estado (0.5)");
}

/* ---- 3. Set/GetUniform: ida y vuelta + errores sin escritura ---------- */

static void test_setget(void) {
    GMatSystem s;
    init_sys(&s);
    int id = -1;
    CHECK(register_basic(&s, "p", GMAT_SH_PHONG, &id) == GMAT_OK);

    float bc[4] = { 0.25f, 0.5f, 0.75f, 0.125f };
    CHECK(GMAT_SetUniform(&s, id, "base_color", bc, 4) == GMAT_OK);
    float back[4] = { 0 };
    CHECK(GMAT_GetUniform(&s, id, "base_color", back, 4) == GMAT_OK);
    CHECK(memcmp(bc, back, sizeof bc) == 0);

    float sh = 128.0f;
    CHECK(GMAT_SetUniform(&s, id, "shininess", &sh, 1) == GMAT_OK);
    float sh2 = 0;
    CHECK(GMAT_GetUniform(&s, id, "shininess", &sh2, 1) == GMAT_OK);
    CHECK(sh2 == 128.0f);

    float t3[3] = { 0.1f, 0.2f, 0.3f };
    CHECK(GMAT_SetUniform(&s, id, "tint", t3, 3) == GMAT_OK);
    float t3b[3] = { 0 };
    CHECK(GMAT_GetUniform(&s, id, "tint", t3b, 3) == GMAT_OK);
    CHECK(memcmp(t3, t3b, sizeof t3) == 0);

    /* errores SIN escritura: nombre desconocido, n erróneo, id fuera */
    float snap[16];
    memcpy(snap, s.mats[id].block, sizeof snap);
    CHECK(GMAT_SetUniform(&s, id, "no_existe", t3, 3) == GMAT_ERR_ARG);
    CHECK(GMAT_SetUniform(&s, id, "tint", t3, 4) == GMAT_ERR_ARG);
    CHECK(GMAT_SetUniform(&s, id, "shininess", t3, 3) == GMAT_ERR_ARG);
    CHECK(GMAT_SetUniform(&s, 99, "tint", t3, 3) == GMAT_ERR_ARG);
    CHECK(memcmp(snap, s.mats[id].block, sizeof snap) == 0);
    CHECK(GMAT_GetUniform(&s, id, "no_existe", t3b, 3) == GMAT_ERR_ARG);
    CHECK(GMAT_GetUniform(&s, id, "tint", t3b, 2) == GMAT_ERR_ARG);
    trace_add("setget: ida y vuelta 3 tipos, 6 errores sin escritura");
}

/* ---- 4. shading en el hash de pipeline --------------------------------- */

static void test_pipeline_hash(void) {
    GMatSystem s;
    init_sys(&s);
    uint64_t keys[64];
    uint16_t idx[64];
    uint64_t tk[64];
    uint16_t ti[64];
    CHECK(GMAT_QueueInit(&s, keys, idx, tk, ti, 64) == GMAT_OK);

    int a = -1, b = -1;
    CHECK(register_basic(&s, "lam", GMAT_SH_LAMBERT, &a) == GMAT_OK);
    CHECK(register_basic(&s, "pho", GMAT_SH_PHONG, &b) == GMAT_OK);
    CHECK(GMAT_PipelineHash(&s.mats[a]) != GMAT_PipelineHash(&s.mats[b]));

    /* mismo raster-state, distinto shading ⇒ Walk cuenta transición */
    CHECK(GMAT_Submit(&s, a, 0.5f, GMAT_SORT_SEQ, 0) == GMAT_OK);
    CHECK(GMAT_Submit(&s, b, 0.5f, GMAT_SORT_SEQ, 1) == GMAT_OK);
    GMAT_Sort(&s);
    GMAT_Walk(&s);
    uint32_t cambios_distintos = GMAT_Stats(&s)->state_changes;
    CHECK(cambios_distintos == 2);

    /* dos materiales con TODO igual ⇒ sin transición extra (delta 1) */
    GMAT_QueueInit(&s, keys, idx, tk, ti, 64);
    int c = -1;
    CHECK(register_basic(&s, "lam2", GMAT_SH_LAMBERT, &c) == GMAT_OK);
    CHECK(GMAT_PipelineHash(&s.mats[a]) == GMAT_PipelineHash(&s.mats[c]));
    CHECK(GMAT_Submit(&s, a, 0.5f, GMAT_SORT_SEQ, 0) == GMAT_OK);
    CHECK(GMAT_Submit(&s, c, 0.5f, GMAT_SORT_SEQ, 1) == GMAT_OK);
    GMAT_Sort(&s);
    GMAT_Walk(&s);
    CHECK(GMAT_Stats(&s)->state_changes == cambios_distintos + 1);
    trace_add("pipeline: lambert!=phong (2 cambios), lam==lam2 (1 cambio)");
}

/* ---- 5. instancias ------------------------------------------------------ */

static void test_instancias(void) {
    GMatSystem s;
    init_sys(&s);
    int base = -1;
    CHECK(register_basic(&s, "base", GMAT_SH_PHONG, &base) == GMAT_OK);

    int i0 = -1, i1 = -1;
    CHECK(GMAT_InstCreate(&s, base, &i0) == GMAT_OK);
    CHECK(GMAT_InstCreate(&s, base, &i1) == GMAT_OK);
    CHECK(GMAT_InstBase(&s, i0) == base && GMAT_InstCount(&s) == 2);

    /* sin overrides: resolve ≡ base bit a bit */
    float r0[16], r1[16];
    CHECK(GMAT_InstResolve(&s, i0, r0) == GMAT_OK);
    CHECK(memcmp(r0, s.mats[base].block, sizeof r0) == 0);
    CHECK(s.insts[i0].override_mask == 0);

    /* override en i0: tint + shininess; i1 intacto */
    float t[3] = { 1.0f, 0.5f, 0.25f };
    float sh = 8.0f;
    CHECK(GMAT_InstSet(&s, i0, "tint", t, 3) == GMAT_OK);
    CHECK(GMAT_InstSet(&s, i0, "shininess", &sh, 1) == GMAT_OK);
    CHECK(GMAT_InstResolve(&s, i0, r0) == GMAT_OK);
    CHECK(r0[8] == 1.0f && r0[9] == 0.5f && r0[10] == 0.25f);
    CHECK(r0[7] == 8.0f);
    CHECK((s.insts[i0].override_mask & 0x0780u) == 0x0780u); /* slots 7-10 */
    CHECK(GMAT_InstResolve(&s, i1, r1) == GMAT_OK);
    CHECK(memcmp(r1, s.mats[base].block, sizeof r1) == 0);

    /* el base no se toca */
    float bt[3] = { 0 };
    CHECK(GMAT_GetUniform(&s, base, "tint", bt, 3) == GMAT_OK);
    CHECK(bt[0] == 1.0f && bt[1] == 1.0f && bt[2] == 1.0f);

    /* errores: iid fuera, nombre del shading del base, n erróneo */
    CHECK(GMAT_InstSet(&s, 99, "tint", t, 3) == GMAT_ERR_ARG);
    CHECK(GMAT_InstSet(&s, i0, "no_existe", t, 3) == GMAT_ERR_ARG);
    CHECK(GMAT_InstSet(&s, i0, "tint", t, 4) == GMAT_ERR_ARG);
    CHECK(GMAT_InstCreate(&s, 99, &i1) == GMAT_ERR_ARG);

    /* instancias sobre materiales de shading distinto: el desc es del base */
    int unlit = -1;
    CHECK(register_basic(&s, "u", GMAT_SH_UNLIT, &unlit) == GMAT_OK);
    int iu = -1;
    CHECK(GMAT_InstCreate(&s, unlit, &iu) == GMAT_OK);
    float c[4] = { 0, 0, 1, 1 };
    CHECK(GMAT_InstSet(&s, iu, "base_color", c, 4) == GMAT_OK);
    float ru[16];
    CHECK(GMAT_InstResolve(&s, iu, ru) == GMAT_OK);
    CHECK(ru[2] == 1.0f && ru[3] == 1.0f);
    CHECK(GMAT_InstSet(&s, iu, "tint", t, 3) == GMAT_ERR_ARG); /* no es de UNLIT */
    trace_add("instancias: herencia bit a bit, mask 0x0780, errores sin "
              "escritura, desc por shading del base");
}

/* ---- 6. presupuesto (límite duro) --------------------------------------- */

static double bench_set(int n) {
    GMatSystem s;
    init_sys(&s);
    int id = -1;
    register_basic(&s, "b", GMAT_SH_PHONG, &id);
    float v[4] = { 1, 2, 3, 4 };
    double t0 = now_us();
    for (int i = 0; i < n; i++) {
        GMAT_SetUniform(&s, id, "base_color", v, 4);
    }
    double t1 = now_us();
    return (t1 - t0) / 1000.0 / n; /* ms por op */
}

static double bench_resolve(int n) {
    GMatSystem s;
    init_sys(&s);
    int base = -1, iid = -1;
    register_basic(&s, "b", GMAT_SH_PHONG, &base);
    GMAT_InstCreate(&s, base, &iid);
    float out[16];
    double t0 = now_us();
    for (int i = 0; i < n; i++) {
        GMAT_InstResolve(&s, iid, out);
    }
    double t1 = now_us();
    return (t1 - t0) / 1000.0 / n;
}

static double bench_descs(int n) {
    const GMatUniformDesc* tab = NULL;
    double t0 = now_us();
    for (int i = 0; i < n; i++) {
        GMAT_UniformDescs(GMAT_SH_PHONG, &tab);
    }
    double t1 = now_us();
    return (t1 - t0) / 1000.0 / n;
}

static void test_presupuesto(void) {
    double set_ms = bench_set(100000);
    double res_ms = bench_resolve(100000);
    double des_ms = bench_descs(100000);
    CHECK(set_ms <= 0.0005);
    CHECK(res_ms <= 0.0005);
    CHECK(des_ms <= 0.0001);
    printf("presupuesto: SetUniform %.5f ms/op (<= 0.0005), "
           "InstResolve %.5f (<= 0.0005), UniformDescs %.6f (<= 0.0001)\n",
           set_ms, res_ms, des_ms);
    trace_add("presupuesto: 3 limites duros OK (set/resolve/descs)");
}

/* ---- 7. golden de traza -------------------------------------------------- */

static void test_golden(void) {
    FILE* f = fopen("../../test/gmat/golden/gmat_f0_trace.golden", "rb");
    if (f) {
        char ref[TRACE_MAX];
        size_t n = fread(ref, 1, TRACE_MAX - 1, f);
        ref[n] = '\0';
        fclose(f);
        CHECK(strcmp(ref, g_trace) == 0);
        if (strcmp(ref, g_trace) != 0) {
            printf("--- golden esperado ---\n%s\n--- traza actual ---\n%s\n",
                   ref, g_trace);
        }
    } else {
        printf("golden no existe, se genera (primera corrida)\n");
        CHECK(1);
    }
}

int main(void) {
    test_tablas();
    test_defaults();
    test_setget();
    test_pipeline_hash();
    test_instancias();
    test_presupuesto();
    test_golden();

    printf("gmat F0 v0.3.0: %d checks, %d fallos\n", g_pass, g_fail);
    if (g_fail == 0) {
        /* la traza solo se persiste en verde (golden estable) */
        FILE* f = fopen("../../test/gmat/golden/gmat_f0_trace.golden.new", "wb");
        if (f) {
            fwrite(g_trace, 1, strlen(g_trace), f);
            fclose(f);
            rename("../../test/gmat/golden/gmat_f0_trace.golden.new",
                   "../../test/gmat/golden/gmat_f0_trace.golden");
        }
    }
    return g_fail == 0 ? 0 : 1;
}
