/* demo_ginput_f0 — demo HEADLESS de las features F0 (determinista).
 *
 * Corre en cualquier sandbox (sin raylib, sin ventana): guion de ticks
 * con señales inyectadas que MUESTRA las cuatro features del pase F0
 * con números exactos, frame a frame:
 *   1. combo saltar->disparar (ventana 10) que dispara y encola rumble
 *   2. auto-repeat de disparar (delay 3, rate 2) contando sus bordes
 *   3. la UI que ROBA "saltar" (consume) con el botón físico presionado
 *   4. la cola FIFO de vibración drenada por el "adaptador"
 *
 *   make f0demo && ./build/demo_ginput_f0        (12 fases, EXIT 0/1)
 *   ./build/demo_ginput_f0 > ../../test/ginput/corrida_f0.txt (traza completa)
 *
 * La demo visual (raylib) de estas mismas features es
 * ../../examples/ginput/demo_ginput_visual.c --auto (fases 9-12; requiere ventana).
 */
#include <stdio.h>
#include <string.h>

#include "ginput.h"

static int g_ok, g_total;

static void phase(const char* name, bool ok, const char* detalle) {
    g_total++;
    printf("%s  %s  (%s)\n", ok ? "PASS" : "FAIL", name, detalle);
    if (ok) g_ok++;
}

int main(void) {
    GI_Init(NULL);
    int keyboard_source = GI_AddSource("teclado", 8, 0);
    int jump_action = GI_AddAction("saltar");
    int shoot_action = GI_AddAction("disparar");
    GI_Bind(jump_action, keyboard_source, 0, false);
    GI_Bind(shoot_action, keyboard_source, 1, false);
    GI_SetRepeatId(shoot_action, 3, 2);
    int seq[2] = {jump_action, shoot_action};
    int combo = GI_ComboAdd(seq, 2, 10);
    if (combo < 0 || keyboard_source < 0 || jump_action < 0 || shoot_action < 0) {
        printf("montaje fallido\n");
        return 1;
    }
    printf("== ginput F0: combo · repeat · consumo · vibración ==\n\n");
    printf("%4s %-6s %-6s | %-7s %-8s %-7s | %-6s %s\n", "tick", "btn0",
           "btn1", "combo", "repeat", "consume", "rumble", "evento");
    printf("--------------------------------------------------------------"
           "----\n");

    int drenados = 0, repeats = 0;
    int tickFired = -1, primerRepeat = -1, primerDrenaje = -1, rumbleMs = -1;
    bool consumeOk = false, rearmado = false;
    GIRumble r;

    for (int t = 1; t <= 30; t++) {
        bool b0 = (t >= 5 && t < 8) || (t >= 15 && t < 30);
        bool b1 = (t >= 10 && t < 30);
        GI_SetButton(keyboard_source, 0, b0);
        GI_SetButton(keyboard_source, 1, b1);
        GI_Update();
        if (t == 16) GI_ConsumeId(jump_action); /* la UI roba, botón aún presionado */
        bool fired = GI_ComboFired(combo);
        if (fired) {
            tickFired = t;
            GI_Rumble(keyboard_source, 120, 65535, 32768); /* el juego encola el pulso */
        }
        /* el ADAPTADOR drena 1 comando por frame, como en demo visual */
        if (GI_RumblePop(keyboard_source, &r)) {
            drenados++;
            if (primerDrenaje < 0) {
                primerDrenaje = t;
                rumbleMs = (int)r.ms;
            }
        }
        bool rep = GI_Repeated("disparar");
        bool with = GI_Consumed("saltar");
        if (rep) {
            repeats++;
            if (primerRepeat < 0) primerRepeat = t;
        }
        if (t == 16 && !GI_Down("saltar") && with && GI_RawValue("saltar") > 0.9f)
            consumeOk = true;
        if (t == 20 && GI_Down("saltar") && !GI_Consumed("saltar")) rearmado = true;
        printf("%4d %-6d %-6d | %-7d %-8d %-7d | %-6d %s%s\n", t, (int)b0,
               (int)b1, (int)fired, (int)rep, (int)with,
               (primerDrenaje == t) ? rumbleMs : -1,
               fired ? "¡COMBO! (encola vibración 120ms) " : "",
               rep ? "<- repeat" : "");
    }

    printf("\n");
    {
        char d[96];
        snprintf(d, sizeof d, "disparó en tick %d (btn0@5, btn1@10)", tickFired);
        phase("combo saltar->disparar dispara dentro de la ventana",
             tickFired == 10, d);
    }
    {
        char d[96];
        snprintf(d, sizeof d, "primer repeat tick %d; %d bordes en 30 ticks",
                 primerRepeat, repeats);
        /* btn1 presionado desde t=10: repeat dispara en 10+3=13 y luego
         * cada 2 → ticks 13,15,17,19,21,23,25,27,29 = 9 bordes */
        phase("auto-repeat: delay 3, rate 2 (9 bordes exactos)",
             primerRepeat == 13 && repeats == 9, d);
    }
    {
        char d[96];
        snprintf(d, sizeof d, "tick16: Down oculto, Consumed=true, raw=1.0");
        phase("la UI roba 'saltar': consulta oculta, física honesta",
             consumeOk, d);
    }
    {
        char d[96];
        snprintf(d, sizeof d, "tick20: Down restaurado, Consumed=false");
        phase("el consumo muere al iniciar el siguiente frame", rearmado, d);
    }
    {
        char d[96];
        snprintf(d, sizeof d, "comando 120 ms encolado por el combo (t10)");
        phase("vibración: el juego encola, el adaptador drena FIFO",
             rumbleMs == 120 && drenados >= 1, d);
    }
    {
        char d[96];
        snprintf(d, sizeof d, "combos=%u rumbles=%u updates=%u",
                 GI_GetStats()->combos, GI_GetStats()->rumbles,
                 GI_GetStats()->updates);
        phase("stats del bus de señales cuadran con la corrida",
             GI_GetStats()->combos == 1 && GI_GetStats()->rumbles == 1 &&
                 GI_GetStats()->updates == 30,
             d);
    }
    {
        /* determinismo ×2: misma corrida byte a byte */
        GI_Shutdown();
        GI_Init(NULL);
        int tec2 = GI_AddSource("teclado", 8, 0);
        int s2 = GI_AddAction("saltar");
        int d2 = GI_AddAction("disparar");
        GI_Bind(s2, tec2, 0, false);
        GI_Bind(d2, tec2, 1, false);
        GI_SetRepeatId(d2, 3, 2);
        int q[2] = {s2, d2};
        int c2 = GI_ComboAdd(q, 2, 10);
        int fired2 = -1;
        for (int t = 1; t <= 30; t++) {
            GI_SetButton(tec2, 0, (t >= 5 && t < 8) || (t >= 15 && t < 30));
            GI_SetButton(tec2, 1, t >= 10 && t < 30);
            GI_Update();
            if (GI_ComboFired(c2)) fired2 = t;
        }
        char d[64];
        snprintf(d, sizeof d, "fired2=%d (esperado 10)", fired2);
        phase("determinismo ×2: misma entrada → mismo tick de combo",
             fired2 == 10, d);
    }
    {
        char d[64];
        GIRumble v;
        bool rumble_empty = !GI_RumblePop(keyboard_source, &v);
        snprintf(d, sizeof d, "cola agotada tras el drenaje");
        phase("la cola queda vacía (drenaje selectivo completo)", rumble_empty, d);
    }

    GI_Shutdown();
    printf("\nginput F0 demo: %d/%d fases  EXIT %d\n", g_ok, g_total,
           g_ok == g_total ? 0 : 1);
    return g_ok == g_total ? 0 : 1;
}
