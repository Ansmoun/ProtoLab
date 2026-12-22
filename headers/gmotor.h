/* gmotor — ProtoLab módulo 22 (P-17): fachada única del motor
 *
 * motor_init/tick/draw/shutdown con loop por defecto REEMPLAZABLE.
 * Núcleo determinista de paso fijo con acumulador y alpha de
 * interpolación; el host es dueño del dt (el núcleo NO lee relojes).
 * Quit con veto, primer dt anulable, espiral de la muerte acotada y
 * contadores de presupuesto. C99 puro, sin dependencias.
 *
 * Diseño completo: docs/ENGINE.md. Espec de forma: callbacks.lua de LÖVE
 * (fichas L1/L8) y MainTimerSync de Godot (ficha G13).
 */
#ifndef GMOTOR_H
#define GMOTOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define GMOTOR_VERSION "gmotor v0.1.0"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GMResult {
    GM_OK = 0,
    GM_ERR_ARG = -1,        /* argumento nulo o inválido */
    GM_ERR_NO_CALLBACKS = -2/* faltan update/render (imprescindibles) */
} GMResult;

/* Códigos que llegan al callback de error. */
typedef enum GMError {
    GM_ERR_SPIRAL = 1       /* se superó max_updates_per_frame: el resto
                               del acumulador se descarta */
} GMError;

typedef struct GMCfg {
    double hz;                 /* paso fijo de update (default 60) */
    int max_updates_per_frame; /* techo anti-espiral (default 5) */
    bool first_dt_zero;        /* descartar el dt del primer Tick tras
                                  load (default true, semántica LÖVE) */
} GMCfg;

typedef struct GMotor GMotor;

typedef struct GMCbs {
    void (*load)(GMotor* m, void* ud);                 /* opcional */
    bool (*quit)(GMotor* m, int exit_code, void* ud);  /* opcional:
                                  devolver true VETA el cierre */
    void (*update)(GMotor* m, double dt, void* ud);    /* obligatorio:
                                  dt = 1/hz, paso fijo */
    void (*render)(GMotor* m, double alpha, void* ud); /* obligatorio:
                                  alpha = acc/hz_step ∈ [0,1) */
    void (*error)(GMotor* m, GMError err, void* ud);   /* opcional */
} GMCbs;

typedef struct GMStats {
    uint64_t ticks;        /* Tick() ejecutados */
    uint64_t updates;      /* callbacks update */
    uint64_t draws;        /* callbacks render */
    double   dt_max;       /* mayor dt visto (presupuesto) */
} GMStats;

struct GMotor {
    /* configuración congelada en Init */
    double hz_step;
    int    max_updates;
    bool   first_dt_zero;

    /* callbacks y usuario */
    GMCbs  cbs;
    void*  ud;

    /* estado del bucle */
    double acc;
    bool   loaded;
    bool   first_tick_done;
    bool   quit_requested;
    int    exit_code;

    /* observables (telemetry) */
    GMStats stats;
    double alpha;          /* último alpha calculado por Tick */
};

/* Config por defecto: 60 Hz, techo 5, primer dt anulado. */
GMCfg GM_DefaultCfg(void);

/* Prepara el motor y llama a load (si existe). No lee el reloj. */
GMResult GM_Init(GMotor* m, const GMCfg* cfg, const GMCbs* cbs, void* ud);

/* Pide cierre con código. El callback quit puede vetarlo. */
void GM_Quit(GMotor* m, int exit_code);

/* ¿Hay cierre pedido y NO vetado? (consulta del host) */
bool GM_ShouldExit(const GMotor* m);

/* Acumula dt y ejecuta update() N veces con paso fijo. Calcula alpha.
 * Devuelve el número de updates ejecutados (0 si dt despreciable). */
int GM_Tick(GMotor* m, double dt);

/* Ejecuta render(alpha) con el último alpha. */
void GM_Draw(GMotor* m);

/* Tipos de funciones de plataforma (inyectadas, nunca dentro). */
typedef double (*GM_ClockFn)(void* ud);            /* segundos monotónicos */
typedef void   (*GM_SleepFn)(void* ud, double ms); /* puede ser NULL */

/* Loop por defecto (el "love.run" del lab): mientras no se salga,
 * dt = clock() - last; Tick; Draw; sleep hasta completar min_frame_ms.
 * Devuelve el exit_code del GM_Quit aceptado. No bombea eventos:
 * el host los atiende en update o en su propio envoltorio. */
int GM_Run(GMotor* m, GM_ClockFn clock_fn, void* clock_ud,
           GM_SleepFn sleep_fn, void* sleep_ud, double min_frame_ms);

#ifdef __cplusplus
}
#endif
#endif /* GMOTOR_H */
