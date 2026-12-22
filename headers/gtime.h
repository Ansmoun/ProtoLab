/* gtime — ProtoLab módulo 22: Tiempo del Juego (P-19)
 *
 * Reloj maestro determinista de paso fijo (fixed-step) con interpolación
 * (alpha) para el render, escalas de tiempo por capa (slowmo, pausa, UI),
 * timers/alarms estilo GameMaker y tweens con easing. C99 puro, sin raylib,
 * sin malloc por tick. DETERMINISTA: el módulo NUNCA lee el reloj del
 * sistema — el dueño del loop alimenta el dt real de cada frame y la misma
 * secuencia produce el mismo estado bit a bit (contrato con gnet/gsave).
 *
 * Modelos fusionados (ver docs/ENGINE.md):
 *   - acumulador de paso fijo con guardia anti-espiral (Glenn Fiedler, Godot,
 *     determinismo de sims competitivas)
 *   - capas con escala independiente (Unity timeScale, cues de replay)
 *   - timers/alarms estilo GameMaker (alarm[slot] con -1 = apagada)
 *   - tweens con biblioteca de easing (flash/CC deterministas)
 */
#ifndef GTIME_H
#define GTIME_H

#include <stdbool.h>
#include <stdint.h>

typedef struct GTMWorld GTMWorld;

/* ---------------------------------------------------------------- config */

typedef struct GTMConfig {
    double fixedDt;          /* paso fijo en s (0 => 1/60)                     */
    int    maxStepsPerFrame; /* guardia anti-espiral (0 => 5)                  */
    double timeScale;        /* escala global (0 => 1)                         */
} GTMConfig;

/* ---------------------------------------------------------------- mundo */

GTMWorld* GTM_New(const GTMConfig* cfg);
void      GTM_Free(GTMWorld* w);

/* Un frame: recibe el tiempo real transcurrido (s, >=0). Avanza el
 * acumulador de pasos fijos y alimenta capas, timers, alarms y tweens. */
void GTM_Tick(GTMWorld* w, double realDt);

/* ------------------------------------------------------- reloj maestro */

uint64_t GTM_TickCount(GTMWorld* w);   /* pasos fijos consumidos          */
double   GTM_Time(GTMWorld* w);        /* tiempo de juego (pasos*fixedDt) */
double   GTM_RealTime(GTMWorld* w);    /* tiempo real acumulado           */
uint32_t GTM_StepsThisFrame(GTMWorld* w);
double   GTM_Alpha(GTMWorld* w);       /* interpolación del frame 0..1    */
double   GTM_FixedDt(GTMWorld* w);

void   GTM_SetTimeScale(GTMWorld* w, double scale); /* = capa master      */
double GTM_TimeScale(GTMWorld* w);

/* --------------------------------------------------------------- capas */
/* La capa 0 ("master") existe siempre: su escala ES la escala global.
 * El resto son capas con escala propia (0 = congelada, 2 = doble, etc.). */

#define GTM_MAX_LAYERS 16

int    GTM_AddLayer(GTMWorld* w, const char* name, double scale);
int    GTM_LayerByName(GTMWorld* w, const char* name); /* -1 si no existe */
void   GTM_SetLayerScale(GTMWorld* w, int layer, double scale);
double GTM_LayerScale(GTMWorld* w, int layer);

/* Pausa POR CAPA (v0.2): una capa pausada no avanza su tiempo continuo
 * ni sus timers, alarms ni tweens; el reloj maestro y el resto de capas
 * siguen. La capa 0 (maestra) no se puede pausar (es el paso fijo).
 * Determinista; false si args malos.                                     */
bool   GTM_SetLayerPaused(GTMWorld* w, int layer, bool paused);
bool   GTM_LayerPaused(GTMWorld* w, int layer);
double GTM_LayerTime(GTMWorld* w, int layer); /* tiempo continuo de capa  */
const char* GTM_LayerName(GTMWorld* w, int layer);

/* --------------------------------------------------------------- timers */
/* Estilo GameMaker: cuenta atrás en segundos de SU capa; al llegar a 0 se
 * dispara. repeats: 0 = un disparo, n>0 = n disparos extra, -1 = infinito. */

typedef void (*GTMCallback)(GTMWorld* w, uint32_t handle, void* userdata);

uint32_t GTM_TimerStart(GTMWorld* w, int layer, double seconds, int32_t repeats);
bool     GTM_TimerActive(GTMWorld* w, uint32_t handle);
double   GTM_TimerRemaining(GTMWorld* w, uint32_t handle);
double   GTM_TimerDuration(GTMWorld* w, uint32_t handle);
int32_t  GTM_TimerRepeats(GTMWorld* w, uint32_t handle);
void     GTM_TimerCancel(GTMWorld* w, uint32_t handle);
void     GTM_TimerSetCallback(GTMWorld* w, uint32_t h, GTMCallback cb, void* ud);

/* Disparos de ESTE frame (lista del tick, como las listas de gstream). */
uint32_t GTM_TimersFiredCount(GTMWorld* w);
uint32_t GTM_TimersFiredAt(GTMWorld* w, uint32_t i);

/* --------------------------------------------------------------- alarms */
/* Banco de alarmas por dueño (entidad), estilo GameMaker: 8 slots,
 * segundos < 0 o set con valor <= 0 = apagada. Consumen la capa master. */

#define GTM_ALARM_SLOTS 8

bool    GTM_AlarmSet(GTMWorld* w, uint32_t owner, int slot, double seconds);
double  GTM_AlarmRemaining(GTMWorld* w, uint32_t owner, int slot); /* -1 off */
bool    GTM_AlarmFired(GTMWorld* w, uint32_t owner, int slot);     /* frame  */
uint8_t GTM_AlarmFiredMask(GTMWorld* w, uint32_t owner);           /* frame  */

/* --------------------------------------------------------------- tweens */

typedef enum GTMEase {
    GTM_EASE_LINEAR = 0,
    GTM_EASE_SINE_IN, GTM_EASE_SINE_OUT, GTM_EASE_SINE_INOUT,
    GTM_EASE_QUAD_IN, GTM_EASE_QUAD_OUT, GTM_EASE_QUAD_INOUT,
    GTM_EASE_CUBIC_IN, GTM_EASE_CUBIC_OUT, GTM_EASE_CUBIC_INOUT,
    GTM_EASE_BACK_OUT, GTM_EASE_ELASTIC_OUT, GTM_EASE_BOUNCE_OUT
} GTMEase;

/* Función de easing pura: f(0)=0, f(1)=1 salvo back/elastic (overshoot). */
double GTM_Ease(GTMEase e, double t);

uint32_t GTM_TweenStart(GTMWorld* w, int layer, double from, double to,
                        double seconds, GTMEase ease);
bool     GTM_TweenActive(GTMWorld* w, uint32_t handle);
double   GTM_TweenValue(GTMWorld* w, uint32_t handle);
void     GTM_TweenBind(GTMWorld* w, uint32_t handle, float* target);
void     GTM_TweenCancel(GTMWorld* w, uint32_t handle);
void     GTM_TweenSetCallback(GTMWorld* w, uint32_t h, GTMCallback cb, void* ud);

uint32_t GTM_TweensFinishedCount(GTMWorld* w);
uint32_t GTM_TweensFinishedAt(GTMWorld* w, uint32_t i);

/* ---------------------------------------------------------------- stats */

typedef struct GTMStats {
    double   time;               /* juego (fijo)                           */
    double   realTime;
    uint64_t ticks;
    uint32_t stepsThisFrame;
    double   alpha;
    uint32_t layers;
    uint32_t activeTimers;
    uint32_t activeTweens;
    uint32_t firedThisFrame;
    uint32_t finishedThisFrame;
    uint32_t alarmOwners;        /* bancos de alarmas ocupados             */
} GTMStats;

void GTM_GetStats(GTMWorld* w, GTMStats* out);

#endif /* GTIME_H */
