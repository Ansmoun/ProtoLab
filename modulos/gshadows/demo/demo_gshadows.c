/* demo_gshadows.c — demo headless de gshadows (F3 #11): fases EXIT 0.
 * Escena fija con luz oblicua y frustum de cámara; calcula la cascada,
 * verifica contención, selección y bias sin GPU ni raylib.
 */
#include "../src/gshadows.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int fases_ok = 0, fases_total = 0;
#define FASE(cond, nombre) do { \
    ++fases_total; \
    if (cond) { ++fases_ok; printf("fase %d %-46s OK\n", fases_total, nombre); } \
    else      printf("fase %d %-46s FALLO\n", fases_total, nombre); \
} while (0)

int main(void)
{
    GSH_Config c;
    GSH_Resultado r;
    memset(&c, 0, sizeof c);
    c.dir[0] = 0.35f; c.dir[1] = -0.9f; c.dir[2] = 0.25f;
    for (int k = 0; k < 4; ++k) {
        c.esquinas[k][0]     = (k & 1) ? 8.0f : -8.0f;
        c.esquinas[k][1]     = (k & 2) ? 6.0f : -6.0f;
        c.esquinas[k][2]     = -0.5f;
        c.esquinas[k + 4][0] = (k & 1) ? 90.0f : -90.0f;
        c.esquinas[k + 4][1] = (k & 2) ? 60.0f : -60.0f;
        c.esquinas[k + 4][2] = -250.0f;
    }
    c.cerca = 0.5f; c.lejos = 250.0f;
    c.cascadas = 3; c.mapa = 1024; c.lambda = 0.65f;
    c.bias_const = 0.0015f; c.bias_slope = 1.0f;

    FASE(GSH_Calcular(&c, &r) == GSH_OK, "calcular 3 cascadas");

    int mono = 1;
    for (uint32_t i = 0; i < r.ncascadas; ++i)
        if (!(r.split[i] < r.split[i + 1])) mono = 0;
    FASE(mono && r.split[0] == c.cerca &&
         fabsf(r.split[r.ncascadas] - c.lejos) < 1e-3f,
         "splits log-uniformes sane");

    const float* m = r.vista_luz.m;
    float x[3] = { m[0], m[4], m[8] };
    float y[3] = { m[1], m[5], m[9] };
    float f[3] = { m[2], m[6], m[10] };
    float dxx = x[0] * x[0] + x[1] * x[1] + x[2] * x[2];
    float dyy = y[0] * y[0] + y[1] * y[1] + y[2] * y[2];
    float dff = f[0] * f[0] + f[1] * f[1] + f[2] * f[2];
    float dxy = x[0] * y[0] + x[1] * y[1] + x[2] * y[2];
    FASE(fabsf(dxx - 1) < 1e-5f && fabsf(dyy - 1) < 1e-5f &&
         fabsf(dff - 1) < 1e-5f && fabsf(dxy) < 1e-5f,
         "base de luz ortonormal");

    int dentro = 1;
    float span = c.lejos - c.cerca;
    for (uint32_t i = 0; i < r.ncascadas; ++i)
        for (int k = 0; k < 4; ++k) {
            float s = ((r.split[i] + r.split[i + 1]) * 0.5f - c.cerca) / span;
            const float* cn = c.esquinas[k];
            const float* cf = c.esquinas[k + 4];
            float p[3], uvz[3];
            for (int e = 0; e < 3; ++e)
                p[e] = cn[e] + (cf[e] - cn[e]) * s;
            if (GSH_Coord(&r, i, p, uvz) != GSH_OK) dentro = 0;
            if (uvz[0] < -1e-3f || uvz[0] > 1.0f + 1e-3f ||
                uvz[1] < -1e-3f || uvz[1] > 1.0f + 1e-3f ||
                uvz[2] < -1e-3f || uvz[2] > 1.0f + 1e-3f) dentro = 0;
        }
    FASE(dentro, "centros de slice dentro de su mapa");

    FASE(GSH_CascadaDe(&r, 2.0f) == 0 &&
         GSH_CascadaDe(&r, r.split[1]) == 1 &&
         GSH_CascadaDe(&r, 99999.0f) == r.ncascadas - 1,
         "seleccion de cascada (borde inferior inclusive, clamp)");

    FASE(GSH_EnSombra(&c, 0.5f, 0.5f, 0.0f) == 0 &&
         GSH_EnSombra(&c, 0.5f, 0.9f, 0.0f) == 1 &&
         GSH_EnSombra(&c, 0.5f, 0.4f, 0.0f) == 0,
         "bias: coplanar iluminado, atras en sombra");

    printf("cascadas=%u mapa=%u\n", r.ncascadas, r.mapa);
    for (uint32_t i = 0; i < r.ncascadas; ++i)
        printf("  cascada %u: split [%.3g, %.3g] texel %.4g\n",
               (unsigned)i, r.split[i], r.split[i + 1], r.texel[i]);

    printf("demo_gshadows: %d/%d fases OK -> EXIT %d\n",
           fases_ok, fases_total, fases_ok == fases_total ? 0 : 1);
    return fases_ok == fases_total ? 0 : 1;
}
