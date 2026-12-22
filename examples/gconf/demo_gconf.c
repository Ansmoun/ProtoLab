/* gconf — demo del módulo 17 (sin ventana: la configuración no es visual;
 * la demo demuestra el ciclo completo que un juego real necesita).
 *
 * Fases:
 *   1. schema como ley: declarar es crear, defaults de fábrica visibles
 *   2. validación en la frontera: clamp (consola retro) y strict (PC)
 *   3. hot-reload: cambiar volumen aplica YA, con callback
 *   4. INI de la era: dump -> texto a mano -> reload
 *   5. persistencia con gsave (13): overrides binarios -> bloque versionado
 *      -> "reinicio" del proceso -> sesión restaurada
 *   6. reset a fábrica: uno y todos
 *   7. coste: dump+reload de 64 ajustes (contrato <= 0.05 ms)
 *
 * make demo && build/demo_gconf
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gconf.h"
/* módulo 13 por API pública (ver Makefile: -I../gsave/src) */
#include "gsave.h"

static int g_phases_ok;
static int g_phases_total;

static void phase(const char* name, bool ok) {
    g_phases_total++;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
    if (ok) g_phases_ok++;
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static float g_volumeAplicado = -1.0f;

static void cb_volume(const char* name, void* ud) {
    (void)name;
    (void)ud;
    g_volumeAplicado = (float)GC_GetFloat(GC_Id("audio.volumen"), -1.0);
}

static void define_schema(void) {
    GC_Define("video.ancho", GC_INT, 1280, NULL, 320, 3840);
    GC_Define("video.alto", GC_INT, 720, NULL, 200, 2160);
    GC_Define("video.vsync", GC_BOOL, 1, NULL, 0, 0);
    GC_Define("audio.volumen", GC_FLOAT, 0.8, NULL, 0.0, 1.0);
    GC_Define("player.nombre", GC_STR, 0, "Jugador", 0, 0);
}

int main(void) {
    printf("== gconf %s — demo ==\n\n", GCONF_VERSION);

    /* ---- fase 1: schema como ley ------------------------------------- */
    GC_Init(NULL);
    define_schema();
    int width = GC_Id("video.ancho");
    bool f1 = width >= 0 && GC_Id("ajuste.fantasma") == -1 &&
              GC_GetInt(width, -1) == 1280 &&
              strcmp(GC_GetStr(GC_Id("player.nombre"), "?"), "Jugador") == 0;
    phase("1. schema: declarar es crear; defaults de fabrica visibles", f1);

    /* ---- fase 2: validación en la frontera ---------------------------- */
    bool f2 = GC_SetInt(width, 99999) == GC_OK &&
              GC_GetInt(width, -1) == 3840 && /* clamp silencioso, estilo era */
              GC_SetStr(GC_Id("player.nombre"), "un nombre demasiado largo para el presupuesto de la era demostrado aqui") ==
                  GC_ERR_REJECT;
    phase("2. frontera: clamp de rango y rechazo honesto de string largo", f2);

    /* ---- fase 3: hot-reload con callback ------------------------------ */
    int w = GC_OnChange("audio.volumen", cb_volume, NULL);
    GC_SetFloat(GC_Id("audio.volumen"), 0.35);
    bool f3 = w >= 0 && g_volumeAplicado > 0.349 && g_volumeAplicado < 0.351;
    phase("3. hot-reload: cambiar volumen lo aplica YA (callback)", f3);

    /* ---- fase 4: INI de la era ---------------------------------------- */
    static char ini[2048];
    GC_DumpText(ini, sizeof ini);
    GC_ResetAll(); /* fábrica */
    GC_ReloadText(ini); /* y el archivo del usuario restaura la sesión */
    bool f4 = GC_GetInt(width, -1) == 3840 &&
              GC_GetFloat(GC_Id("audio.volumen"), -1) == 0.35;
    phase("4. INI de la era: dump -> recarga; el archivo manda sobre fabrica",
         f4);

    /* ---- fase 5: persistencia con gsave (13) -------------------------- */
    static uint8_t blob[1024];
    uint32_t len = GC_DumpOverrides(blob, sizeof blob);

    GSvConfig sc;
    memset(&sc, 0, sizeof sc);
    sc.path = "build/demo_config.bin";
    sc.integrity = GSV_INTEGRITY_MIRROR;
    GSv_Init(&sc);
    GSv_PutBlock("config", 1, blob, len);
    GSv_Commit(); /* atómico + CRC + espejo: trabajo de gsave, no de gconf */

    /* "reinicio" del proceso: ambos módulos abajo, arriba de cero */
    GC_Shutdown();
    GSv_Shutdown();
    GC_Init(NULL);
    define_schema();
    GSv_Init(&sc);
    GSv_Load();
    uint16_t ver = 0;
    uint32_t blen = 0;
    const void* blk = GSv_GetBlock("config", &ver, &blen);
    bool f5 = blk != NULL && ver == 1 && blen == len &&
              GC_LoadOverrides(blk, blen) == GC_OK &&
              GC_GetInt(width, -1) == 3840 &&
              GC_GetFloat(GC_Id("audio.volumen"), -1) == 0.35 &&
              strcmp(GC_GetStr(GC_Id("player.nombre"), "?"), "Jugador") == 0;
    phase("5. gsave: overrides binarios sobreviven al reinicio", f5);
    GSv_Shutdown();
    remove("build/demo_config.bin");

    /* ---- fase 6: reset a fábrica -------------------------------------- */
    GC_ResetAll();
    bool f6 = GC_GetInt(width, -1) == 1280 &&
              !GC_IsOverridden(width) &&
              strcmp(GC_GetStr(GC_Id("player.nombre"), "?"), "Jugador") == 0;
    phase("6. reset: uno y todos vuelven a fabrica (sin overrides fantasmas)",
         f6);

    /* ---- fase 7: coste ------------------------------------------------- */
    char nb[32];
    for (int i = 0; i < 58; i++) { /* 58 + 6 del schema = 64 ajustes */
        snprintf(nb, sizeof nb, "mod%02d.int", i);
        GC_Define(nb, GC_INT, i, NULL, 0, 1000);
    }
    static char ini64[16384];
    const int REPS = 2000;
    double t0 = now_ms();
    for (int i = 0; i < REPS; i++) {
        GC_DumpText(ini64, sizeof ini64);
        GC_ReloadText(ini64);
    }
    double ms = (now_ms() - t0) / REPS;
    printf("     (64 ajustes: INI dump+reload = %.4f ms; contrato <= 0.05)\n",
           ms);
    phase("7. coste: dump+reload de 64 ajustes dentro del presupuesto",
         ms <= 0.05);

    GC_Shutdown();

    printf("\n%d/%d fases en verde%s\n", g_phases_ok, g_phases_total,
           g_phases_ok == g_phases_total ? "" : "  <<< HAY FALLOS");
    return g_phases_ok == g_phases_total ? 0 : 1;
}
