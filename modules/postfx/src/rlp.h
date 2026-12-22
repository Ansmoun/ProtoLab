// rlp.h — Post-proceso (modulo 18 de ProtoLab): API publica del NUCLEO.
//
// La CADENA de efectos como DATO: tipos con intensidad 0..1, coste
// declarado, ORDEN CANONICO (paleta->cuantizar->dither->scanline->vineta),
// presupuesto del frame con degradacion automatica por prioridad.
// El nucleo DECIDE que corre; la capa raylib lo APLICA (RT + shaders).
//
// Uso minimo:
//     RLP_Init();
//     RLP_Add(RLP_QUANTIZE, 0.8f, RLP_PRI_HIGH);     // look retro barato
//     RLP_Add(RLP_DITHER,   0.5f, RLP_PRI_HIGH);
//     RLP_Add(RLP_SCANLINE, 0.6f, RLP_PRI_MID);
//     RLP_SetBudget(0.5f);                           // pesos declarados
//     ...por frame:
//     RLP_Tick();                                    // degrada si no cabe
//     // leer la cadena activa con RLP_N()/RLP_Get() y aplicarla
//
// Compile-out: -DRLP_DISABLED (mismo patron que rlt/rla).
//
// Restriccion de coste (docs/ENGINE.md): decidir la cadena <= 0.01 ms en CPU.

#ifndef RLP_H
#define RLP_H

// tipos y prioridades (validos tambien en modo fantasma)
enum {
    RLP_PALETTE = 0,
    RLP_QUANTIZE,
    RLP_DITHER,
    RLP_SCANLINE,
    RLP_VIGNETTE,
    RLP_BLOOM        // caro (peso 0.15): el BACKEND aun no tiene su shader
                     // (RLSW sin GLSL); la capa de decision ya lo gestiona
};
enum { RLP_PRI_LOW = 0, RLP_PRI_MID = 1, RLP_PRI_HIGH = 2 };

#ifdef RLP_DISABLED

typedef struct { int type; float intensity; int priority; int active; } RLP_Eff;
static inline void RLP_Init(void) {}
static inline void RLP_Shutdown(void) {}
static inline int RLP_Add(int type, float intensity, int priority) { (void)type; (void)intensity; (void)priority; return -1; }
static inline void RLP_SetIntensity(int eff, float v) { (void)eff; (void)v; }
static inline void RLP_SetActive(int eff, int on) { (void)eff; (void)on; }
static inline void RLP_SetBudget(float weight) { (void)weight; }
static inline void RLP_SetQuality(int q) { (void)q; }
static inline void RLP_Tick(void) {}
static inline int RLP_N(void) { return 0; }
static inline int RLP_Get(int i, RLP_Eff *out) { (void)i; (void)out; return 0; }
static inline int RLP_GetAt(int pos, RLP_Eff *out) { (void)pos; (void)out; return 0; }
static inline int RLP_Reorder(int type, int pos) { (void)type; (void)pos; return -1; }
static inline float RLP_BudgetUsed(void) { return 0.0f; }
static inline int RLP_ActiveN(void) { return 0; }
static inline int RLPX_Start(int type, int dur) { (void)type; (void)dur; return -1; }
static inline void RLPX_Tick(void) {}
static inline int RLPX_AlphaQ8(void) { return 0; }
static inline int RLPX_Active(void) { return 0; }
static inline int RLPX_Type(void) { return 0; }
static inline void RLPX_Cancel(void) {}

#else // RLP_DISABLED

#ifdef __cplusplus
extern "C" {
#endif

#ifndef RLP_MAX_EFFECTS
#define RLP_MAX_EFFECTS 16
#endif

// tipos de efecto (cada uno = un pase del backend, orden canonico abajo)

// prioridad = orden de SACRIFICIO al degradar (HIGH muere al final)

typedef struct {
    int   type;
    float intensity;      // 0..1
    int   priority;       // RLP_PRI_*
    int   active;         // 1 si el presupuesto la deja correr este frame
    int   on;             // toggle EN VIVO del host (M3-4): 0 = apagado a
                          // mano, independiente del presupuesto
    float weight;         // coste DECLARADO del pase (tabla RLP_DEFAULT_W:
                          // paleta 0.02, cuantizar 0.02, dither 0.03,
                          // scanline 0.01, vineta 0.01, bloom 0.15)
} RLP_Eff;

// --- ciclo de vida --------------------------------------------------------
void RLP_Init(void);
void RLP_Shutdown(void);

// --- cadena (el ORDEN CANONICO es del modulo: Add inserta en su sitio) ----
int   RLP_Add(int type, float intensity, int priority);
void  RLP_SetIntensity(int eff, float v);
void  RLP_SetActive(int eff, int on);   // toggle EN VIVO (M3-4)
void  RLP_SetWeight(int eff, float weight);   // coste declarado del pase
void  RLP_SetBudget(float weightSum);         // 0 = sin presupuesto (todo corre)
void  RLP_SetQuality(int q);                  // escalon 0-3: presets de subconjunto

// --- por frame -------------------------------------------------------------
void  RLP_Tick(void);   // decide la cadena activa segun presupuesto

// --- lectura ---------------------------------------------------------------
int   RLP_N(void);                        // efectos declarados
int   RLP_Get(int i, RLP_Eff *out);       // ranura de TIPO (compat)
int   RLP_GetAt(int pos, RLP_Eff *out);   // POSICION en la cadena (backend)
int   RLP_Reorder(int type, int pos);     // orden en DATOS (default canonico)
int   RLP_ActiveN(void);                  // activos este frame
float RLP_BudgetUsed(void);               // suma de pesos activos
float RLP_BudgetSum(void);                // presupuesto declarado

// --- transiciones (RLPX): overlay como estado de datos del pipeline -------
enum { RLPX_NONE = 0, RLPX_FADE_OUT, RLPX_FADE_IN, RLPX_FLASH };
int  RLPX_Start(int type, int dur_frames); // 0 = OK, -1 arg invalido
void RLPX_Tick(void);                      // UNA llamada por frame
int  RLPX_AlphaQ8(void);                   // 0..255 del overlay
int  RLPX_Active(void);
int  RLPX_Type(void);                      /* RLPX_* vigente (NONE si no) */
void RLPX_Cancel(void);

#ifdef __cplusplus
}
#endif

#endif // RLP_DISABLED
#endif // RLP_H
