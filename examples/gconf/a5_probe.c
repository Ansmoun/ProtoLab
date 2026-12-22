/* a5_sonda.c — criterio A5 del MANIFIESTO-PARIDAD: cvar set+persist+reload.
 * Solo APIs públicas de gconf (GC_*) y gsave (GSv_*): el juego define
 * cvars, los cambia (set), los PERSISTE a disco vía bloques de gsave,
 * reinicia AMBOS módulos de verdad y los RECARGA del disco con valores
 * exactos y callback de cambio. Determinista: sin rand, sin reloj. */
#include "../../modules/gconf/src/gconf.h"
#include "../../modules/gsave/src/gsave.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SAVE_PATH "/tmp/a5_gsave.bin"

static int cambios;

static void on_change(const char* nombre, void* ud)
{
    (void)ud;
    cambios++;
    printf("cambio: %s\n", nombre);
}

static void definir_schema(void)
{
    GCResult r;
    r = GC_Define("volumen", GC_FLOAT, 0.8, NULL, 0.0, 1.0);
    if (r != GC_OK)
        printf("FALLO define volumen: %d\n", r);
    r = GC_Define("dificultad", GC_INT, 2, NULL, 0, 4);
    if (r != GC_OK)
        printf("FALLO define dificultad: %d\n", r);
    r = GC_Define("pantalla_completa", GC_BOOL, 0, NULL, 0, 0);
    if (r != GC_OK)
        printf("FALLO define pantalla_completa: %d\n", r);
    r = GC_Define("nombre_jugador", GC_STR, 0, "jugador", 0, 0);
    if (r != GC_OK)
        printf("FALLO define nombre_jugador: %d\n", r);
}

int main(void)
{
    GCConfig gc = { 0, GC_MODE_STRICT };
    GSvConfig gs = { SAVE_PATH, GSV_INTEGRITY_MIRROR, 0, 0, 0, 1, 0 };

    if (system("rm -f " SAVE_PATH "*") != 0) {
    }

    /* ---------- sesión 1: set de cvars ---------- */
    if (GC_Init(&gc) != GC_OK || GSv_Init(&gs) != GSV_OK)
        return 2;
    definir_schema();
    GC_OnChange("volumen", on_change, NULL);
    GC_OnChange("dificultad", on_change, NULL);

    printf("-- set (override del usuario)\n");
    GC_SetFloat(GC_Id("volumen"), 0.45);
    GC_SetInt(GC_Id("dificultad"), 4);
    GC_SetBool(GC_Id("pantalla_completa"), true);
    GC_SetStr(GC_Id("nombre_jugador"), "alfa");
    printf("valores: vol=%.2f dif=%lld fs=%d nombre=%s overrides=%u\n",
           GC_GetFloat(GC_Id("volumen"), -1),
           (long long)GC_GetInt(GC_Id("dificultad"), -1),
           (int)GC_GetBool(GC_Id("pantalla_completa"), false),
           GC_GetStr(GC_Id("nombre_jugador"), "?"),
           (unsigned)GC_GetStats()->overridden);

    /* ---------- persist: overrides -> bloque gsave -> disco ---------- */
    printf("-- persist\n");
    uint8_t blob[512];
    uint32_t n = GC_DumpOverrides(blob, sizeof(blob));
    if (n == 0)
        printf("FALLO dump\n");
    if (GSv_PutBlock("config", 1, blob, n) != GSV_OK)
        printf("FALLO putblock\n");
    if (GSv_Commit() != GSV_OK)
        printf("FALLO commit\n");
    printf("persistidos %u bytes de overrides en " SAVE_PATH "\n", n);

    /* ---------- apagón real de ambos módulos ---------- */
    GC_Shutdown();
    GSv_Shutdown();
    printf("-- apagon y reload\n");
    if (GC_Init(&gc) != GC_OK || GSv_Init(&gs) != GSV_OK)
        return 2;
    definir_schema(); /* el schema es la ley: se vuelve a declarar */
    cambios = 0;
    if (GSv_Load() != GSV_OK)
        printf("FALLO load\n");
    uint16_t ver = 0;
    uint32_t len = 0;
    const void* blk = GSv_GetBlock("config", &ver, &len);
    if (!blk || ver != 1 || len != n)
        printf("FALLO getblock ver=%u len=%u\n", (unsigned)ver, len);
    if (GC_LoadOverrides(blk, len) != GC_OK)
        printf("FALLO loadoverrides\n");

    /* ---------- reload: valores exactos tras reinicio ---------- */
    printf("valores: vol=%.2f dif=%lld fs=%d nombre=%s overrides=%u cambios=%d\n",
           GC_GetFloat(GC_Id("volumen"), -1),
           (long long)GC_GetInt(GC_Id("dificultad"), -1),
           (int)GC_GetBool(GC_Id("pantalla_completa"), false),
           GC_GetStr(GC_Id("nombre_jugador"), "?"),
           (unsigned)GC_GetStats()->overridden, cambios);

    /* set tras reload: el ciclo completo vuelve a funcionar */
    GC_SetInt(GC_Id("dificultad"), 1);
    printf("set post-reload: dif=%lld\n",
           (long long)GC_GetInt(GC_Id("dificultad"), -1));

    GC_Shutdown();
    GSv_Shutdown();
    return 0;
}
