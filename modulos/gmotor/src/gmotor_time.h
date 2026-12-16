/* gmotor_time — capa fina de composición gmotor (P-17) × gtime (P-19).
 *
 * El núcleo de gmotor NO depende de otros módulos (decisión congelada
 * en su contrato): la composición con el reloj maestro vive AQUÍ, en
 * un header-only opcional (patrón capa fina de la casa: rld_raylib,
 * ged_dock). Una llamada compone las fases con el orden de LÖVE
 * (concepto citado, fichas L1/L8): timer.step (gtime consume sus pasos
 * fijos) → update por paso del motor. El mismo dt real alimenta ambas
 * máquinas de tiempo, sin doble contabilidad ni deuda encadenada.
 *
 * Solo concepto, cero código externo. C99 puro.
 */
#ifndef GMOTOR_TIME_H
#define GMOTOR_TIME_H

#define GM_TIME_VERSION "gm-time v0.1.0 (P17xP19)"

#include "gmotor.h"
#include "gtime.h"

/* UN frame compuesto: GTM_Tick(w, dt) [fase step] + GM_Tick(m, dt)
 * [acumulador del motor]. El primer dt se descarta en AMBAS si el
 * motor tiene first_dt_zero (semántica LÖVE consistente). Devuelve
 * los updates del motor, o 0 si el frame fue descartado/inválido.
 * El HOST es dueño del mundo gtime: el motor nunca lo libera. */
static inline int GM_TickTime(GMotor* m, GTMWorld* w, double dt)
{
    if (!m || !w || dt <= 0.0) return 0;
    int descartado = m->first_dt_zero && !m->first_tick_done;
    if (!descartado) GTM_Tick(w, dt);
    return GM_Tick(m, dt);
}

#endif /* GMOTOR_TIME_H */
