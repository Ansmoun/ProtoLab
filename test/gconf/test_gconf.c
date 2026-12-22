/* gconf — oráculo del módulo 17. Sin ventana, sin dependencias.
 *
 * Cubre: schema como ley (declarar es crear, duplicado = error), defaults,
 * validación en la frontera (clamp vs strict), presupuesto de schema,
 * INI de una pasada (roundtrip, comentarios, badLines, unknown), callbacks
 * de cambio con On/Off, Reset/ResetAll, overrides binarios roundtrip con
 * gsave en mente (solo lo no-default, error honesto ante ajuste no
 * declarado) y coste de dump+reload con 64 entradas.
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gconf.h"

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

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

/* ---------------- callbacks de prueba ---------------------------------- */

static char g_log[64];
static void cb_log(const char* nombre, void* ud) {
    (void)ud;
    size_t n = strlen(g_log);
    if (n > 0 && n + 1 < sizeof g_log) g_log[n++] = ' ';
    if (n + strlen(nombre) < sizeof g_log) {
        strcpy(g_log + n, nombre);
    }
}

static void reset_log(void) {
    g_log[0] = '\0';
}

/* ---------------- helpers de schema ------------------------------------ */

static void define_basico(void) {
    GC_Define("video.ancho", GC_INT, 1280, NULL, 320, 3840);
    GC_Define("video.alto", GC_INT, 720, NULL, 200, 2160);
    GC_Define("audio.volumen", GC_FLOAT, 0.8, NULL, 0.0, 1.0);
    GC_Define("audio.mute", GC_BOOL, 0, NULL, 0, 0);
    GC_Define("player.nombre", GC_STR, 0, "Jugador", 0, 0);
    GC_Define("video.vsync", GC_BOOL, 1, NULL, 0, 0);
}

/* ---------------- tests ------------------------------------------------- */

static void test_schema_como_ley(void) {
    GCConfig cfg;
    cfg.maxEntries = 4;
    cfg.mode = GC_MODE_CLAMP;
    CHECK(GC_Init(&cfg) == GC_OK);

    /* sin declaración no hay lectura: id -1 */
    CHECK(GC_Id("no.existe") == -1);

    CHECK(GC_Define("a", GC_INT, 1, NULL, 0, 10) == GC_OK);
    CHECK(GC_Define("b", GC_FLOAT, 0.5, NULL, 0, 1) == GC_OK);
    CHECK(GC_Define("c", GC_BOOL, 1, NULL, 0, 0) == GC_OK);
    CHECK(GC_Define("d", GC_STR, 0, "hola", 0, 0) == GC_OK);

    /* duplicado: error explícito, nunca silencio */
    CHECK(GC_Define("a", GC_INT, 2, NULL, 0, 10) == GC_ERR_ARG);

    /* presupuesto agotado: GC_ERR_FULL */
    CHECK(GC_Define("e", GC_INT, 0, NULL, 0, 1) == GC_ERR_FULL);

    /* nombre inválido */
    CHECK(GC_Define("", GC_INT, 0, NULL, 0, 1) == GC_ERR_ARG);
    CHECK(GC_Define(NULL, GC_INT, 0, NULL, 0, 1) == GC_ERR_ARG);

    /* ids estables: declaración = índice */
    CHECK(GC_Id("a") == 0 && GC_Id("d") == 3);
    CHECK(strcmp(GC_Name(1), "b") == 0);
    CHECK(GC_Type(3) == GC_STR);
    CHECK(GC_Name(99) == NULL);
    CHECK(GC_GetStats()->entries == 4);

    GC_Shutdown();
}

static void test_defaults(void) {
    GC_Init(NULL); /* defectos: 64 entradas, clamp */
    define_basico();
    int a = GC_Id("video.ancho");
    int v = GC_Id("audio.volumen");
    int m = GC_Id("audio.mute");
    int n = GC_Id("player.nombre");
    int vs = GC_Id("video.vsync");

    CHECK(GC_GetInt(a, -1) == 1280);
    CHECK(GC_GetFloat(v, -1.0) == 0.8);
    CHECK(GC_GetBool(m, true) == false);
    CHECK(GC_GetBool(vs, false) == true);
    CHECK(strcmp(GC_GetStr(n, "?"), "Jugador") == 0);
    CHECK(!GC_IsOverridden(a));

    /* defaults del schema tras Reset */
    CHECK(GC_SetInt(a, 800) == GC_OK);
    CHECK(GC_GetInt(a, -1) == 800);
    CHECK(GC_IsOverridden(a));
    CHECK(GC_Reset(a) == GC_OK);
    CHECK(GC_GetInt(a, -1) == 1280);
    CHECK(!GC_IsOverridden(a));
    CHECK(GC_Reset(-1) == GC_ERR_NOT_FOUND);

    GC_Shutdown();
}

static void test_tipos_y_frontera_clamp(void) {
    GC_Init(NULL);
    define_basico();
    int a = GC_Id("video.ancho");
    int v = GC_Id("audio.volumen");
    int n = GC_Id("player.nombre");

    /* tipo equivocado: GC_ERR_TYPE, el valor no cambia */
    CHECK(GC_SetFloat(a, 1.5) == GC_ERR_TYPE);
    CHECK(GC_SetInt(v, 1) == GC_ERR_TYPE);
    CHECK(GC_SetStr(a, "x") == GC_ERR_TYPE);
    CHECK(GC_GetInt(a, -1) == 1280);

    /* clamp: satura al límite (defecto, estilo consolas retro) */
    CHECK(GC_SetInt(a, 9999) == GC_OK);
    CHECK(GC_GetInt(a, -1) == 3840);
    CHECK(GC_SetInt(a, 1) == GC_OK);
    CHECK(GC_GetInt(a, -1) == 320);
    CHECK(GC_SetFloat(v, 2.0) == GC_OK);
    CHECK(GC_GetFloat(v, -1) == 1.0);
    CHECK(GC_SetFloat(v, -5.0) == GC_OK);
    CHECK(GC_GetFloat(v, -1) == 0.0);

    /* string: tope de presupuesto honesto */
    char largo[GC_MAX_STR + 8];
    memset(largo, 'x', sizeof largo - 1);
    largo[sizeof largo - 1] = '\0';
    CHECK(GC_SetStr(n, largo) == GC_ERR_REJECT);
    CHECK(GC_SetStr(n, NULL) == GC_ERR_ARG);
    CHECK(strcmp(GC_GetStr(n, "?"), "Jugador") == 0);

    /* ids fuera de rango */
    CHECK(GC_SetInt(-1, 5) == GC_ERR_NOT_FOUND);
    CHECK(GC_SetInt(99, 5) == GC_ERR_NOT_FOUND);
    CHECK(GC_GetInt(99, 42) == 42);

    GC_Shutdown();
}

static void test_modo_strict(void) {
    GCConfig cfg;
    cfg.maxEntries = 0;
    cfg.mode = GC_MODE_STRICT;
    GC_Init(&cfg);
    CHECK(GC_Define("v", GC_INT, 50, NULL, 0, 100) == GC_OK);
    int id = GC_Id("v");

    CHECK(GC_SetInt(id, 100) == GC_OK);
    CHECK(GC_GetInt(id, -1) == 100);
    CHECK(GC_SetInt(id, 101) == GC_ERR_REJECT);
    CHECK(GC_GetInt(id, -1) == 100); /* el rechazo no toca el valor */
    CHECK(GC_SetInt(id, -1) == GC_ERR_REJECT);

    GC_Shutdown();
}

static void test_callbacks(void) {
    GC_Init(NULL);
    define_basico();
    reset_log();
    int a = GC_Id("video.ancho");
    int n = GC_Id("player.nombre");

    int wA = GC_OnChange("video.ancho", cb_log, NULL);
    int wN = GC_OnChange("player.nombre", cb_log, NULL);
    CHECK(wA >= 0 && wN >= 0);
    CHECK(GC_OnChange("no.declarado", cb_log, NULL) == -1);

    CHECK(GC_SetInt(a, 1920) == GC_OK);
    CHECK(GC_SetStr(n, "Ana") == GC_OK);
    CHECK(strcmp(g_log, "video.ancho player.nombre") == 0);

    /* Off: el callback muere, el valor queda y nada se notifica */
    CHECK(GC_OffChange(wA) == GC_OK);
    reset_log();
    CHECK(GC_SetInt(a, 640) == GC_OK);
    CHECK(g_log[0] == '\0');
    CHECK(GC_GetInt(a, -1) == 640);
    CHECK(GC_OffChange(99) == GC_ERR_NOT_FOUND);

    /* Reset notifica solo a los watchers activos (wA está apagado) */
    reset_log();
    CHECK(GC_Reset(a) == GC_OK);
    CHECK(g_log[0] == '\0');

    /* ResetAll notifica a los activos: player.nombre sigue vivo */
    reset_log();
    GC_ResetAll();
    CHECK(strcmp(g_log, "player.nombre") == 0);

    GC_Shutdown();
}

static void test_ini_roundtrip(void) {
    GC_Init(NULL);
    define_basico();
    int a = GC_Id("video.ancho");
    int v = GC_Id("audio.volumen");
    int m = GC_Id("audio.mute");
    int n = GC_Id("player.nombre");

    CHECK(GC_SetInt(a, 1920) == GC_OK);
    CHECK(GC_SetFloat(v, 0.25) == GC_OK);
    CHECK(GC_SetBool(m, true) == GC_OK);
    CHECK(GC_SetStr(n, "BRAVO") == GC_OK);

    static char buf[2048];
    uint32_t len = GC_DumpText(buf, sizeof buf);
    CHECK(len > 0);
    CHECK(strstr(buf, "video.ancho = 1920") != NULL);
    CHECK(strstr(buf, "player.nombre = \"BRAVO\"") != NULL);

    /* reset total y recarga: el INI restaura la sesión */
    GC_ResetAll();
    CHECK(GC_GetInt(a, -1) == 1280);
    CHECK(GC_ReloadText(buf) == GC_OK);
    CHECK(GC_GetInt(a, -1) == 1920);
    CHECK(GC_GetFloat(v, -1) == 0.25);
    CHECK(GC_GetBool(m, false) == true);
    CHECK(strcmp(GC_GetStr(n, "?"), "BRAVO") == 0);

    /* texto de la era: comentarios, espacios, comillas, # y ; */
    static const char* ini =
        "# ajustes de usuario\n"
        "; generado a mano\n"
        "  video.ancho   =  800  \n"
        "audio.mute = 0\n"
        "player.nombre = \"Con espacios\"\n"
        "video.vsync = true\n";
    CHECK(GC_ReloadText(ini) == GC_OK);
    CHECK(GC_GetInt(a, -1) == 800);
    CHECK(GC_GetBool(m, false) == false);
    CHECK(strcmp(GC_GetStr(n, "?"), "Con espacios") == 0);
    CHECK(GC_Id("video.vsync") >= 0 &&
          GC_GetBool(GC_Id("video.vsync"), false) == true);

    /* líneas malas y claves desconocidas: se cuentan, no abortan */
    static const char* sucio =
        "video.ancho = abc\n"
        "= sin clave\n"
        "claveFantasma = 1\n"
        "video.alto = 1080\n";
    CHECK(GC_ReloadText(sucio) == GC_OK);
    const GCStats* st = GC_GetStats();
    CHECK(st->badLines == 2);
    CHECK(st->unknown == 1);
    CHECK(GC_GetInt(a, -1) == 800); /* la mala no tocó el valor */
    CHECK(GC_GetInt(GC_Id("video.alto"), -1) == 1080);
    CHECK(st->reloads >= 2);

    /* entrada rota sin '=' */
    CHECK(GC_ReloadText("una linea suelta") == GC_OK);
    CHECK(GC_GetStats()->badLines == 1);

    /* buffer demasiado pequeño para el dump: 0 honesto */
    char mini[8];
    CHECK(GC_DumpText(mini, sizeof mini) == 0);

    /* argumentos nulos */
    CHECK(GC_ReloadText(NULL) == GC_ERR_ARG);

    GC_Shutdown();
}

static void test_overrides_binarios(void) {
    GC_Init(NULL);
    define_basico();
    int a = GC_Id("video.ancho");
    int v = GC_Id("audio.volumen");
    int m = GC_Id("audio.mute");
    int n = GC_Id("player.nombre");

    /* solo lo no-default va al bloque */
    static uint8_t blob[1024];
    CHECK(GC_DumpOverrides(blob, sizeof blob) > 0);
    GC_ResetAll();
    CHECK(GC_DumpOverrides(blob, sizeof blob) == 4); /* vacío: solo cabecera */

    CHECK(GC_SetInt(a, 2560) == GC_OK);
    CHECK(GC_SetFloat(v, 0.125) == GC_OK);
    CHECK(GC_SetBool(m, true) == GC_OK);
    CHECK(GC_SetStr(n, "sava") == GC_OK);
    uint32_t len = GC_DumpOverrides(blob, sizeof blob);
    CHECK(len > 0 && len < 128); /* compacto: presupuesto de gsave */

    /* roundtrip exacto */
    GC_ResetAll();
    CHECK(GC_GetInt(a, -1) == 1280);
    CHECK(GC_LoadOverrides(blob, len) == GC_OK);
    CHECK(GC_GetInt(a, -1) == 2560);
    CHECK(GC_GetFloat(v, -1) == 0.125);
    CHECK(GC_GetBool(m, false) == true);
    CHECK(strcmp(GC_GetStr(n, "?"), "sava") == 0);
    CHECK(GC_IsOverridden(a) && GC_IsOverridden(v));
    CHECK(!GC_IsOverridden(GC_Id("video.alto")));

    /* ajuste no declarado en el bloque: error honesto, el schema manda */
    static uint8_t roto[64];
    roto[0] = 1;
    roto[4] = 13;
    memcpy(roto + 5, "claveFantasma", 13);
    roto[18] = 4;
    memcpy(roto + 19, "1234", 4);
    CHECK(GC_LoadOverrides(roto, 23) == GC_ERR_ARG);

    /* buffer demasiado pequeño: 0, nunca escribió de más */
    uint8_t chico[8];
    CHECK(GC_DumpOverrides(chico, sizeof chico) == 0);

    GC_Shutdown();
}

static void test_coste(void) {
    GCConfig cfg;
    cfg.maxEntries = 128;
    cfg.mode = GC_MODE_CLAMP;
    CHECK(GC_Init(&cfg) == GC_OK);
    char nombre[32];
    for (int i = 0; i < 64; i++) {
        snprintf(nombre, sizeof nombre, "mod%02d.int", i);
        GC_Define(nombre, GC_INT, i, NULL, 0, 1000);
        snprintf(nombre, sizeof nombre, "mod%02d.str", i);
        GC_Define(nombre, GC_STR, 0, "val", 0, 0);
    }
    for (int i = 0; i < 64; i++) {
        snprintf(nombre, sizeof nombre, "mod%02d.int", i);
        GC_SetInt(GC_Id(nombre), i * 3);
    }

    static char ini[8192];
    static uint8_t blob[4096];
    const int REPS = 2000;
    double t0 = now_ms();
    for (int i = 0; i < REPS; i++) {
        GC_DumpText(ini, sizeof ini);
        GC_ReloadText(ini);
    }
    double msIni = (now_ms() - t0) / REPS;

    t0 = now_ms();
    for (int i = 0; i < REPS; i++) {
        uint32_t len = GC_DumpOverrides(blob, sizeof blob);
        GC_LoadOverrides(blob, len);
    }
    double msBin = (now_ms() - t0) / REPS;

    printf("coste 64 ajustes: INI dump+reload = %.4f ms, binario = %.4f ms\n",
           msIni, msBin);
#ifdef __SANITIZE_ADDRESS__
    double presupuesto = 0.05 * 20.0; /* instrumentado mide mas; contrato = binario real */
#else
    double presupuesto = 0.05;
#endif
    CHECK(msIni <= presupuesto);
    CHECK(msBin <= presupuesto);

    GC_Shutdown();
}

static void test_reinit_limpio(void) {
    GC_Init(NULL);
    define_basico();
    CHECK(GC_SetInt(GC_Id("video.ancho"), 42) == GC_OK);
    GC_Init(NULL); /* reinicio: schema a cero, sin fugas de estado */
    CHECK(GC_GetStats()->entries == 0);
    CHECK(GC_Id("video.ancho") == -1);
    GC_Shutdown();
    CHECK(GC_Id("x") == -1);
    CHECK(GC_Define("x", GC_INT, 0, NULL, 0, 1) == GC_ERR_ARG);
}

int main(void) {
    test_schema_como_ley();
    test_defaults();
    test_tipos_y_frontera_clamp();
    test_modo_strict();
    test_callbacks();
    test_ini_roundtrip();
    test_overrides_binarios();
    test_coste();
    test_reinit_limpio();

    printf("\ngconf oráculo: %d pasan, %d fallan\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
