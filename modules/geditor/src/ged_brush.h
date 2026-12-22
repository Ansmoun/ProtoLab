/* ged_brush — geditor (P-06) S5 §orden 5 (última): BRUSH POR PLANOS.
 * Primitiva de autoría estilo .map de la época (Quake/TrenchBroom, concepto
 * citado, sin transcripción): un brush es la intersección CONVEXA de
 * semi-espacios; cada plano lleva normal EXTERIOR n y umbral d, interior
 * = { x : n·x <= d }.
 *
 * Sin malloc, sin relojes, determinista: el AABB se calcula resolviendo
 * TODOS los triples de planos (Cramer 3x3, O(n³) con n <= 8) y quedándose
 * con los vértices que satisfacen todos los planos (eps fijo).
 * Las primitivas se serializan a epair de texto para guardarlas en una
 * propiedad STR del documento (GEDSCENE).
 * Compile-out: -DGED_BRUSH_DISABLED.
 */
#ifndef GED_BRUSH_H
#define GED_BRUSH_H

#define GED_BRUSH_VERSION "ged-brush v0.1.0 (S5-orden5-brush-planos)"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef GED_BRUSH_DISABLED

#ifndef GED_BRUSH_MAX_PLANES
#define GED_BRUSH_MAX_PLANES 8
#endif

typedef struct {
    float nx, ny, nz, d;
} GED_BPlane;

void GED_BrushClear(void);

/* Plano directo (normal exterior, NO se normaliza: queda como venga). */
bool GED_BrushPlaneN(float nx, float ny, float nz, float d);

/* Plano estilo .map: definido por 3 puntos; normal = cross(p1-p0, p2-p0)
 * (el autor ordena la winding para que quede EXTERIOR), d = n·p0.
 * Tres puntos colineales (normal nula) = rechazo. */
bool GED_BrushPlane3p(const float p0[3], const float p1[3], const float p2[3]);

int  GED_BrushPlanes(void);
const GED_BPlane* GED_BrushPlaneAt(int index); /* 0 si fuera de rango */

/* AABB del brush: false si está vacío (0 planos o ningún vértice válido). */
bool GED_BrushAABB(float mn[3], float mx[3]);

/* Serialización epair de texto: "BRUSH 1\np nx ny nz d\n..." (notación %g).
 * Save devuelve bytes (sin \0) o -1 si NO cabe (brush intacto).
 * Load es ATÓMICO: ante cualquier error el brush queda como estaba. */
int  GED_BrushSave(char* out, int cap);
bool GED_BrushLoad(const char* text);

#else /* GED_BRUSH_DISABLED */

typedef int GED_BPlaneGhost;
static inline void GED_BrushClear(void) {}
static inline bool GED_BrushPlaneN(float a,float b,float c,float d){(void)a;(void)b;(void)c;(void)d;return false;}
static inline bool GED_BrushPlane3p(const float a[3],const float b[3],const float c[3]){(void)a;(void)b;(void)c;return false;}
static inline int GED_BrushPlanes(void) { return 0; }
static inline const void* GED_BrushPlaneAt(int i) { (void)i; return 0; }
static inline bool GED_BrushAABB(float mn[3], float mx[3]) { (void)mn;(void)mx; return false; }
static inline int GED_BrushSave(char* o, int c) { (void)o;(void)c; return -1; }
static inline bool GED_BrushLoad(const char* t) { (void)t; return false; }

#endif /* GED_BRUSH_DISABLED */

#ifdef __cplusplus
}
#endif
#endif /* GED_BRUSH_H */
