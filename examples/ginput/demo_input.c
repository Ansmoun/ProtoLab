/* ginput — demo del módulo 12 (sin ventana: el input se demuestra con
 * señales scripted, la misma API que usa el adaptador de raylib).
 *
 * Fases:
 *   1. fuentes + acciones + bindings (el mapa de mandos)
 *   2. binario: tecla con bordes Pressed/Released
 *   3. analógico: dead zone escalada + curva BINARIA (analógico a digital)
 *   4. re-bind EN CALIENTE (option screen de la era, moderno en datos)
 *   5. perfil: bindings serializados y recargados en memoria
 *   6. INTEGRACIÓN gsave (por API pública, dependencia declarada): el
 *      perfil sobrevive a un reinicio completo del proceso
 *   7. coste del snapshot (contrato <= 0.01 ms)
 * Salida: PASS/FAIL por fase; código 0 solo si TODO pasó.
 *
 * make demo && build/demo_input
 */
#define _POSIX_C_SOURCE 199309L

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "ginput.h"
/* módulo 13 por API pública (ver Makefile: -I../gsave/src) */
#include "gsave.h" /* módulo 13: API pública, nunca código interno */

#define DEMO_DIR "/tmp/ginput_demo"
#define DEMO_SAVE DEMO_DIR "/config.bin"

static int g_phases_ok;
static int g_phases_total;

static void phase(const char* name, bool ok) {
    g_phases_total++;
    if (ok) {
        g_phases_ok++;
        printf("PASS  %s\n", name);
    } else {
        printf("FAIL  %s\n", name);
    }
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

int main(void) {
    printf("%s — demo \"el mando que se remapea solo\"\n\n", GINPUT_VERSION);
    if (system("rm -rf " DEMO_DIR " && mkdir -p " DEMO_DIR) != 0) {
    }

    GI_Init(NULL);
    int tec = GI_AddSource("teclado", 256, 0);
    int pad = GI_AddSource("gamepad1", 16, 2);
    int jump = GI_AddAction("saltar");
    int mx = GI_AddAction("mover_x");
    GI_Bind(jump, tec, 32, false); /* espacio */
    GI_Bind(jump, pad, 0, false);  /* botón A: OR */
    GI_Bind(mx, pad, 0, true);       /* stick X */
    GI_SetDeadZone(pad, 0, 0.2f);
    phase("1. mapa de mandos: 2 fuentes, 2 acciones, 3 bindings",
         GI_GetStats()->bindings == 3);

    /* FASE 2 — binario con bordes */
    GI_SetButton(tec, 32, true);
    GI_Update();
    bool sube = GI_Pressed("saltar") && GI_Down("saltar");
    GI_Update();
    bool without_repeat = !GI_Pressed("saltar") && GI_Down("saltar");
    GI_SetButton(tec, 32, false);
    GI_Update();
    bool baja = GI_Released("saltar") && !GI_Down("saltar");
    phase("2. binario: Pressed una vez, Released limpio",
         sube && without_repeat && baja);

    /* FASE 3 — analógico: dead zone escalada y digitalización de la era */
    GI_SetAxis(pad, 0, 0.1f);
    GI_Update();
    bool zonaDead = GI_Value("mover_x") == 0.0f;
    GI_SetAxis(pad, 0, 0.6f);
    GI_Update();
    float escalado = GI_Value("mover_x"); /* (0.6-0.2)/0.8 = 0.5 */
    bool reapareceSuave = escalado > 0.49f && escalado < 0.51f;
    GI_SetCurve(mx, GI_CURVE_BINARY);
    GI_Update();
    bool digital = GI_Value("mover_x") == 1.0f;
    GI_SetCurve(mx, GI_CURVE_LINEAR);
    phase("3. analógico: dead zone muerta, escalada suave, curva BINARIA",
         zonaDead && reapareceSuave && digital);

    /* FASE 4 — option screen: el jugador remapea EN VIVO */
    GI_UnbindAll(jump);
    GI_Bind(jump, tec, 75, false); /* K */
    GI_SetButton(tec, 75, true);
    GI_Update();
    bool freshMando = GI_Down("saltar");
    GI_SetButton(tec, 75, false);
    phase("4. re-bind en caliente sin reiniciar nada", freshMando);

    /* FASE 5 — perfil: los bindings son datos. Serializa el estado ACTUAL:
     * tras el remapeo en caliente de la fase 4 son 2 (K y stick X). */
    static uint8_t profile[4096];
    uint32_t n = GI_SerializeBindings(profile, sizeof profile);
    GI_UnbindAll(jump);
    GI_UnbindAll(mx);
    GI_Update();
    bool empty = !GI_Down("saltar") && GI_GetStats()->bindings == 0;
    phase("5. perfil serializado y recargado en memoria",
         empty && n > 0 && GI_LoadBindings(profile, n) == GIN_OK &&
             GI_GetStats()->bindings == 2);

    /* FASE 6 — integración gsave: el perfil SOBREVIVE al reinicio */
    {
        GSvConfig cfg = {0};
        cfg.path = DEMO_SAVE;
        cfg.integrity = GSV_INTEGRITY_MIRROR;
        GSv_Init(&cfg);
        GSv_Load();
        GSv_PutBlock("bindings", 1, profile, n);
        GSv_Commit();
        GSv_Shutdown(); /* "se apaga el proceso" */

        GI_Shutdown(); /* "reinicia el juego": ni input ni gsave viven */
        GI_Init(NULL);
        int tec2 = GI_AddSource("teclado", 256, 0);
        int pad2 = GI_AddSource("gamepad1", 16, 2);
        GI_AddAction("saltar");
        GI_AddAction("mover_x");

        GSv_Init(&cfg);
        GSv_Load();
        uint16_t ver = 0;
        uint32_t blen = 0;
        const void* blk = GSv_GetBlock("bindings", &ver, &blen);
        bool ok = blk != NULL && ver == 1;
        if (ok) ok = GI_LoadBindings((const uint8_t*)blk, blen) == GIN_OK;
        GSv_Shutdown();
        GI_SetButton(tec2, 75, true);
        GI_Update();
        bool saltando = GI_Down("saltar");
        bool analogo = GI_FindSource("gamepad1") == pad2;
        phase("6. integración gsave: el perfil sobrevive al reinicio (API pública)",
             ok && saltando && analogo);
        GI_SetButton(tec2, 75, false);
    }

    /* FASE 7 — coste del snapshot (contrato <= 0.01 ms) */
    {
        for (int i = 2; i < 16; i++) {
            char an[32];
            snprintf(an, sizeof an, "accion_%d", i);
            int a = GI_AddAction(an);
            GI_Bind(a, GI_FindSource("teclado"), (uint32_t)(50 + i), false);
        }
        GI_SetButton(tec, 60, true);
        double t0 = now_ms();
        for (int i = 0; i < 10000; i++) GI_Update();
        double t1 = now_ms();
        double average = (t1 - t0) / 10000.0;
        printf("      Update medio (16 acciones, 17 bindings): %.6f ms "
               "(contrato: <= 0.01)\n",
               average);
        phase("7. coste del snapshot por frame", average <= 0.01);
    }

    GI_Shutdown();
    printf("\n%d/%d fases ok — %s\n", g_phases_ok, g_phases_total,
           g_phases_ok == g_phases_total
               ? "EL MANDO SE REMAPEA SOLO"
               : "HAY UN FALLO: ver arriba");
    return g_phases_ok == g_phases_total ? 0 : 1;
}
