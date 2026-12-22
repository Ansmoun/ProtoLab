// rlt.h — Telemetría (módulo 14 de ProtoLab): API pública del NUCLEO.
//
// Registro por frame de canales medidos, FUERA del render (agnostico 2D/3D).
// Tres tipos de canal: scope (tiempo begin/end), contador y gauge.
// Reloj INYECTABLE (RLT_SetClock) para captura determinista = oraculo.
//
// Uso minimo:
//     RLT_Init(16.6);                 // presupuesto global del frame en ms
//     RLT_SetClock(mi_reloj, NULL);   // opcional (defecto: monotonic del sistema)
//     ...por frame:
//     RLT_FrameBegin();
//         RLT_SCOPE(z, "fisica");  ...trabajo...
//         RLT_ENDZ(z);
//         RLT_Count("draws", 42);
//         RLT_Gauge("memoria_kb", 8123.0);
//     RLT_FrameEnd();
//     ...fin: RLT_Shutdown();
//
// Lectura: RLT_N()/RLT_Get()/RLT_Find()/RLT_FrameMs()/RLT_FrameOverBudget().
// Overlay de raylib: rlt_raylib.h (capa fina aparte, opcional).
// Compile-out total: compila con -DRLT_DISABLED y el modulo NO EXISTE
// (las macros se vacian; leccion Tracy: el toggle va a nivel de build).
//
// Restriccion de coste (docs/MOTOR.md): <= 0.05 ms por frame con 16 canales
// activos, cero asignacion dinamica en el camino caliente.

#ifndef RLT_H
#define RLT_H

#include <stdio.h>

// modos de captura (validos tambien en modo fantasma)
#define RLT_CAP_PER_FRAME 1
#define RLT_CAP_SUMMARY   2

#ifdef RLT_DISABLED

// Modo fantasma: mismas firmas, coste cero, sin estado.
typedef struct { int ch; } RLT_Zone;
#define RLT_SCOPE(zvar, name) RLT_Zone zvar = { -1 }; (void)zvar
#define RLT_ENDZ(zvar) ((void)0)
static inline void RLT_Init(double b) { (void)b; }
static inline void RLT_Shutdown(void) {}
static inline void RLT_SetClock(void *fn, void *u) { (void)fn; (void)u; }
static inline void RLT_FrameBegin(void) {}
static inline void RLT_FrameEnd(void) {}
static inline int RLT_Begin(const char *n) { (void)n; return -1; }
static inline void RLT_End(void) {}
static inline int RLT_Count(const char *n, int d) { (void)n; (void)d; return 0; }
static inline int RLT_Gauge(const char *n, double v) { (void)n; (void)v; return 0; }
static inline void RLT_Budget(const char *n, double ms) { (void)n; (void)ms; }
static inline int RLT_N(void) { return 0; }
static inline int RLT_Find(const char *n) { (void)n; return -1; }
static inline double RLT_FrameMs(void) { return 0.0; }
static inline int RLT_FrameOverBudget(void) { return 0; }
static inline void RLT_CaptureStart(FILE *f, int per) { (void)f; (void)per; }
static inline void RLT_CaptureStop(void) {}
static inline unsigned long RLT_FrameChecksum(void) { return 0ul; }

#else // RLT_DISABLED

#ifdef __cplusplus
extern "C" {
#endif

#ifndef RLT_MAX_CHANNELS
#define RLT_MAX_CHANNELS 64   // canales maximos (creacion perezosa por nombre)
#endif
#ifndef RLT_HISTORY
#define RLT_HISTORY 128       // muestras de historia por canal (anillo)
#endif
#ifndef RLT_MAX_DEPTH
#define RLT_MAX_DEPTH 16      // anidacion maxima de scopes
#endif
#define RLT_NAME_MAX 31

enum { RLT_SCOPE_CH = 0, RLT_COUNT_CH = 1, RLT_GAUGE_CH = 2 };

typedef struct {
    char name[RLT_NAME_MAX + 1];
    int  type;            // RLT_SCOPE_CH / RLT_COUNT_CH / RLT_GAUGE_CH
    double budgetMs;      // presupuesto del canal (0 = sin presupuesto)
    // acumuladores del frame en curso
    double frameMs;       // scope: suma de duraciones del frame
    long   frameCount;    // contador: delta del frame
    double frameGauge;    // gauge: ultimo valor del frame
    // historia (anillo) y agregados desde Init
    float  history[RLT_HISTORY];
    int    histLen;       // cuantas muestras validas (max RLT_HISTORY)
    int    histHead;      // siguiente posicion a escribir
    double avgMs, maxMs;  // agregados desde Init (scopes: ms; gauge: valor)
    long   totalCount;
    long   overCount;     // frames que pasaron el presupuesto del canal
    int    over;          // 1 si el frame actual paso su presupuesto
} RLT_Channel;

typedef struct { int ch; double t0; } RLT_Zone;

typedef double (*RLT_ClockFn)(void *user);

// --- ciclo de vida -------------------------------------------------------
void RLT_Init(double frameBudgetMs);   // 0 = sin presupuesto global
void RLT_Shutdown(void);
void RLT_SetClock(RLT_ClockFn fn, void *user); // defecto: monotonic del sistema
void RLT_SetEnabled(int on);           // soft-toggle en runtime (defecto 1)

// --- por frame -----------------------------------------------------------
void RLT_FrameBegin(void);
void RLT_FrameEnd(void);               // cierra scopes colgados, agrega, captura

// --- medicion ------------------------------------------------------------
int  RLT_Begin(const char *name);      // devuelve id de canal (-1 si lleno/off)
void RLT_End(void);                    // cierra el scope abierto mas reciente
int  RLT_Count(const char *name, int delta);
int  RLT_Gauge(const char *name, double value);
void RLT_Budget(const char *name, double ms); // presupuesto por canal

// macros de ergonomia (Tracy): zona con auto-cierre al salir del bloque
#define RLT_SCOPE(zvar, name) RLT_Zone zvar = { RLT_Begin(name), 0.0 }
#define RLT_ENDZ(zvar) RLT_End(); (void)(zvar).ch

// --- lectura -------------------------------------------------------------
typedef struct {
    const char *name;
    int type;
    double ms;            // scope: ms del ultimo frame | gauge: ultimo valor
    long count;           // contador: valor del ultimo frame
    double budgetMs;
    int over;
    const float *history;
    int histLen;
    double avgMs, maxMs;
    long totalCount;
} RLT_Info;

int    RLT_N(void);                    // canales creados
int    RLT_Get(int index, RLT_Info *out);
int    RLT_Find(const char *name);     // id de canal o -1
double RLT_FrameMs(void);              // duracion medida del ultimo frame
int    RLT_FrameOverBudget(void);      // 1 si el frame paso el presupuesto global

// --- captura determinista (oraculo) --------------------------------------
// Modo (bitmask): 1 = fila por frame | 2 = resumen al CaptureStop | 3 = ambos.
// Formato de fila por frame (UNA linea, '\n' final):
//   f;<frame>;<frameMs %.3f>;<over>;<name>:<ms %.3f>/<count>;<name>:...;
// Lineas de resumen (una por canal, al CaptureStop):
//   scope  s;<name>;t;<frames>;<avg %.3f>;<max %.3f>;<framesOver>;
//   gauge  s;<name>;g;<frames>;<avg %.3f>;<max %.3f>;0;
//   cuenta s;<name>;c;<total>;
// RLT_FrameChecksum devuelve FNV-1a de la fila del frame: oraculo sin archivos.
void RLT_CaptureStart(FILE *f, int mode);     // f=NULL imprime a stdout
void RLT_CaptureStop(void);
unsigned long RLT_FrameChecksum(void);        // checksum del ULTIMO frame

#ifdef __cplusplus
}
#endif

#endif // RLT_DISABLED
#endif // RLT_H
