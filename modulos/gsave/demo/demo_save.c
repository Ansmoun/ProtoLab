/* gsave — demo del módulo 13 (sin ventana: el guardado no es visual).
 *
 * Recorrido guiado de TODAS las garantías del módulo, en fases:
 *   1. primera partida (sin archivo)
 *   2. clave-valor + bloque versionado + commit atómico (tamaño y CRC)
 *   3. re-apertura: todo sobrevive
 *   4. CORTE DE LUZ: archivo corrupto -> el espejo .bak recupera solo
 *   5. migración de un bloque viejo v1 -> v2 al cargar
 *   6. autosave por presupuesto (tick)
 *   7. coste medido del commit (contrato: < 1 ms en ~5 KB)
 * Salida: PASS/FAIL por fase; código 0 solo si TODO pasó.
 *
 * make demo && build/demo_save   (los archivos quedan en /tmp/gsave_demo)
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "gsave.h"

#define DEMO_DIR "/tmp/gsave_demo"
#define DEMO_SAVE DEMO_DIR "/partida.bin"

static int g_fases_ok;
static int g_fases_total;

static void fase(const char* nombre, bool ok) {
    g_fases_total++;
    if (ok) {
        g_fases_ok++;
        printf("PASS  %s\n", nombre);
    } else {
        printf("FAIL  %s\n", nombre);
    }
}

static void dir_prep(void) {
    char cmd[256];
    snprintf(cmd, sizeof cmd, "rm -rf %s && mkdir -p %s", DEMO_DIR, DEMO_DIR);
    if (system(cmd) != 0) {
        /* sin nada previo que limpiar */
    }
}

static uint32_t file_crc(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    if (sz <= 0) {
        fclose(f);
        return 0;
    }
    uint8_t* buf = malloc((size_t)sz);
    size_t rd = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    uint32_t crc = (rd == (size_t)sz) ? GSv_Crc32(buf, (uint32_t)sz) : 0;
    free(buf);
    return crc;
}

/* migrador de la demo: v1 (u32 oro) -> v2 (u32 oro + u16 gemas) */
static GSvResult demo_mig_v1(GSvReader* in, GSvWriter* out) {
    uint32_t oro = 0;
    GSvResult r = GSv_ReadU32(in, &oro);
    if (r != GSV_OK) return r;
    GSv_WriteU32(out, oro);
    GSv_WriteU16(out, 0);
    return GSV_OK;
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

int main(void) {
    printf("%s — demo \"la partida que sobrevive al apagon\"\n\n",
           GSAVE_VERSION);
    dir_prep();

    GSvConfig cfg = {0};
    cfg.path = DEMO_SAVE;
    cfg.integrity = GSV_INTEGRITY_MIRROR; /* CRC + espejo: lo más seguro */
    cfg.autosaveMs = 50;                  /* presupuesto de autosave */

    /* FASE 1 — primera partida: no hay nada, el módulo lo sabe decir */
    GSv_Init(&cfg);
    GSvResult cargado = GSv_Load();
    fase("1. primera partida: sin archivo -> GSV_ERR_NO_ARCHIVE",
         cargado == GSV_ERR_NO_ARCHIVE);

    /* FASE 2 — se juega: config global + bloque de progreso versionado */
    GSv_SetInt("nivel", 3);
    GSv_SetFloat("volumen", 0.8);
    GSv_SetBool("pantalla_completa", false);
    GSv_SetString("jugador", "BRAVO");
    struct {
        uint32_t oro;
        uint16_t etapa;
    } progreso = {.oro = 250, .etapa = 1};
    GSv_PutBlock("progreso", 1, &progreso, sizeof progreso);
    GSvResult guardado = GSv_Commit();
    /* segundo commit: es el que deja el ESPEJO .bak (el primero no tiene
     * copia previa que resguardar — así funciona la atomicidad por capas) */
    GSv_SetInt("puntos", 100);
    GSv_Commit();
    uint32_t crc1 = file_crc(DEMO_SAVE);
    long fsize = 0;
    {
        FILE* f = fopen(DEMO_SAVE, "rb");
        if (f) {
            fseek(f, 0, SEEK_END);
            fsize = ftell(f);
            fclose(f);
        }
    }
    printf("      archivo: %ld bytes, CRC32 0x%08X, %d claves, %u/%u bytes\n",
           fsize, crc1, GSv_KeyCount(), GSv_GetStats()->bytes,
           GSv_GetStats()->arenaCap);
    fase("2. jugando + commit atómico (con espejo)",
         guardado == GSV_OK && crc1 != 0 && GSv_GetStats()->saves == 2);
    GSv_Shutdown();

    /* FASE 3 — re-apertura: todo sobrevive */
    GSv_Init(&cfg);
    fase("3. re-apertura: el estado vuelve intacto",
         GSv_Load() == GSV_OK && GSv_GetInt("nivel", 0) == 3 &&
             strcmp(GSv_GetString("jugador", "?"), "BRAVO") == 0);
    GSv_Shutdown();

    /* FASE 4 — CORTE DE LUZ: el principal se corrompe, el espejo recupera */
    {
        FILE* f = fopen(DEMO_SAVE, "r+b");
        if (f) {
            fseek(f, 21, SEEK_SET); /* dentro de la primera entrada */
            fputc(0xA5, f);
            fclose(f);
        }
    }
    GSv_Init(&cfg);
    GSvResult recuperado = GSv_Load();
    printf("      recoveries=%u (la copia buena de antes)\n",
           GSv_GetStats()->recoveries);
    fase("4. corte de luz: corrupción -> espejo recupera sin perder nada",
         recuperado == GSV_OK && GSv_GetStats()->recoveries == 1 &&
             GSv_GetInt("nivel", 0) == 3);
    GSv_Shutdown();

    /* FASE 5 — migración: llega una partída vieja en v1; sube a v2 */
    {
        remove(DEMO_SAVE);
        remove(DEMO_SAVE ".bak");
        GSv_Init(&cfg);
        struct {
            uint32_t oro;
        } viejo = {.oro = 100};
        GSv_PutBlock("progreso", 1, &viejo, sizeof viejo);
        GSv_Commit();
        GSv_Shutdown();
    }
    GSv_Init(&cfg);
    GSv_RegisterMigration("progreso", 1, demo_mig_v1);
    GSv_Load();
    uint16_t ver = 0;
    uint32_t blen = 0;
    const void* blk = GSv_GetBlock("progreso", &ver, &blen);
    printf("      bloque \"progreso\": v1 -> v%u, %u bytes, migraciones=%u\n",
           ver, blen, GSv_GetStats()->migrations);
    fase("5. migración declarativa v1 -> v2 al cargar",
         blk != NULL && ver == 2 && GSv_GetStats()->migrations == 1);
    GSv_Shutdown();

    /* FASE 6 — autosave por presupuesto */
    GSv_Init(&cfg);
    GSv_SetInt("nivel", 4); /* dirty */
    bool ahorro = GSv_Tick(0.02f); /* 20 ms < 50 ms: aún no */
    bool escribio = GSv_Tick(0.05f); /* acumulado 70 ms >= 50: escribe */
    fase("6. autosave: respeta el presupuesto y escribe al vencerlo",
         !ahorro && escribio && GSv_GetStats()->saves == 1);
    GSv_Shutdown();

    /* FASE 7 — coste del commit: la CPU del motor es barata; el disco manda.
     * Contrato: SIN fsync < 1 ms en ~4 KB (coste de CPU acotado); CON fsync
     * el suelo lo pone el I/O del disco (durabilidad máxima, se mide y ya). */
    {
        remove(DEMO_SAVE);
        remove(DEMO_SAVE ".bak");
        GSvConfig cfg2 = {0};
        cfg2.path = DEMO_SAVE;
        cfg2.integrity = GSV_INTEGRITY_MIRROR;
        cfg2.syncWrites = 1; /* camino rápido para medir la CPU del módulo */
        GSv_Init(&cfg2);
        static uint8_t carga[4096];
        for (int i = 0; i < (int)sizeof carga; i++)
            carga[i] = (uint8_t)(i * 31);
        GSv_SetString("jugador", "BRAVO");
        GSv_SetInt("nivel", 13);
        GSv_PutBlock("texturas", 1, carga, sizeof carga); /* ~4 KB */
        GSv_Commit(); /* deja el espejo; medimos commits subsiguientes */

        double t0 = now_ms();
        GSvResult r = GSV_OK;
        for (int i = 0; i < 100; i++) {
            GSv_SetInt("puntos", i);
            r = GSv_Commit();
            if (r != GSV_OK) break;
        }
        double t1 = now_ms();
        double medio = (t1 - t0) / 100.0;

        cfg2.syncWrites = 0; /* durabilidad máxima: el suelo es el disco */
        GSv_Init(&cfg2);
        GSv_Load();
        double s0 = now_ms();
        for (int i = 0; i < 20; i++) {
            GSv_SetInt("puntos", i);
            GSv_Commit();
        }
        double s1 = now_ms();
        double medioSync = (s1 - s0) / 20.0;

        printf("      commit medio SIN fsync (4 KB + KV, espejo): %.3f ms "
               "(contrato: < 1 ms)\n",
               medio);
        printf("      commit medio CON fsync (durabilidad máxima): %.3f ms "
               "(I/O de disco)\n",
               medioSync);
        fase("7. coste medido del commit atómico",
             r == GSV_OK && medio < 1.0);
        GSv_Shutdown();
    }

    printf("\n%d/%d fases ok — %s\n", g_fases_ok, g_fases_total,
           g_fases_ok == g_fases_total ? "LA PARTIDA SOBREVIVE AL APAGON"
                                       : "HAY UN FALLO: ver arriba");
    return g_fases_ok == g_fases_total ? 0 : 1;
}
