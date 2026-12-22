# gtime — DISEÑO (puerta 2, estándar roadmap §3.2)

Estado: la API de v0.1.0-v0.2.0 documentada como contrato final de F0,
más el protocolo de fuzz que la vigila. Escrito ANTES de la unidad de
profundización (fuzz + verificación gtest).

## API pública (contrato, de src/gtime.h)

```c
typedef struct GTMWorld GTMWorld;            /* opaco, un dueño          */

typedef struct GTMConfig {
    double fixedDt;           /* paso fijo (0 => 1/60)                    */
    int    maxStepsPerFrame;  /* guardia anti-espiral (0 => 5)            */
    double timeScale;         /* escala global = capa master (0 => 1)     */
} GTMConfig;

GTMWorld* GTM_New(const GTMConfig* cfg);
void      GTM_Free(GTMWorld* w);

/* LA única puerta de tiempo (sin reloj del sistema en el módulo) */
void GTM_Tick(GTMWorld* w, double realDt);

/* reloj maestro de paso fijo */
uint64_t GTM_TickCount(GTMWorld* w);
double   GTM_Time(GTMWorld* w);        /* pasos * fixedDt                  */
double   GTM_RealTime(GTMWorld* w);
uint32_t GTM_StepsThisFrame(GTMWorld* w);
double   GTM_Alpha(GTMWorld* w);       /* interpolación de render 0..1     */
double   GTM_FixedDt(GTMWorld* w);

/* capas: 16, la 0 = master (su escala ES la global) */
int    GTM_AddLayer(GTMWorld* w, const char* name, double scale);
int    GTM_LayerByName(GTMWorld* w, const char* name);  /* -1 si no     */
void   GTM_SetLayerScale(GTMWorld* w, int layer, double scale);
double GTM_LayerScale(GTMWorld* w, int layer);
bool   GTM_SetLayerPaused(GTMWorld* w, int layer, bool paused);
bool   GTM_LayerPaused(GTMWorld* w, int layer);
double GTM_LayerTime(GTMWorld* w, int layer);  /* tiempo continuo de capa */
const char* GTM_LayerName(GTMWorld* w, int layer);

/* timers estilo GameMaker: repeats -1 = infinito; delta de SU capa */
uint32_t GTM_TimerStart(GTMWorld* w, int layer, double seconds, int32_t repeats);
bool     GTM_TimerActive(GTMWorld* w, uint32_t handle);
double   GTM_TimerRemaining(GTMWorld* w, uint32_t handle);
double   GTM_TimerDuration(GTMWorld* w, uint32_t handle);
int32_t  GTM_TimerRepeats(GTMWorld* w, uint32_t handle);
void     GTM_TimerCancel(GTMWorld* w, uint32_t handle);
typedef void (*GTMCallback)(GTMWorld* w, uint32_t handle, void* userdata);
void     GTM_TimerSetCallback(GTMWorld* w, uint32_t h, GTMCallback cb, void* ud);
uint32_t GTM_TimersFiredCount(GTMWorld* w);
uint32_t GTM_TimersFiredAt(GTMWorld* w, uint32_t i);

/* alarms por banco de dueño: 8 slots, -1 = apagada, capa master */
bool    GTM_AlarmSet(GTMWorld* w, uint32_t owner, int slot, double seconds);
double  GTM_AlarmRemaining(GTMWorld* w, uint32_t owner, int slot);
bool    GTM_AlarmFired(GTMWorld* w, uint32_t owner, int slot);
uint8_t GTM_AlarmFiredMask(GTMWorld* w, uint32_t owner);

/* tweens: 13 easings, aterrizaje EXACTO (v = to) */
typedef enum { GTM_EASE_LINEAR, GTM_EASE_SINE_IN, GTM_EASE_SINE_OUT,
               GTM_EASE_SINE_INOUT, GTM_EASE_QUAD_IN, GTM_EASE_QUAD_OUT,
               GTM_EASE_QUAD_INOUT, GTM_EASE_CUBIC_IN, GTM_EASE_CUBIC_OUT,
               GTM_EASE_CUBIC_INOUT, GTM_EASE_BACK_OUT, GTM_EASE_ELASTIC_OUT,
               GTM_EASE_BOUNCE_OUT } GTMEase;
double GTM_Ease(GTMEase e, double t);
uint32_t GTM_TweenStart(GTMWorld* w, int layer, double from, double to,
                        double seconds, GTMEase ease);
bool   GTM_TweenActive(GTMWorld* w, uint32_t handle);
double GTM_TweenValue(GTMWorld* w, uint32_t handle);
void   GTM_TweenBind(GTMWorld* w, uint32_t handle, float* target);
void   GTM_TweenCancel(GTMWorld* w, uint32_t handle);
void   GTM_TweenSetCallback(GTMWorld* w, uint32_t h, GTMCallback cb, void* ud);
uint32_t GTM_TweensFinishedCount(GTMWorld* w);
uint32_t GTM_TweensFinishedAt(GTMWorld* w, uint32_t i);

typedef struct GTMStats {
    double time, realTime; uint64_t ticks; uint32_t stepsThisFrame;
    double alpha; uint32_t layers, activeTimers, activeTweens;
    uint32_t firedThisFrame, finishedThisFrame, alarmOwners;
} GTMStats;
void GTM_GetStats(GTMWorld* w, GTMStats* out);
```

## Datos y límites

| Recurso | Límite | Al agotarse |
|---|---|---|
| Capas | 16 (GTM_MAX_LAYERS) | AddLayer devuelve -1 |
| Timers | 256 preasignados | TimerStart devuelve handle muerto (gen alto) |
| Tweens | 256 preasignados | ídem |
| Bancos de alarmas | 128 owners × 8 slots | AlarmSet devuelve false |
| Disparados por frame | listas del tick | se capturan al disparar (no crecen) |

Sin malloc por tick: pools preasignados en GTM_New; el contexto entero
vive en un bloque owned (patrón Handmade Hero / contrato §4.2.3).

## Invariantes que el fuzz vigila (../../../test/gtime/fuzz_gtime.c, 50k ops LCG)

1. `TickCount` es monótono no decreciente y `Time == TickCount*FixedDt`
   (exacto en u64→double para fixedDt binario).
2. Capa pausada: `LayerTime` NO cambia bajo ninguna operación; el resto
   de capas sigue.
3. `LayerTime(layer) == layer_time_prev + realDt*escala` con eps de FP
   (los dt del fuzz son binarios: 1/64 y 1/128 → sin deriva).
4. Handles: un handle devuelto por TimerStart/TweenStart se reporta
   Active inmediatamente; tras Cancel, inactivo.
5. Timers/alarms/tweens solo avanzan si su capa no está pausada; los
   disparos por frame son consistentes (FiredCount == suma de eventos).
6. Estado final de contadores (ticks, disparos, vueltas de tween)
   determinista: golden byte a byte del bloque de contadores.

## Qué NO hace gtime

- No lee relojes del sistema (ni para medir: la medición vive en el
  oráculo con gtest).
- No hace red (reloj de red = F6 con gnet), ni animación esquelética
  (eso es ganim), ni gestión de assets.
- No serializa el mundo (gsave lo hará sobre GTMStats + capas).
