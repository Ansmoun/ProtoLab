/* gsave — fuzz bajo gtest (F0): GT_Fuzz 100k ops LCG (techo F0 para los
 * 6 módulos críticos, roadmap), sombra clave a clave verificada en cada
 * op, defrag periódico, presupuesto duro del commit y golden byte a
 * byte del archivo final. Sin rand(). */
#include "gsave.h"
#include "../../modulos/gtest/src/gtest.h"

#include <stdio.h>
#include <string.h>

#define NKEYS 64
#define PATH "/tmp/gsave_oracle/fuzz.sav"

static GTTester* g_t;

#define CHECK(cond) GT_Check(g_t, !!(cond), #cond)

static char g_keys[NKEYS][8];

/* sombra */
static bool g_alive[NKEYS];
static int64_t g_vInt[NKEYS];
static double g_vFloat[NKEYS];
static bool g_vBool[NKEYS];
static char g_vStr[NKEYS][32];
static uint8_t g_vBytes[NKEYS][24];
static uint32_t g_lenBytes[NKEYS];

/* verifica una clave contra la sombra (o su ausencia); códigos de
 * fallo del fuzz: 1 set falló, 2 presencia/kind mal, 3 valor mal,
 * 4 iteración mal, 5 defrag mal */
static int verifica(int k) {
    const char* key = g_keys[k];
    if (GSv_HasKey(key) != g_alive[k]) return 2;
    if (!g_alive[k]) {
        if (GSv_GetKind(key) != GSV_KIND_NONE) return 2;
        return 0;
    }
    switch (GSv_GetKind(key)) {
    case GSV_KIND_BOOL:
        if (GSv_GetBool(key, !g_vBool[k]) != g_vBool[k]) return 3;
        break;
    case GSV_KIND_I64:
        if (GSv_GetInt(key, -999) != g_vInt[k]) return 3;
        break;
    case GSV_KIND_F64:
        if (GSv_GetFloat(key, -999.0) != g_vFloat[k]) return 3;
        break;
    case GSV_KIND_STR: {
        const char* s = GSv_GetString(key, "?");
        if (!s || strcmp(s, g_vStr[k]) != 0) return 3;
        break;
    }
    case GSV_KIND_BYTES: {
        uint8_t buf[24];
        uint32_t n = GSv_GetBytes(key, buf, sizeof buf);
        if (n != g_lenBytes[k]) return 3;
        if (n != 0 && memcmp(buf, g_vBytes[k], n) != 0) return 3;
        break;
    }
    default:
        return 2; /* kind desconocido */
    }
    return 0;
}

/* la iteración completa debe coincidir con la sombra, clave a clave */
static int verifica_todo(void) {
    int vivas = 0;
    for (int k = 0; k < NKEYS; k++)
        if (g_alive[k]) vivas++;
    if (GSv_KeyCount() != vivas) return 4;
    bool vistas[NKEYS] = {false};
    for (int i = 0; i < vivas; i++) {
        const char* k = GSv_KeyAt(i);
        if (!k) return 4;
        int idx = -1;
        for (int j = 0; j < NKEYS; j++)
            if (g_alive[j] && strcmp(g_keys[j], k) == 0) idx = j;
        if (idx < 0) return 4; /* clave iterada muerta en la sombra */
        vistas[idx] = true;
    }
    if (GSv_KeyAt(vivas) != NULL) return 4; /* fuera de rango: NULL */
    for (int k = 0; k < NKEYS; k++)
        if (g_alive[k] && !vistas[k]) return 4; /* viva sin iterar */
    return 0;
}

static int f_op(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)ud;
    uint32_t op = a % 100;
    int k = (int)(b % NKEYS);
    const char* key = g_keys[k];

    if (op < 45) { /* set de uno de los 5 tipos */
        uint32_t t = (b / NKEYS) % 5;
        int rc;
        switch (t) {
        case 0: {
            int64_t v = (int64_t)((a / 100) % 1000000) - 500000;
            rc = GSv_SetInt(key, v);
            if (rc != GSV_OK) return 1;
            g_alive[k] = true;
            g_vInt[k] = v;
            break;
        }
        case 1: {
            double v = (double)((a / 100) % 10000) / 128.0 - 39.0;
            rc = GSv_SetFloat(key, v);
            if (rc != GSV_OK) return 1;
            g_alive[k] = true;
            g_vFloat[k] = v;
            break;
        }
        case 2: {
            bool v = ((b / NKEYS) % 2) == 1;
            rc = GSv_SetBool(key, v);
            if (rc != GSV_OK) return 1;
            g_alive[k] = true;
            g_vBool[k] = v;
            break;
        }
        case 3: {
            char strbuf[32];
            snprintf(strbuf, sizeof strbuf, "s%u", (a / 100) % 100000);
            rc = GSv_SetString(key, strbuf);
            if (rc != GSV_OK) return 1;
            g_alive[k] = true;
            snprintf(g_vStr[k], sizeof g_vStr[k], "%s", strbuf);
            break;
        }
        default: {
            uint32_t len = (a / 100) % 25;
            for (uint32_t i = 0; i < len; i++)
                g_vBytes[k][i] = (uint8_t)((a >> (8 * (i % 4))) + i);
            rc = GSv_SetBytes(key, g_vBytes[k], len);
            if (rc != GSV_OK) return 1;
            g_alive[k] = true;
            g_lenBytes[k] = len;
            break;
        }
        }
    } else if (op < 60) { /* delete */
        GSv_DeleteKey(key);
        g_alive[k] = false;
    } else { /* verificar contra la sombra */
        return verifica(k);
    }

    if (caso % 2500 == 2499) { /* defrag periódico + verificación total */
        uint32_t reclamados = 0;
        if (GSv_Defrag(&reclamados) != GSV_OK) return 5;
        int rc = verifica_todo();
        if (rc != 0) return rc;
        if (GSv_GetStats()->bytes == 0 && GSv_KeyCount() > 0) return 5;
    }
    return 0;
}

int main(void) {
    g_t = GT_New("gsave fuzz");

    for (int k = 0; k < NKEYS; k++) snprintf(g_keys[k], 8, "k%02d", k);

    GSvConfig cfg = {0};
    cfg.path = PATH;
    cfg.integrity = GSV_INTEGRITY_MIRROR;
    /* presupuesto SIN fsync (contrato < 1 ms): el coste del disco
     * anfitrión con fsync no es reproducible, el del formato sí */
    cfg.syncWrites = 1;
    CHECK(GSv_Init(&cfg) == GSV_OK);
    GSv_Clear();

    GT_Fuzz(g_t, "gsave", 0x65A17Eu, 100000u, f_op, NULL);

    CHECK(verifica_todo() == 0);

    /* commit → apagón → load: la sombra debe sobrevivir EXACTA */
    double ms0 = GT_NowMs();
    CHECK(GSv_Commit() == GSV_OK);
    double msCommit = GT_NowMs() - ms0;
    GT_Budget(g_t, "Commit fuzz 64 claves (MIRROR)", msCommit, 1.0);

    /* golden byte a byte del archivo final (formato determinista) */
    FILE* f = fopen(PATH, "rb");
    CHECK(f != NULL);
    static uint8_t archivo[65536];
    size_t n = fread(archivo, 1, sizeof archivo, f);
    fclose(f);
    CHECK(n > 20);
    GT_Golden(g_t, "../../test/gsave/golden/fuzz_archivo_v1.bin", archivo, n);

    GSv_Shutdown();
    CHECK(GSv_Init(&cfg) == GSV_OK);
    CHECK(GSv_Load() == GSV_OK);
    CHECK(verifica_todo() == 0);
    GSv_Shutdown();

    GT_Summary(g_t);
    return GT_ExitCode(g_t);
}
