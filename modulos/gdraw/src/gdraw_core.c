/* gdraw_core.c — núcleo de gdraw (F0): primitivas → streams como datos.
 *
 * Ver docs/DISENO.md para el contrato. Puntos clave:
 *   - expansión a vértices EN la primitiva (End es O(1): sella contadores)
 *   - tablas estáticas de círculo (misma fórmula que repite el oráculo)
 *   - rechazo con -1 SIN efecto parcial (nada queda a medias)
 *   - presupuesto en "primitivas cobradas": línea=1, cubo=12, esfera=3·SEG
 *   - frame memory (ficha T7): Begin descarga el frame anterior entero
 */
#include "gdraw.h"

#include <math.h>
#include <string.h>

#ifndef GD_DISABLED

#define GD_LINE_COST   1u
#define GD_CUBE_COST   12u
#define GD_SPHERE_COST (3u * GD_SPHERE_SEG)

#define GD_AABB_CAP   (sizeof d->aabbBuf / sizeof d->aabbBuf[0])
#define GD_OBB_CAP    (sizeof d->obbBuf / sizeof d->obbBuf[0])
#define GD_SPHERE_CAP (sizeof d->sphereBuf / sizeof d->sphereBuf[0])

/* 12 aristas del cubo (índices de los 8 corners, en pares) */
static const uint8_t GD_ARISTAS[12][2] = {
    {0, 1}, {1, 3}, {3, 2}, {2, 0}, /* cara z- */
    {4, 5}, {5, 7}, {7, 6}, {6, 4}, /* cara z+ */
    {0, 4}, {1, 5}, {2, 6}, {3, 7}, /* verticales */
};

/* tabla de círculo: c[i]=cos(2πi/SEG), s[i]=sin(2πi/SEG) — el oráculo
 * repite la MISMA fórmula y compara bit a bit */
static float g_cos[GD_SPHERE_SEG], g_sin[GD_SPHERE_SEG];

int GD_Init(GDDraw* d)
{
    if (!d) return -1;
    memset(d, 0, sizeof *d);
    for (int i = 0; i < GD_SPHERE_SEG; i++) {
        double t = 2.0 * 3.14159265358979323846 * (double)i /
                   (double)GD_SPHERE_SEG;
        g_cos[i] = (float)cos(t);
        g_sin[i] = (float)sin(t);
    }
    d->sealed.lines = d->lineBuf;
    d->sealed.aabb = d->aabbBuf;
    d->sealed.obb = d->obbBuf;
    d->sealed.sphere = d->sphereBuf;
    d->sealed.text = d->textBuf;
    d->sealed.textPool = d->pool;
    return 0;
}

int GD_Begin(GDDraw* d)
{
    if (!d) return -1;
    d->nLines = d->nAabb = d->nObb = d->nSphere = 0;
    d->nText = d->textPoolLen = d->nPrims = 0;
    return 0;
}

int GD_End(GDDraw* d)
{
    if (!d) return -1;
    d->sealed.nLines = d->nLines;
    d->sealed.nAabb = d->nAabb;
    d->sealed.nObb = d->nObb;
    d->sealed.nSphere = d->nSphere;
    d->sealed.nText = d->nText;
    d->sealed.textPoolLen = d->textPoolLen;
    d->sealed.nPrims = d->nPrims;
    return 0;
}

void GD_View(GDDraw* d, GDView* out)
{
    if (!out) return;
    if (!d) { memset(out, 0, sizeof *out); return; }
    *out = d->sealed;
}

/* presupuesto: 0 si la primitiva de coste `coste` cabe; -1 si no */
static int presupuesto(GDDraw* d, uint32_t coste)
{
    if (d->nPrims + coste > GD_MAX_PRIMS) return -1;
    d->nPrims += coste;
    return 0;
}

int GD_Line(GDDraw* d, const float a[3], const float b[3], GDColor c)
{
    if (!d || !a || !b) return -1;
    if (d->nLines + 2 > sizeof d->lineBuf / sizeof d->lineBuf[0]) return -1;
    if (presupuesto(d, GD_LINE_COST) != 0) return -1;
    GDVert* v = d->lineBuf + d->nLines;
    v[0].x = a[0]; v[0].y = a[1]; v[0].z = a[2]; v[0].c = c;
    v[1].x = b[0]; v[1].y = b[1]; v[1].z = b[2]; v[1].c = c;
    d->nLines += 2;
    return 0;
}

/* escribe las 12 aristas de los 8 corners en dst; devuelve verts escritos */
static uint32_t aristas_cubo(GDVert* dst, const float corners[8][3], GDColor c)
{
    for (int e = 0; e < 12; e++) {
        uint8_t i0 = GD_ARISTAS[e][0], i1 = GD_ARISTAS[e][1];
        GDVert* v = dst + e * 2;
        v[0].x = corners[i0][0]; v[0].y = corners[i0][1];
        v[0].z = corners[i0][2]; v[0].c = c;
        v[1].x = corners[i1][0]; v[1].y = corners[i1][1];
        v[1].z = corners[i1][2]; v[1].c = c;
    }
    return 24;
}

/* corner j del AABB: bit 0..2 de j = lado max en x,y,z */
static void corners_aabb(const float minv[3], const float maxv[3],
                         float corners[8][3])
{
    for (int j = 0; j < 8; j++) {
        corners[j][0] = (j & 1) ? maxv[0] : minv[0];
        corners[j][1] = (j & 2) ? maxv[1] : minv[1];
        corners[j][2] = (j & 4) ? maxv[2] : minv[2];
    }
}

int GD_AABB(GDDraw* d, const float minv[3], const float maxv[3], GDColor c)
{
    if (!d || !minv || !maxv) return -1;
    if (d->nAabb + 24 > GD_AABB_CAP) return -1;
    if (presupuesto(d, GD_CUBE_COST) != 0) return -1;
    float corners[8][3];
    corners_aabb(minv, maxv, corners);
    d->nAabb += aristas_cubo(d->aabbBuf + d->nAabb, corners, c);
    return 0;
}

/* v' = M·v con M column-major (m[4j+i] = fila i, col j) — convención
 * gmath: la matriz ACTÚA sobre el vector */
static void transforma(const float m[16], const float v[3], float out[3])
{
    for (int i = 0; i < 3; i++)
        out[i] = m[0 * 4 + i] * v[0] + m[1 * 4 + i] * v[1] +
                 m[2 * 4 + i] * v[2];
    out[0] += m[3 * 4 + 0];
    out[1] += m[3 * 4 + 1];
    out[2] += m[3 * 4 + 2];
}

int GD_OBB(GDDraw* d, const float centro[3], const float half[3],
           const float m[16], GDColor c)
{
    if (!d || !centro || !half || !m) return -1;
    if (d->nObb + 24 > GD_OBB_CAP) return -1;
    if (presupuesto(d, GD_CUBE_COST) != 0) return -1;
    float corners[8][3];
    for (int j = 0; j < 8; j++) {
        float v[3] = {(j & 1) ? half[0] : -half[0],
                      (j & 2) ? half[1] : -half[1],
                      (j & 4) ? half[2] : -half[2]};
        float mundo[3];
        transforma(m, v, mundo);
        corners[j][0] = mundo[0] + centro[0];
        corners[j][1] = mundo[1] + centro[1];
        corners[j][2] = mundo[2] + centro[2];
    }
    d->nObb += aristas_cubo(d->obbBuf + d->nObb, corners, c);
    return 0;
}

/* círculo máximo en el plano indicado; SEG segmentos = 2·SEG verts */
static uint32_t circulo(GDVert* dst, const float centro[3], float radio,
                        int plano, GDColor c)
{
    uint32_t n = 0;
    for (int i = 0; i < GD_SPHERE_SEG; i++) {
        int j = (i + 1) % GD_SPHERE_SEG;
        GDVert* v = dst + n;
        if (plano == 0) { /* XY */
            v[0].x = centro[0] + radio * g_cos[i];
            v[0].y = centro[1] + radio * g_sin[i];
            v[0].z = centro[2];
            v[1].x = centro[0] + radio * g_cos[j];
            v[1].y = centro[1] + radio * g_sin[j];
            v[1].z = centro[2];
        } else if (plano == 1) { /* XZ */
            v[0].x = centro[0] + radio * g_cos[i];
            v[0].y = centro[1];
            v[0].z = centro[2] + radio * g_sin[i];
            v[1].x = centro[0] + radio * g_cos[j];
            v[1].y = centro[1];
            v[1].z = centro[2] + radio * g_sin[j];
        } else { /* YZ */
            v[0].x = centro[0];
            v[0].y = centro[1] + radio * g_cos[i];
            v[0].z = centro[2] + radio * g_sin[i];
            v[1].x = centro[0];
            v[1].y = centro[1] + radio * g_cos[j];
            v[1].z = centro[2] + radio * g_sin[j];
        }
        v[0].c = c;
        v[1].c = c;
        n += 2;
    }
    return n;
}

int GD_Sphere(GDDraw* d, const float centro[3], float radio, GDColor c)
{
    if (!d || !centro || !(radio > 0.0f)) return -1;
    if (d->nSphere + GD_SPHERE_VERTS > GD_SPHERE_CAP) return -1;
    if (presupuesto(d, GD_SPHERE_COST) != 0) return -1;
    uint32_t n = d->nSphere;
    n += circulo(d->sphereBuf + n, centro, radio, 0, c);
    n += circulo(d->sphereBuf + n, centro, radio, 1, c);
    n += circulo(d->sphereBuf + n, centro, radio, 2, c);
    d->nSphere = n;
    return 0;
}

int GD_Text(GDDraw* d, const float pos[3], const char* texto, GDColor c)
{
    if (!d || !pos || !texto || !*texto) return -1;
    uint32_t len = (uint32_t)strlen(texto);
    if (d->nText >= GD_MAX_TEXT) return -1;
    if (d->textPoolLen + len + 1 > GD_TEXT_POOL) return -1; /* entero o nada */
    if (presupuesto(d, GD_LINE_COST) != 0) return -1;
    GDTextItem* it = d->textBuf + d->nText;
    it->pos[0] = pos[0]; it->pos[1] = pos[1]; it->pos[2] = pos[2];
    it->c = c;
    it->off = d->textPoolLen;
    it->len = len;
    memcpy(d->pool + d->textPoolLen, texto, len + 1);
    d->textPoolLen += len + 1;
    d->nText++;
    return 0;
}

#else /* GD_DISABLED: stubs de la casa (build final sin debug draw) */

int GD_Init(GDDraw* d) { (void)d; return -1; }
int GD_Begin(GDDraw* d) { (void)d; return -1; }
int GD_End(GDDraw* d) { (void)d; return -1; }
void GD_View(GDDraw* d, GDView* out)
{ (void)d; if (out) memset(out, 0, sizeof *out); }
int GD_Line(GDDraw* d, const float a[3], const float b[3], GDColor c)
{ (void)d; (void)a; (void)b; (void)c; return -1; }
int GD_AABB(GDDraw* d, const float minv[3], const float maxv[3], GDColor c)
{ (void)d; (void)minv; (void)maxv; (void)c; return -1; }
int GD_OBB(GDDraw* d, const float centro[3], const float half[3],
           const float m[16], GDColor c)
{ (void)d; (void)centro; (void)half; (void)m; (void)c; return -1; }
int GD_Sphere(GDDraw* d, const float centro[3], float radio, GDColor c)
{ (void)d; (void)centro; (void)radio; (void)c; return -1; }
int GD_Text(GDDraw* d, const float pos[3], const char* texto, GDColor c)
{ (void)d; (void)pos; (void)texto; (void)c; return -1; }

#endif /* GD_DISABLED */
