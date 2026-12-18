/* gshadows — núcleo (matemática de shadow maps; sin raylib, sin malloc) */
#include "gshadows.h"

#include <math.h>
#include <string.h>

typedef struct { float x, y, z; } V3;

static V3 v3(float x, float y, float z) { V3 v = { x, y, z }; return v; }
static V3 cruz(V3 a, V3 b)
{
    return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
              a.x * b.y - a.y * b.x);
}
static float punto(V3 a, V3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
static float norma(V3 a) { return sqrtf(punto(a, a)); }
static V3 escala(V3 a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
static V3 lerp3(V3 a, V3 b, float t)
{
    return v3(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
              a.z + (b.z - a.z) * t);
}

/* matriz column-major 4x4: m[col*4 + fila] */
static GSH_Mat mul(const GSH_Mat* a, const GSH_Mat* b)
{
    GSH_Mat r;
    for (int c = 0; c < 4; ++c)
        for (int f = 0; f < 4; ++f) {
            float s = 0.0f;
            for (int k = 0; k < 4; ++k)
                s += a->m[k * 4 + f] * b->m[c * 4 + k];
            r.m[c * 4 + f] = s;
        }
    return r;
}

const char* GSH_ResultStr(GSH_Result r)
{
    switch (r) {
    case GSH_OK:        return "OK";
    case GSH_ERR_ARGS:  return "ARGS";
    case GSH_ERR_LLENO: return "LLENO";
    }
    return "?";
}

/* splits log-uniformes (I1): puros, verificados contra espejo */
static void splits_de(float near_, float far_, uint32_t n, float lambda,
                      float out[GSH_MAX_CASCADAS + 1])
{
    float raz = powf(far_ / near_, 1.0f / (float)n);
    for (uint32_t i = 0; i <= n; ++i) {
        float lg = near_ * powf(raz, (float)i);
        float un = near_ + (far_ - near_) * ((float)i / (float)n);
        out[i] = un + (lg - un) * lambda;
    }
}

GSH_Result GSH_Calcular(const GSH_Config* c, GSH_Resultado* out)
{
    if (!c || !out) return GSH_ERR_ARGS;
    float dl = norma(v3(c->dir[0], c->dir[1], c->dir[2]));
    if (dl < 1e-8f) return GSH_ERR_ARGS;
    if (!(c->cerca > 0.0f) || c->cerca >= c->lejos) return GSH_ERR_ARGS;
    if (c->cascadas < 2 || c->cascadas > GSH_MAX_CASCADAS)
        return GSH_ERR_ARGS;
    if (c->lambda < 0.0f || c->lambda > 1.0f) return GSH_ERR_ARGS;
    if (c->bias_const < 0.0f || c->bias_slope < 0.0f) return GSH_ERR_ARGS;
    uint32_t mapa = c->mapa ? c->mapa : GSH_MAPA_DEF;

    memset(out, 0, sizeof *out);
    out->ncascadas = c->cascadas;
    out->mapa = mapa;

    /* I2: base de luz ortonormal, f = normalize(dir) */
    V3 f = escala(v3(c->dir[0], c->dir[1], c->dir[2]), 1.0f / dl);
    V3 arriba = v3(0.0f, 1.0f, 0.0f);
    V3 x = cruz(arriba, f);
    if (norma(x) < 1e-6f) {          /* luz ~vertical: arriba alternativo */
        arriba = v3(0.0f, 0.0f, 1.0f);
        x = cruz(arriba, f);
    }
    x = escala(x, 1.0f / norma(x));
    V3 y = cruz(f, x);

    /* vista_luz: rotación con filas x,y,f (column-major) */
    out->vista_luz.m[0] = x.x; out->vista_luz.m[4] = x.y;
    out->vista_luz.m[8] = x.z; out->vista_luz.m[12] = 0.0f;
    out->vista_luz.m[1] = y.x; out->vista_luz.m[5] = y.y;
    out->vista_luz.m[9] = y.z; out->vista_luz.m[13] = 0.0f;
    out->vista_luz.m[2] = f.x; out->vista_luz.m[6] = f.y;
    out->vista_luz.m[10] = f.z; out->vista_luz.m[14] = 0.0f;
    out->vista_luz.m[3] = 0.0f; out->vista_luz.m[7] = 0.0f;
    out->vista_luz.m[11] = 0.0f; out->vista_luz.m[15] = 1.0f;

    splits_de(c->cerca, c->lejos, c->cascadas, c->lambda, out->split);

    float span_total = c->lejos - c->cerca;
    for (uint32_t i = 0; i < c->cascadas; ++i) {
        /* I3: 8 esquinas del slice por interpolación de aristas */
        float d0 = out->split[i], d1 = out->split[i + 1];
        float s0 = (d0 - c->cerca) / span_total;
        float s1 = (d1 - c->cerca) / span_total;
        V3 q[8];                  /* 4 esquinas near + 4 far del slice */
        for (int k = 0; k < 4; ++k) {
            V3 cn = v3(c->esquinas[k][0], c->esquinas[k][1],
                       c->esquinas[k][2]);
            V3 cf = v3(c->esquinas[k + 4][0], c->esquinas[k + 4][1],
                       c->esquinas[k + 4][2]);
            V3 a = lerp3(cn, cf, s0);
            V3 b = lerp3(cn, cf, s1);
            /* a luz (rotación pura) */
            q[k] = v3(punto(x, a), punto(y, a), punto(f, a));
            q[k + 4] = v3(punto(x, b), punto(y, b), punto(f, b));
        }
        V3 mn = q[0], mx = q[0];
        for (int k = 1; k < 8; ++k) {
            if (q[k].x < mn.x) mn.x = q[k].x;
            if (q[k].y < mn.y) mn.y = q[k].y;
            if (q[k].z < mn.z) mn.z = q[k].z;
            if (q[k].x > mx.x) mx.x = q[k].x;
            if (q[k].y > mx.y) mx.y = q[k].y;
            if (q[k].z > mx.z) mx.z = q[k].z;
        }
        /* profundidad con margen = 1x span (oclusores delante) */
        mn.z -= (mx.z - mn.z);
        /* texel snap hacia fuera (I3): floor de min, ceil de max */
        float texel = (mx.x - mn.x) / (float)mapa;
        if (texel <= 0.0f) return GSH_ERR_LLENO;
        mn.x = floorf(mn.x / texel) * texel;
        mn.y = floorf(mn.y / texel) * texel;
        mx.x = ceilf(mx.x / texel) * texel;
        mx.y = ceilf(mx.y / texel) * texel;
        out->texel[i] = texel;

        /* ortho: x,y de [mn,mx] a [-1,1]; z de [mn.z,mx.z] a [0,1] */
        GSH_Mat* p = &out->proj[i];
        float sx = 2.0f / (mx.x - mn.x);
        float sy = 2.0f / (mx.y - mn.y);
        float sz = 1.0f / (mx.z - mn.z);
        p->m[0] = sx;  p->m[5] = sy;  p->m[10] = sz;  p->m[15] = 1.0f;
        p->m[12] = -(mx.x + mn.x) * sx * 0.5f;
        p->m[13] = -(mx.y + mn.y) * sy * 0.5f;
        p->m[14] = -mn.z * sz;
        out->total[i] = mul(p, &out->vista_luz);
    }
    return GSH_OK;
}

uint32_t GSH_CascadaDe(const GSH_Resultado* r, float z_vista)
{
    if (!r) return 0;
    for (uint32_t i = 0; i + 1 < r->ncascadas; ++i)
        if (z_vista < r->split[i + 1]) return i;   /* borde inferior incl. */
    return r->ncascadas - 1;                       /* clamp honesto (I5) */
}

GSH_Result GSH_Coord(const GSH_Resultado* r, uint32_t cascada,
                     const float p[3], float uvz[3])
{
    if (!r || !p || !uvz) return GSH_ERR_ARGS;
    if (cascada >= r->ncascadas) return GSH_ERR_ARGS;
    const GSH_Mat* m = &r->total[cascada];
    float x = m->m[0] * p[0] + m->m[4] * p[1] + m->m[8] * p[2] + m->m[12];
    float y = m->m[1] * p[0] + m->m[5] * p[1] + m->m[9] * p[2] + m->m[13];
    float z = m->m[2] * p[0] + m->m[6] * p[1] + m->m[10] * p[2] + m->m[14];
    uvz[0] = x * 0.5f + 0.5f;
    uvz[1] = y * 0.5f + 0.5f;
    uvz[2] = z * 0.5f + 0.5f;
    return GSH_OK;
}

int GSH_EnSombra(const GSH_Config* c, float z_mapa, float z_recibido,
                 float pendiente)
{
    if (!c) return 0;
    float bias = c->bias_const + c->bias_slope * pendiente;
    return z_recibido - bias > z_mapa;   /* I6: coplanar = iluminado */
}
