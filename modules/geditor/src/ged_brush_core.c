/* ged_brush_core — núcleo del brush por planos. Ver ged_brush.h. */
#include "ged_brush.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef GED_BRUSH_DISABLED

#define GED_BRUSH_EPS 1e-4f

static GED_BPlane B[GED_BRUSH_MAX_PLANES];
static int B_n;

void GED_BrushClear(void)
{
    memset(B, 0, sizeof B);
    B_n = 0;
}

bool GED_BrushPlaneN(float nx, float ny, float nz, float d)
{
    if (B_n == GED_BRUSH_MAX_PLANES) return false;
    if (nx == 0.0f && ny == 0.0f && nz == 0.0f) return false;
    B[B_n].nx = nx;
    B[B_n].ny = ny;
    B[B_n].nz = nz;
    B[B_n].d = d;
    B_n++;
    return true;
}

bool GED_BrushPlane3p(const float p0[3], const float p1[3], const float p2[3])
{
    if (!p0 || !p1 || !p2) return false;
    float ux = p1[0] - p0[0], uy = p1[1] - p0[1], uz = p1[2] - p0[2];
    float vx = p2[0] - p0[0], vy = p2[1] - p0[1], vz = p2[2] - p0[2];
    float nx = uy * vz - uz * vy;
    float ny = uz * vx - ux * vz;
    float nz = ux * vy - uy * vx;
    if (nx == 0.0f && ny == 0.0f && nz == 0.0f) return false; /* colineales */
    float d = nx * p0[0] + ny * p0[1] + nz * p0[2];
    return GED_BrushPlaneN(nx, ny, nz, d);
}

int GED_BrushPlanes(void) { return B_n; }

const GED_BPlane* GED_BrushPlaneAt(int index)
{
    if (index < 0 || index >= B_n) return 0;
    return &B[index];
}

/* punto de corte de 3 planos (Cramer 3x3); false si son dependientes */
static bool corte3(const GED_BPlane* a, const GED_BPlane* b, const GED_BPlane* c,
                   float out[3])
{
    float cx = b->ny * c->nz - b->nz * c->ny; /* M11 */
    float cy = b->nz * c->nx - b->nx * c->nz;
    float cz = b->nx * c->ny - b->ny * c->nx;
    float detail = a->nx * cx + a->ny * cy + a->nz * cz;
    if (fabsf(detail) < GED_BRUSH_EPS) return false;
    float inv = 1.0f / detail;
    float dx = a->d, dy = b->d, dz = c->d;
    float m11 = cx;
    float m21 = a->ny * c->nz - a->nz * c->ny;
    float m31 = a->ny * b->nz - a->nz * b->ny;
    float m12 = b->nx * c->nz - b->nz * c->nx;
    float m22 = a->nx * c->nz - a->nz * c->nx;
    float m32 = a->nx * b->nz - a->nz * b->nx;
    float m13 = b->nx * c->ny - b->ny * c->nx;
    float m23 = a->nx * c->ny - a->ny * c->nx;
    float m33 = a->nx * b->ny - a->ny * b->nx;
    out[0] = (dx * m11 - dy * m21 + dz * m31) * inv;
    out[1] = (-dx * m12 + dy * m22 - dz * m32) * inv;
    out[2] = (dx * m13 - dy * m23 + dz * m33) * inv;
    return true;
}

static bool inside(const float p[3])
{
    for (int i = 0; i < B_n; i++) {
        float dot = B[i].nx * p[0] + B[i].ny * p[1] + B[i].nz * p[2];
        if (dot > B[i].d + GED_BRUSH_EPS) return false;
    }
    return true;
}

bool GED_BrushAABB(float mn[3], float mx[3])
{
    if (!mn || !mx || B_n < 4) return false; /* un volumen necesita >= 4 planos */
    float mnx = 0, mny = 0, mnz = 0, mxx = 0, mxy = 0, mxz = 0;
    int vertices = 0;
    for (int i = 0; i < B_n; i++)
        for (int j = i + 1; j < B_n; j++)
            for (int k = j + 1; k < B_n; k++) {
                float p[3];
                if (!corte3(&B[i], &B[j], &B[k], p)) continue;
                if (!inside(p)) continue;
                if (vertices == 0) {
                    mnx = mxx = p[0];
                    mny = mxy = p[1];
                    mnz = mxz = p[2];
                } else {
                    if (p[0] < mnx) mnx = p[0];
                    if (p[0] > mxx) mxx = p[0];
                    if (p[1] < mny) mny = p[1];
                    if (p[1] > mxy) mxy = p[1];
                    if (p[2] < mnz) mnz = p[2];
                    if (p[2] > mxz) mxz = p[2];
                }
                vertices++;
            }
    if (vertices == 0) return false;
    mn[0] = mnx; mn[1] = mny; mn[2] = mnz;
    mx[0] = mxx; mx[1] = mxy; mx[2] = mxz;
    return true;
}

int GED_BrushSave(char* out, int cap)
{
    if (!out || cap <= 0) return -1;
    int n = 0;
#define APP(s)                                     \
    do {                                           \
        int len = (int)strlen(s);                  \
        if (n + len >= cap) return -1;             \
        memcpy(out + n, s, (size_t)len);           \
        n += len;                                  \
    } while (0)
    APP("BRUSH 1\n");
    char line[96];
    for (int i = 0; i < B_n; i++) {
        int len = snprintf(line, sizeof line, "p %g %g %g %g\n",
                           (double)B[i].nx, (double)B[i].ny, (double)B[i].nz,
                           (double)B[i].d);
        if (len < 0 || n + len >= cap) return -1;
        memcpy(out + n, line, (size_t)len);
        n += len;
    }
#undef APP
    out[n] = 0;
    return n;
}

bool GED_BrushLoad(const char* text)
{
    if (!text) return false;
    GED_BPlane respaldo[GED_BRUSH_MAX_PLANES];
    int respaldo_n = B_n;
    memcpy(respaldo, B, sizeof(GED_BPlane) * (size_t)B_n);

    GED_BPlane fresh[GED_BRUSH_MAX_PLANES];
    int fresh_n = 0;
    const char* p = text;
    char tok[64];

    /* cabecera "BRUSH 1" en su propia línea */
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    int tn = 0;
    while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
        if (tn + 1 >= (int)sizeof tok) goto fail;
        tok[tn++] = *p++;
    }
    tok[tn] = 0;
    if (strcmp(tok, "BRUSH") != 0) goto fail;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '1') goto fail;
    while (*p && *p != '\n') p++;
    if (*p == '\n') p++;

    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
        if (!*p) break;
        tn = 0;
        while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
            if (tn + 1 >= (int)sizeof tok) goto fail;
            tok[tn++] = *p++;
        }
        tok[tn] = 0;
        if (strcmp(tok, "p") != 0) goto fail;
        if (fresh_n >= GED_BRUSH_MAX_PLANES) goto fail;
        char* fin = 0;
        float v[4];
        for (int c = 0; c < 4; c++) {
            while (*p == ' ' || *p == '\t') p++;
            v[c] = strtof(p, &fin);
            if (fin == p) goto fail;
            p = fin;
        }
        if (v[0] == 0.0f && v[1] == 0.0f && v[2] == 0.0f) goto fail;
        fresh[fresh_n].nx = v[0];
        fresh[fresh_n].ny = v[1];
        fresh[fresh_n].nz = v[2];
        fresh[fresh_n].d = v[3];
        fresh_n++;
    }
    memcpy(B, fresh, sizeof(GED_BPlane) * (size_t)fresh_n);
    B_n = fresh_n;
    return true;

fail:
    memcpy(B, respaldo, sizeof(GED_BPlane) * (size_t)respaldo_n);
    B_n = respaldo_n;
    return false;
}

#endif /* GED_BRUSH_DISABLED */
