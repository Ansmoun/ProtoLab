/* gsave — fuzz DETERMINISTA del núcleo clave-valor: LCG con semilla fija,
 * 20 000 ops mixtas (set/delete/verificación) sobre 64 claves, invariantes
 * contra una sombra en cada op, defrag periódico, y ciclo commit→apagón→
 * load al final que debe reproducir la sombra EXACTA. Sin rand(). */
#include "gsave.h"

#include <stdio.h>
#include <string.h>

#define NKEYS 64
#define NOPS 20000
#define PATH "build/fuzz.sav"

static int g_total, g_fallan;

#define CHECK(cond)                                                       \
    do {                                                                  \
        g_total++;                                                        \
        if (!(cond)) {                                                    \
            g_fallan++;                                                   \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);        \
        }                                                                 \
    } while (0)

static char g_keys[NKEYS][8];

/* sombra */
static bool g_alive[NKEYS];
static int64_t g_vInt[NKEYS];
static double g_vFloat[NKEYS];
static bool g_vBool[NKEYS];
static char g_vStr[NKEYS][32];
static uint8_t g_vBytes[NKEYS][24];
static uint32_t g_lenBytes[NKEYS];

static uint32_t g_lcg;

static uint32_t rnd(uint32_t n) {
    g_lcg = g_lcg * 1103515245u + 12345u;
    return (g_lcg >> 8) % n;
}

/* verifica una clave contra la sombra (o su ausencia) */
static void verifica(int k) {
    char* key = g_keys[k];
    CHECK(GSv_HasKey(key) == g_alive[k]);
    if (!g_alive[k]) {
        CHECK(GSv_GetKind(key) == 0); /* sin clave: kind vacío */
        return;
    }
    switch (GSv_GetKind(key)) {
        case 3: CHECK(GSv_GetInt(key, -999) == g_vInt[k]); break;
        case 4: {
            double d = GSv_GetFloat(key, -999.0);
            CHECK(d == g_vFloat[k]);
            break;
        }
        case 2: CHECK(GSv_GetBool(key, !g_vBool[k]) == g_vBool[k]); break;
        case 5: {
            const char* s = GSv_GetString(key, "?");
            CHECK(s && strcmp(s, g_vStr[k]) == 0);
            break;
        }
        case 6: {
            uint8_t buf[24];
            uint32_t n = GSv_GetBytes(key, buf, sizeof buf);
            CHECK(n == g_lenBytes[k]);
            CHECK(n == 0 || memcmp(buf, g_vBytes[k], n) == 0);
            break;
        }
        default: CHECK(0); /* kind desconocido */
    }
}

/* la iteración completa debe coincidir con la sombra, clave a clave */
static void verifica_todo(void) {
    int vivas = 0;
    for (int k = 0; k < NKEYS; k++)
        if (g_alive[k]) vivas++;
    CHECK(GSv_KeyCount() == vivas);
    bool vistas[NKEYS] = {false};
    for (int i = 0; i < vivas; i++) {
        const char* k = GSv_KeyAt(i);
        CHECK(k != NULL);
        if (!k) return;
        int idx = -1;
        for (int j = 0; j < NKEYS; j++)
            if (g_alive[j] && strcmp(g_keys[j], k) == 0) idx = j;
        CHECK(idx >= 0);    /* toda clave iterada está viva en la sombra */
        if (idx >= 0) vistas[idx] = true;
    }
    CHECK(GSv_KeyAt(vivas) == NULL); /* fuera de rango: NULL */
    for (int k = 0; k < NKEYS; k++)
        if (g_alive[k]) CHECK(vistas[k]); /* ninguna viva sin iterar */
}

int main(void) {
    printf("== gsave — fuzz determinista (20k ops, semilla fija) ==\n\n");

    for (int k = 0; k < NKEYS; k++) snprintf(g_keys[k], 8, "k%02d", k);

    GSvConfig cfg = {0};
    cfg.path = PATH;
    cfg.integrity = GSV_INTEGRITY_MIRROR;
    CHECK(GSv_Init(&cfg) == GSV_OK);
    GSv_Clear();

    g_lcg = 20261215u;
    char strbuf[32];
    for (int op = 0; op < NOPS; op++) {
        uint32_t r = rnd(100);
        int k = (int)rnd(NKEYS);
        if (r < 45) {
            uint32_t t = rnd(5);
            if (t == 0) {
                int64_t v = (int64_t)rnd(1000000) - 500000;
                CHECK(GSv_SetInt(g_keys[k], v) == GSV_OK);
                g_alive[k] = true;
                g_vInt[k] = v;
            } else if (t == 1) {
                double v = (double)rnd(10000) / 128.0 - 39.0;
                CHECK(GSv_SetFloat(g_keys[k], v) == GSV_OK);
                g_alive[k] = true;
                g_vFloat[k] = v;
            } else if (t == 2) {
                bool v = rnd(2) == 1;
                CHECK(GSv_SetBool(g_keys[k], v) == GSV_OK);
                g_alive[k] = true;
                g_vBool[k] = v;
            } else if (t == 3) {
                snprintf(strbuf, 32, "s%u", rnd(100000));
                CHECK(GSv_SetString(g_keys[k], strbuf) == GSV_OK);
                g_alive[k] = true;
                strncpy(g_vStr[k], strbuf, 32);
                g_vStr[k][31] = 0;
            } else {
                uint32_t len = rnd(25);
                for (uint32_t i = 0; i < len; i++)
                    g_vBytes[k][i] = (uint8_t)rnd(256);
                CHECK(GSv_SetBytes(g_keys[k], g_vBytes[k], len) == GSV_OK);
                g_alive[k] = true;
                g_lenBytes[k] = len;
            }
        } else if (r < 60) {
            GSv_DeleteKey(g_keys[k]);
            g_alive[k] = false;
        } else {
            verifica(k);
        }
        if (op % 2500 == 2499) {
            uint32_t reclamados = 0;
            CHECK(GSv_Defrag(&reclamados) == GSV_OK);
            verifica_todo(); /* el defrag NO puede romper nada */
            const GSvStats* st = GSv_GetStats();
            CHECK(st->bytes > 0); /* arena viva coherente tras defrag */
        }
    }
    verifica_todo();

    /* commit → apagón → load: la sombra debe sobrevivir EXACTA */
    CHECK(GSv_Commit() == GSV_OK);
    GSv_Shutdown();
    CHECK(GSv_Init(&cfg) == GSV_OK);
    CHECK(GSv_Load() == GSV_OK);
    verifica_todo();

    GSv_Shutdown();
    printf("\nfuzz (gsave): %d pasan, %d fallan\n", g_total - g_fallan,
           g_fallan);
    return g_fallan ? 1 : 0;
}
