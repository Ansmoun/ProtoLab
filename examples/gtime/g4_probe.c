/* gtime — sonda G4 del MANIFIESTO-PARIDAD: tiempo del juego.
 *
 * Criterio: fixed-step + 2 escalas simultáneas + pausa por capa (la pausa
 * de una capa no afecta a la otra). Determinista: números EXACTOS, sin
 * reloj del sistema (Tick recibe el dt real como parámetro).
 */
#include <math.h>
#include <stdio.h>

#include "gtime.h"

static bool casi(double a, double b) { return fabs(a - b) < 1e-9; }

static void esperar(GTMWorld* w, double dt, int n) {
    for (int i = 0; i < n; i++) GTM_Tick(w, dt);
}

int main(void) {
    printf("== gtime %s — sonda G4 del MANIFIESTO (escalas + pausa por capa) ==\n\n",
           "v0.2");
    GTMConfig cfg = {.fixedDt = 1.0 / 60.0};
    GTMWorld* w = GTM_New(&cfg);

    int ljuego = GTM_AddLayer(w, "juego", 1.0);
    int lfx = GTM_AddLayer(w, "fx", 2.0);
    printf("capas: juego(x1)=%d fx(x2)=%d\n", ljuego, lfx);

    /* 2 escalas SIMULTÁNEAS: 60 ticks de 1/60 s => juego 1.000, fx 2.000 */
    esperar(w, 1.0 / 60.0, 60);
    double tj = GTM_LayerTime(w, ljuego);
    double tf = GTM_LayerTime(w, lfx);
    printf("tras 60 ticks: juego=%.3f fx=%.3f (esperado 1.000 / 2.000)\n", tj, tf);
    int ok = (casi(tj, 1.0) && casi(tf, 2.0));

    /* pausa de UNA capa: fx congelada, juego sigue */
    GTM_SetLayerPaused(w, lfx, true);
    esperar(w, 1.0 / 60.0, 60);
    double tj2 = GTM_LayerTime(w, ljuego);
    double tf2 = GTM_LayerTime(w, lfx);
    printf("pausada fx, 60 ticks más: juego=%.3f fx=%.3f (esperado 2.000 / 2.000)\n",
           tj2, tf2);
    ok = ok && (casi(tj2, 2.0) && casi(tf2, 2.0));

    /* despausa: fx retoma con su escala */
    GTM_SetLayerPaused(w, lfx, false);
    esperar(w, 1.0 / 60.0, 30);
    double tf3 = GTM_LayerTime(w, lfx);
    printf("despausada, 30 ticks: fx=%.3f (esperado 3.000)\n", tf3);
    ok = ok && casi(tf3, 3.0);

    /* fixed-step: el reloj maestro avanza en PASOS, no en tiempo real */
    uint64_t stepsBefore = GTM_TickCount(w);
    esperar(w, 0.004, 250); /* dt menor que fixedDt: acumula, a veces 0 pasos */
    uint64_t dSteps = GTM_TickCount(w) - stepsBefore;
    printf("250 ticks de dt=0.004 (1/60=0.0166): pasos consumidos=%llu "
           "(esperado 60: acumulan 1.0s exactos, guardia anti-espiral ok)\n",
           (unsigned long long)dSteps);
    ok = ok && (dSteps == 60);

    /* timers por capa: uno en juego, otro en fx pausada no dispara */
    GTM_SetLayerPaused(w, lfx, true);
    uint32_t t1 = GTM_TimerStart(w, ljuego, 0.5, 0);
    uint32_t t2 = GTM_TimerStart(w, lfx, 0.5, 0);
    esperar(w, 1.0 / 60.0, 36);
    bool f1 = !GTM_TimerActive(w, t1), f2 = GTM_TimerActive(w, t2);
    printf("timers 0.5s tras 36 ticks: juego disparado=%s fx(paused) activo=%s "
           "(esperado sí/sí)\n", f1 ? "sí" : "no", f2 ? "sí" : "no");
    ok = ok && f1 && f2;

    printf("\nG4: %s\n", ok ? "2 escalas simultáneas + pausa por capa OK" : "FAIL");
    GTM_Free(w);
    return ok ? 0 : 1;
}
