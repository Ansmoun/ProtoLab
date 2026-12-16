/* rlc2 — capa 2D de camera (3): contrato S3 §2D (ficha alfa-S3, Central)
 *
 * SEGUIMIENTO 2D determinista sobre el núcleo de tomas (rlc, v0.1.0):
 * anchor modes (drag-center vs fixed-top-left), límites por lado,
 * suavizado por VELOCIDAD exponencial (no lerp por frame fijo),
 * drag margins por lado con offset acumulado, zoom por eje y
 * teleport con reset del suavizado.
 *
 * C99 puro, cero malloc, cero relojes (dt explícito por Update).
 * Determinista: mismo estado + mismos targets → mismos bytes.
 *
 * Contrato: docs/CAM2D.md. Compile-out: -DRLC2_DISABLED.
 */
#ifndef RLC2_H
#define RLC2_H

#define RLC2_VERSION "rlc2 v0.1.0 (S3-2D)"

#ifdef __cplusplus
extern "C" {
#endif

/* anchor mode (S3 §2D): qué punto de la vista persigue al objetivo */
typedef enum {
    RLC2_ANCHOR_DRAG_CENTER = 0, /* la vista arrastra al objetivo al centro */
    RLC2_ANCHOR_FIXED_TOPLEFT = 1 /* el top-left de la vista persigue al objetivo */
} RLC2_Anchor;

typedef struct {
    float left, top, right, bottom; /* límites del mundo por lado */
} RLC2_Limits;

typedef struct {
    float left, top, right, bottom; /* drag margins en px por lado */
} RLC2_Margins;

typedef struct {
    RLC2_Anchor  anchor;
    RLC2_Limits  limits;   /* si right<=left o bottom<=top: sin límites */
    RLC2_Margins margins;  /* solo aplican en DRAG_CENTER */
    float smooth_k;        /* tasa exponencial (1/s); <=0 = seguimiento seco */
    float view_w, view_h;  /* tamaño de la vista en px (sin zoom) */
    float zoom_x, zoom_y;  /* zoom por eje; <=0 se corrige a 1 */
} RLC2_Cfg;

#ifndef RLC2_DISABLED
/* Inicializa y TELEPORTA al origen (0,0) con la configuración dada.
 * cfg NULL o campos inválidos: se usan los defaults del contrato. */
void RLC2_Init(const RLC2_Cfg* cfg);

/* Zoom por eje (valores <=0 se corrigen a 1; NO re-clampa retroactivo). */
void RLC2_SetZoom(float zx, float zy);

/* Ancla al objetivo SIN suavizado: posición = objetivo (clamped),
 * sin offsets acumulados. Reset completo del seguimiento. */
void RLC2_Teleport(float x, float y);

/* Un paso de seguimiento hacia el objetivo (target en px del mundo).
 * dt <= 0: el paso se ignora (sin estado). */
void RLC2_Update(float dt, float target_x, float target_y);

/* Centro de la vista tras el último Update/Teleport. */
void RLC2_GetCenter(float* cx, float* cy);

/* Top-left de la vista (centro - vista_efectiva/2), ya clamped. */
void RLC2_GetOrigin(float* ox, float* oy);

/* Vista efectiva en px (view / zoom por eje). */
void RLC2_GetView(float* w, float* h);
#endif /* !RLC2_DISABLED */

#ifdef __cplusplus
}
#endif

#ifdef RLC2_DISABLED
/* modo fantasma: el módulo NO EXISTE, la API se vuelve inerte */
typedef int RLC2_AnchorGhost;
static inline void RLC2_Init(const RLC2_Cfg* cfg) { (void)cfg; }
static inline void RLC2_SetZoom(float zx, float zy) { (void)zx; (void)zy; }
static inline void RLC2_Teleport(float x, float y) { (void)x; (void)y; }
static inline void RLC2_Update(float dt, float tx, float ty) { (void)dt; (void)tx; (void)ty; }
static inline void RLC2_GetCenter(float* cx, float* cy) { if (cx) *cx = 0; if (cy) *cy = 0; }
static inline void RLC2_GetOrigin(float* ox, float* oy) { if (ox) *ox = 0; if (oy) *oy = 0; }
static inline void RLC2_GetView(float* w, float* h) { if (w) *w = 0; if (h) *h = 0; }
#endif

#endif /* RLC2_H */
