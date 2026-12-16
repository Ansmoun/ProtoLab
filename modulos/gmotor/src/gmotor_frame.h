/* gmotor_frame — capa fina de composición gmotor (P-17): R10, orden de
 * frame DECLARATIVO.
 *
 * El orden del frame es DATO (un plan de capas declarado por el host),
 * no una secuencia de llamadas hardcodeada: el executor recorre el plan
 * en orden de declaración y llama al draw de cada capa. Determinista:
 * el mismo plan + el mismo estado → el mismo frame, byte a byte
 * (criterio R10 del manifiesto: "doc de orden genera el frame
 * idéntico ×2"). El registro del frame (qué capa dibujó, en qué orden)
 * queda expuesto para el oráculo.
 *
 * Solo concepto, cero código externo. C99 puro, sin malloc, sin
 * relojes. Patrón capa fina de la casa: gmotor_time.h, rld_raylib.h.
 */
#ifndef GMOTOR_FRAME_H
#define GMOTOR_FRAME_H

#define GM_FRAME_VERSION "gm-frame v0.1.0 (R10)"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "gmotor.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GMF_MAX_CAPAS 16

typedef struct GMFLayer {
    const char* nombre;              /* id de la capa en el plan       */
    void (*draw)(int idx, void* ud); /* dibujo de la capa              */
} GMFLayer;

typedef struct GMFPlan {
    GMFLayer capa[GMF_MAX_CAPAS];
    int      n;
    /* registro del último GMF_Run: índice de capa ejecutado, en orden */
    int      ejecutado[GMF_MAX_CAPAS];
    int      ejecutadas;
} GMFPlan;

static inline void GMF_Init(GMFPlan* p)
{
    memset(p, 0, sizeof *p);
}

/* Declaración: el orden de las llamadas ES el orden del frame. Duplicar
 * nombre de capa = plan inválido (0). Devuelve 1 si entró. */
static inline int GMF_Declara(GMFPlan* p, const char* nombre,
                              void (*draw)(int idx, void* ud))
{
    if (!p || !nombre || !draw) return 0;
    if (p->n >= GMF_MAX_CAPAS) return 0;
    for (int i = 0; i < p->n; i++)
        if (strcmp(p->capa[i].nombre, nombre) == 0) return 0;
    p->capa[p->n].nombre = nombre;
    p->capa[p->n].draw = draw;
    p->n++;
    return 1;
}

/* Ejecuta el plan en orden de declaración y deja el registro en
 * p->ejecutado. Devuelve el número de capas dibujadas. */
static inline int GMF_Run(GMFPlan* p, void* ud)
{
    if (!p) return 0;
    p->ejecutadas = 0;
    for (int i = 0; i < p->n; i++) {
        p->capa[i].draw(i, ud);
        p->ejecutado[p->ejecutadas++] = i;
    }
    return p->ejecutadas;
}

/* El orden EJECUTADO es exactamente el declarado (0..n-1). */
static inline int GMF_OrdenFiel(const GMFPlan* p)
{
    if (!p) return 0;
    if (p->ejecutadas != p->n) return 0;
    for (int i = 0; i < p->n; i++)
        if (p->ejecutado[i] != i) return 0;
    return 1;
}

#ifdef __cplusplus
}
#endif
#endif /* GMOTOR_FRAME_H */
