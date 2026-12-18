/* gdraw — ProtoLab módulo NUEVO (F0 #8, catálogo §6.10): debug draw.
 *
 * Núcleo C99 headless: primitivas de depuración (líneas, AABBs, OBBs,
 * esferas wireframe, texto flotante) expandidas a streams de vértices
 * COMO DATOS, en orden de inserción estable. El consumidor (capa raylib,
 * F1) dibuja los streams; aquí nunca hay GPU, ni reloj, ni malloc.
 *
 * Contratos (docs/DISENO.md):
 *   - Begin + Add* + End función pura de la secuencia: la misma secuencia
 *     produce los mismos streams BIT A BIT (replay H2 de la casa).
 *   - Cero malloc tras Init: arrays fijos compilables con -D.
 *   - Errores como valores: -1 = argumentos malos / cola llena; fuera de
 *     rango se RECORTA, no explota.
 *   - Compile-out: -DGD_DISABLED (stubs vacíos, ghost test).
 */
#ifndef GDRAW_H
#define GDRAW_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* capacidades fijas (compilables con -D) */
#ifndef GD_MAX_PRIMS
#define GD_MAX_PRIMS 4096
#endif
#ifndef GD_MAX_TEXT
#define GD_MAX_TEXT 256
#endif
#ifndef GD_TEXT_POOL
#define GD_TEXT_POOL 8192
#endif
#ifndef GD_SPHERE_SEG
#define GD_SPHERE_SEG 12
#endif
/* verts por esfera: 3 círculos máximos × SEG segmentos → 3·SEG verts
 * (cada segmento = 2 verts, SEG pares compartiendo el vértice final) */
#define GD_SPHERE_VERTS (3 * GD_SPHERE_SEG * 2)
#define GD_AABB_VERTS   24  /* 12 aristas × 2 */
#define GD_OBB_VERTS    24

typedef uint32_t GDColor; /* 0xRRGGBBAA (r en bits 24..31) */

typedef struct {
    float   x, y, z;
    GDColor c;
} GDVert;

typedef struct {
    float    pos[3];
    GDColor  c;
    uint32_t off; /* offset de la cadena en el pool del frame */
    uint32_t len; /* sin contar el NUL */
} GDTextItem;

typedef struct {
    const GDVert*     lines;  uint32_t nLines;
    const GDVert*     aabb;   uint32_t nAabb;
    const GDVert*     obb;    uint32_t nObb;
    const GDVert*     sphere; uint32_t nSphere;
    const GDTextItem* text;   uint32_t nText;
    const char*       textPool; uint32_t textPoolLen;
    uint32_t          nPrims; /* presupuesto cobrado en el frame */
} GDView;

typedef struct {
    /* estado interno visible para el tamaño estático del consumidor */
    GDVert     lineBuf[GD_MAX_PRIMS * 2];
    GDVert     aabbBuf[(GD_MAX_PRIMS / 12 > 0 ? GD_MAX_PRIMS / 12 : 1) * GD_AABB_VERTS];
    GDVert     obbBuf[(GD_MAX_PRIMS / 12 > 0 ? GD_MAX_PRIMS / 12 : 1) * GD_OBB_VERTS];
    GDVert     sphereBuf[(GD_MAX_PRIMS / (3 * GD_SPHERE_SEG) > 0
                          ? GD_MAX_PRIMS / (3 * GD_SPHERE_SEG) : 1) * GD_SPHERE_VERTS];
    GDTextItem textBuf[GD_MAX_TEXT];
    char       pool[GD_TEXT_POOL];
    /* contadores de escritura del frame en curso */
    uint32_t   nLines, nAabb, nObb, nSphere, nText, textPoolLen;
    uint32_t   nPrims; /* primitivas cobradas (línea=1, cubo=12, esfera=3·SEG) */
    GDView     sealed; /* snapshot del último End (GD_View lo copia) */
} GDDraw;

/* vida: 0 = ok */
int  GD_Init(GDDraw* d);

/* frame */
int  GD_Begin(GDDraw* d);
int  GD_End(GDDraw* d);
void GD_View(GDDraw* d, GDView* out); /* snapshot de solo lectura */

/* primitivas: 0 = ok | -1 = argumentos malos / cola o stream llenos */
int GD_Line(GDDraw* d, const float a[3], const float b[3], GDColor c);
int GD_AABB(GDDraw* d, const float minv[3], const float maxv[3], GDColor c);
int GD_OBB(GDDraw* d, const float centro[3], const float half[3],
           const float m[16], GDColor c);
int GD_Sphere(GDDraw* d, const float centro[3], float radio, GDColor c);
int GD_Text(GDDraw* d, const float pos[3], const char* texto, GDColor c);

#ifdef __cplusplus
}
#endif
#endif /* GDRAW_H */
