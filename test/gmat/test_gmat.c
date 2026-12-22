/* gmat — oráculo del módulo. Sin ventana, sin dependencias.
 *
 * Cubre: init y registro (duplicado, offset fuera de rango), material
 * por defecto y Find fallido, coverage derivado del estado (perforado
 * en el pase opaco, mezcla en la transparente), orden de clases con
 * offset fino, sort estable por profundidad invertida, cache de estado
 * (Walk cuenta transiciones reales), OOM de cola, y GOLDEN ESPEJO del
 * orden de dibujo con 3 materiales + decal + default.
 */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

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

#define TRACE_MAX 4096
static char g_trace[TRACE_MAX];

static void trace_add(const char* fmt, ...) {
    char line[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    size_t n = strlen(g_trace);
    if (n + strlen(line) + 2 < TRACE_MAX) {
        if (n > 0) g_trace[n++] = '\n';
        strcpy(g_trace + n, line);
    }
}

#define MAX_MATS 8
static GMatDef mats[MAX_MATS];
static int nexts[MAX_MATS];
static char names[MAX_MATS * (GMAT_MAX_NAME + 1)];
static uint64_t keys[256], tmp_keys[256];
static uint16_t idxs[256], tmp_idxs[256];

/* 3 materiales + decal: opaco, perforado (alpha-ref), translúcido. */
static void setup(GMatSystem* s) {
    CHECK(GMAT_Init(s, mats, MAX_MATS, names, sizeof names, nexts) == GMAT_OK);
    CHECK(strcmp(GMAT_Get(s, 0)->name, "default") == 0);

    GMatDef d;
    memset(&d, 0, sizeof d);
    d.name = "pared";
    d.cls = GMAT_CL_OPAQUE;
    d.state.depth_write = true;
    d.state.cull_back = true;
    d.shader_id = 11;
    CHECK(GMAT_Register(s, &d, NULL) == GMAT_OK);

    d.name = "valla";
    d.state.alpha_ref = 0.5f; /* perforado: pase opaco con test */
    d.shader_id = 12;
    CHECK(GMAT_Register(s, &d, NULL) == GMAT_OK);

    d.name = "cristal";
    d.state.alpha_ref = 0.0f;
    d.state.blend = true; /* mezcla: cola transparente */
    d.state.depth_write = false;
    d.shader_id = 13;
    CHECK(GMAT_Register(s, &d, NULL) == GMAT_OK);

    d.name = "decal";
    d.state.blend = false;
    d.state.depth_write = false;
    d.cls = GMAT_CL_DECAL;
    d.sort_off = 2;
    d.shader_id = 14;
    CHECK(GMAT_Register(s, &d, NULL) == GMAT_OK);
}

static void test_registration(void) {
    GMatSystem s;
    setup(&s);

    CHECK(GMAT_Find(&s, "cristal") == 3);
    CHECK(GMAT_Find(&s, "no_existe") == -1);
    CHECK(GMAT_DefaultId(&s) == 0);

    GMatDef d;
    memset(&d, 0, sizeof d);
    d.name = "pared"; /* duplicado */
    d.cls = GMAT_CL_OPAQUE;
    CHECK(GMAT_Register(&s, &d, NULL) == GMAT_ERR_DUP);

    d.name = "malo";
    d.sort_off = 9; /* fuera de [-8,7] */
    CHECK(GMAT_Register(&s, &d, NULL) == GMAT_ERR_ARG);
}

static void test_order(void) {
    GMatSystem s;
    setup(&s);
    GMAT_QueueInit(&s, keys, idxs, tmp_keys, tmp_idxs, 256);

    /* envío desordenado a propósito */
    GMAT_Submit(&s, GMAT_Find(&s, "cristal"), 0.5f, GMAT_SORT_DEPTH, 0);
    GMAT_Submit(&s, GMAT_Find(&s, "pared"), 0.5f, GMAT_SORT_SEQ, 1);
    GMAT_Submit(&s, GMAT_Find(&s, "decal"), 0.5f, GMAT_SORT_SEQ, 2);
    GMAT_Submit(&s, GMAT_Find(&s, "valla"), 0.5f, GMAT_SORT_SEQ, 3);
    GMAT_Submit(&s, GMAT_Find(&s, "cristal"), 0.2f, GMAT_SORT_DEPTH, 4);
    GMAT_Submit(&s, 99, 0.0f, GMAT_SORT_SEQ, 5); /* id inválido */
    GMAT_Sort(&s);

    trace_add("orden:");
    for (int i = 0; i < GMAT_QueueCount(&s); i++) {
        int id = GMAT_QueueMat(&s, i);
        trace_add("  %s", GMAT_Get(&s, id)->name);
    }

    /* cambios de estado: pared y valla comparten clase distinta de
       estado (valla tiene alpha_ref ⇒ hash distinto); el walk cuenta
       las transiciones reales. */
    int draws = GMAT_Walk(&s);
    trace_add("draws %d cambios %u", draws,
              (unsigned)GMAT_Stats(&s)->state_changes);
}

static void test_estabilidad_and_oom(void) {
    GMatSystem s;
    setup(&s);
    GMAT_QueueInit(&s, keys, idxs, tmp_keys, tmp_idxs, 4);

    /* misma profundidad y clase: el sort debe respetar la secuencia */
    for (uint32_t i = 0; i < 4; i++) {
        GMAT_Submit(&s, 1, 0.25f, GMAT_SORT_SEQ, 100 - i);
    }
    GMAT_Sort(&s);
    CHECK(GMAT_QueueKey(&s, 0) < GMAT_QueueKey(&s, 1));
    CHECK(GMAT_QueueKey(&s, 1) < GMAT_QueueKey(&s, 2));

    CHECK(GMAT_Submit(&s, 1, 0.0f, GMAT_SORT_SEQ, 1) == GMAT_ERR_FULL);
    CHECK(GMAT_Stats(&s)->ooms == 1);
}

int main(void) {
    test_registration();
    test_order();
    test_estabilidad_and_oom();

#ifdef GMAT_GEN_GOLDEN
    FILE* out = fopen("../../test/gmat/golden/gmat_trace.golden", "w");
    if (!out) {
        printf("FAIL golden: no se puede escribir el golden\n");
        return 1;
    }
    fputs(g_trace, out);
    fclose(out);
    printf("golden regenerado\n");
    return 0;
#else

    FILE* f = fopen("../../test/gmat/golden/gmat_trace.golden", "r");
    if (!f) {
        printf("FAIL golden: no existe ../../test/gmat/golden/gmat_trace.golden\n");
        g_fail++;
    } else {
        char golden[TRACE_MAX];
        size_t n = fread(golden, 1, sizeof golden - 1, f);
        golden[n] = '\0';
        fclose(f);
        if (strcmp(golden, g_trace) != 0) {
            printf("FAIL golden espejo: la traza difiere\n");
            printf("--- esperado ---\n%s\n--- obtenido ---\n%s\n",
                   golden, g_trace);
            g_fail++;
        } else {
            g_pass++;
        }
    }

    printf("gmat oracle: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
#endif /* GMAT_GEN_GOLDEN */
}
