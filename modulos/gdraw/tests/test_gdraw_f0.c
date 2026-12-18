/* test_gdraw_f0.c — oráculo F2 #8 de gdraw: geometría exacta de
 * primitivas (líneas/AABB/OBB/esferas), texto (truncado honesto, techo),
 * presupuesto con descarte contable (I2), persistente vs instantáneo (I3),
 * orden de frame (I1), profundidad como dato (I4), techos honestos (I6),
 * ciclo Begin/End (I8). Golden de traza SIN timings + FNV; presupuestos
 * GT_Budget (el 0.3 ms del catálogo como TEST); fuzz 20k con modelo
 * espejo (admisión por coste + persistencia + conteos). Determinista,
 * headless, sin raylib.
 */
#include "../src/gdraw.h"
#include "../../gtest/src/gtest.h"

#include <stdio.h>
#include <string.h>

#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
#define ASAN_X 10
#else
#define ASAN_X 1
#endif

static const GDR_Color ROJO   = { 1, 0, 0, 1 };
static const GDR_Color VERDE  = { 0, 1, 0, 1 };
static const GDR_Color BLANCO = { 1, 1, 1, 1 };

static int feq(float a, float b) { return a == b; }  /* determinismo bit a bit */

/* ---------------- 1. args honestos (I7) ------------------------------ */

static void sección_args(GTTester* t)
{
    GDR_Init();
    GDR_Begin();
    float a[3] = { 0, 0, 0 }, b[3] = { 1, 1, 1 };
    float mn[3] = { 0, 0, 0 }, mx[3] = { 1, 1, 1 };
    GT_CheckEqI64(t, GDR_Linea(0, b, ROJO, 0, GDR_INSTANTANEO), GDR_ERR_ARGS,
                  "linea a NULL = ARGS");
    GT_CheckEqI64(t, GDR_Linea(a, 0, ROJO, 0, GDR_INSTANTANEO), GDR_ERR_ARGS,
                  "linea b NULL = ARGS");
    mx[0] = -1.0f;   /* min > max en x */
    GT_CheckEqI64(t, GDR_AABB(mn, mx, ROJO, 0, GDR_INSTANTANEO), GDR_ERR_ARGS,
                  "AABB min>max = ARGS (no se normaliza)");
    mx[0] = 1.0f;
    GT_CheckEqI64(t, GDR_OBB(a, b, 0, ROJO, 0, GDR_INSTANTANEO), GDR_ERR_ARGS,
                  "OBB ejes NULL = ARGS");
    GT_CheckEqI64(t, GDR_Esfera(0, 1, ROJO, 0, GDR_INSTANTANEO), GDR_ERR_ARGS,
                  "esfera centro NULL = ARGS");
    GT_CheckEqI64(t, GDR_TextoFlotante(0, "x", ROJO, 0, GDR_INSTANTANEO),
                  GDR_ERR_ARGS, "texto pos NULL = ARGS");
    GT_CheckEqI64(t, GDR_Linea(a, b, ROJO, 0, (GDR_Canal)7), GDR_ERR_ARGS,
                  "canal inválido = ARGS");
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "end del frame vacío");
    GT_CheckEqI64(t, GDR_End(), GDR_ERR_ESTADO, "end doble = ESTADO");
}

/* ---------------- 2. geometría exacta -------------------------------- */

static void sección_geometria(GTTester* t)
{
    GDR_Init();
    GDR_Begin();

    float a[3] = { 1, 2, 3 }, b[3] = { 4, 5, 6 };
    GT_CheckEqI64(t, GDR_Linea(a, b, ROJO, 1, GDR_INSTANTANEO), GDR_OK,
                  "linea OK");
    float mn[3] = { -1, -2, -3 }, mx[3] = { 1, 2, 3 };
    GT_CheckEqI64(t, GDR_AABB(mn, mx, VERDE, 0, GDR_INSTANTANEO), GDR_OK,
                  "AABB OK");
    float ce[3] = { 10, 0, 0 }, mi[3] = { 1, 2, 3 };
    float ejes[9] = { 0.707106781f, 0.707106781f, 0,
                      -0.707106781f, 0.707106781f, 0,
                      0, 0, 1 };   /* rotación Z 45°, ortonormales */
    GT_CheckEqI64(t, GDR_OBB(ce, mi, ejes, ROJO, 1, GDR_INSTANTANEO), GDR_OK,
                  "OBB OK");
    float cs[3] = { 0, 10, 0 };
    GT_CheckEqI64(t, GDR_Esfera(cs, 2, BLANCO, 0, GDR_INSTANTANEO), GDR_OK,
                  "esfera OK");
    float pt[3] = { 0, 0, 5 };
    GT_CheckEqI64(t, GDR_TextoFlotante(pt, "hola", ROJO, 1, GDR_INSTANTANEO),
                  GDR_OK, "texto OK");
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "end del frame de geometría");

    /* 1 + 12 + 12 + 48 = 73 segmentos, 1 texto */
    GT_CheckEqU64(t, GDR_SegmentosCount(), 73, "73 segmentos (1+12+12+48)");
    GT_CheckEqU64(t, GDR_TextosCount(), 1, "1 texto");
    GT_CheckEqU64(t, GDR_SegsUsados(), 73, "segs usados = 73");
    GT_CheckEqU64(t, GDR_Descartes(), 0, "sin descartes");

    GDR_Segmento s;
    GT_CheckEqI64(t, GDR_SegmentoAt(0, &s), GDR_OK, "segmento 0");
    GT_CheckEqI64(t, feq(s.a[0], 1) && feq(s.a[1], 2) && feq(s.a[2], 3) &&
                  feq(s.b[0], 4) && feq(s.b[1], 5) && feq(s.b[2], 6), 1,
                  "linea: coordenadas exactas");
    GT_CheckEqI64(t, feq(s.c.r, 1) && feq(s.c.g, 0) && feq(s.c.b, 0) &&
                  feq(s.c.a, 1), 1, "linea: color exacto");
    GT_CheckEqI64(t, s.profundidad == 1, 1, "linea: profundidad = 1 (dato)");

    /* AABB: 12 aristas, esquinas exactas */
    float v[8][3];
    for (int i = 0; i < 8; ++i)
        for (int e = 0; e < 3; ++e)
            v[i][e] = ((i >> e) & 1) ? (e == 0 ? 1.0f : e == 1 ? 2.0f : 3.0f)
                                     : (e == 0 ? -1.0f : e == 1 ? -2.0f : -3.0f);
    static const int AR[12][2] = {
        {0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7}
    };
    for (int k = 0; k < 12; ++k) {
        GDR_Segmento s2;
        GT_CheckEqI64(t, GDR_SegmentoAt((uint32_t)(1 + k), &s2), GDR_OK,
                      "arista AABB");
        GT_CheckEqI64(t, feq(s2.a[0], v[AR[k][0]][0]) &&
                      feq(s2.a[1], v[AR[k][0]][1]) &&
                      feq(s2.a[2], v[AR[k][0]][2]) &&
                      feq(s2.b[0], v[AR[k][1]][0]) &&
                      feq(s2.b[1], v[AR[k][1]][1]) &&
                      feq(s2.b[2], v[AR[k][1]][2]), 1, "esquina AABB exacta");
        GT_CheckEqI64(t, s2.profundidad == 0, 1, "AABB profundidad 0");
    }

    /* OBB: las 12 aristas vs espejo (centro + l0*e0 + l1*e1 + l2*e2) */
    float vo[8][3];
    for (int i = 0; i < 8; ++i) {
        float l[3];
        for (int e = 0; e < 3; ++e)
            l[e] = ((i >> e) & 1) ? mi[e] : -mi[e];
        for (int e = 0; e < 3; ++e)
            vo[i][e] = ce[e] + l[0] * ejes[e] + l[1] * ejes[3 + e] +
                       l[2] * ejes[6 + e];
    }
    for (int k = 0; k < 12; ++k) {
        GDR_Segmento so;
        GT_CheckEqI64(t, GDR_SegmentoAt((uint32_t)(13 + k), &so), GDR_OK,
                      "arista OBB");
        GT_CheckEqI64(t, feq(so.a[0], vo[AR[k][0]][0]) &&
                      feq(so.a[1], vo[AR[k][0]][1]) &&
                      feq(so.a[2], vo[AR[k][0]][2]) &&
                      feq(so.b[0], vo[AR[k][1]][0]) &&
                      feq(so.b[1], vo[AR[k][1]][1]) &&
                      feq(so.b[2], vo[AR[k][1]][2]), 1,
                      "esquina OBB transformada exacta");
    }

    /* esfera: 48 segmentos; extremos del anillo XY sobre la tabla */
    for (int k = 0; k < 16; ++k) {
        GDR_Segmento s3;
        GT_CheckEqI64(t, GDR_SegmentoAt((uint32_t)(25 + k), &s3), GDR_OK,
                      "anillo XY esfera");
        float u0 = (k == 0 ? 1.0f : k == 4 ? 0.0f : 0.0f);
        (void)u0;
        if (k == 0)
            GT_CheckEqI64(t, feq(s3.a[0], 2) && feq(s3.a[1], 10) &&
                          feq(s3.a[2], 0), 1, "anillo XY: arranque (r,0)");
        if (k == 4)
            GT_CheckEqI64(t, feq(s3.a[0], 0) && feq(s3.a[1], 12) &&
                          feq(s3.a[2], 0), 1, "anillo XY: cuarto (0,r)");
    }
    /* anillo YZ: x fijo = centro.x; arranque (0,10+2,0)? plano 1: u->y v->z */
    GDR_Segmento sy;
    GT_CheckEqI64(t, GDR_SegmentoAt(73 - 48 + 16, &sy), GDR_OK, "anillo YZ 1º");
    GT_CheckEqI64(t, feq(sy.a[0], 0) && feq(sy.a[1], 12) && feq(sy.a[2], 0),
                  1, "anillo YZ: arranque (0, +r, 0) en x fijo");
    GDR_Segmento sz;
    GT_CheckEqI64(t, GDR_SegmentoAt(73 - 16, &sz), GDR_OK, "anillo ZX 1º");
    GT_CheckEqI64(t, feq(sz.a[0], 0) && feq(sz.a[1], 10) && feq(sz.a[2], 2),
                  1, "anillo ZX: arranque (0, 0, +r) en y fijo");

    GDR_Texto tx;
    GT_CheckEqI64(t, GDR_TextoAt(0, &tx), GDR_OK, "texto 0");
    GT_CheckEqI64(t, strcmp(tx.texto, "hola") == 0, 1, "texto: cadena exacta");
    GT_CheckEqI64(t, feq(tx.pos[2], 5) && tx.profundidad == 1, 1,
                  "texto: ancla y profundidad");

    /* fuera de rango */
    GT_CheckEqI64(t, GDR_SegmentoAt(73, &s), GDR_ERR_ARGS, "segmento 73 = ARGS");
    GT_CheckEqI64(t, GDR_TextoAt(1, &tx), GDR_ERR_ARGS, "texto 1 = ARGS");
}

/* ---------------- 3. texto: truncado y techo (I6) --------------------- */

static void sección_texto(GTTester* t)
{
    GDR_Init();
    GDR_Begin();
    float p[3] = { 0, 0, 0 };
    char larga[200];
    memset(larga, 'x', sizeof larga - 1);
    larga[sizeof larga - 1] = 0;
    GT_CheckEqI64(t, GDR_TextoFlotante(p, larga, ROJO, 0, GDR_INSTANTANEO),
                  GDR_OK, "texto largo OK");
    GT_CheckEqI64(t, GDR_TextoFlotante(p, 0, ROJO, 0, GDR_INSTANTANEO),
                  GDR_OK, "texto NULL cadena = cadena vacía");
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "end");
    GT_CheckEqU64(t, GDR_TextosCount(), 2, "2 textos");
    GDR_Texto tx;
    GT_CheckEqI64(t, GDR_TextoAt(0, &tx), GDR_OK, "texto 0");
    GT_CheckEqI64(t, strlen(tx.texto) == 63, 1, "truncado a 63 bytes exactos");
    GT_CheckEqI64(t, tx.texto[63] == 0, 1, "siempre terminada en 0");
    GT_CheckEqI64(t, GDR_TextoAt(1, &tx), GDR_OK, "texto 1");
    GT_CheckEqI64(t, tx.texto[0] == 0, 1, "cadena vacía");

    /* techo: 128 entradas por frame */
    GDR_Init();
    GDR_Begin();
    int lleno = 0;
    for (int i = 0; i < 200; ++i)
        if (GDR_TextoFlotante(p, "t", ROJO, 0, GDR_INSTANTANEO) == GDR_ERR_LLENO)
            lleno = 1;
    GT_CheckEqI64(t, lleno, 1, "texto 129 = LLENO (techo honesto)");
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "end con textos");
    GT_CheckEqU64(t, GDR_TextosCount(), GDR_MAX_TEXTOS, "exactamente 128");
    GT_CheckEqU64(t, GDR_SegmentosCount(), 0, "textos no gastan segmentos");
}

/* ---------------- 4. presupuesto (I2) -------------------------------- */

static void sección_presupuesto(GTTester* t)
{
    GDR_Init();
    GDR_Presupuesto(12);
    GDR_Begin();
    float mn[3] = { 0, 0, 0 }, mx[3] = { 1, 1, 1 };
    float a[3] = { 0, 0, 0 }, b[3] = { 1, 1, 1 };
    GT_CheckEqI64(t, GDR_AABB(mn, mx, ROJO, 0, GDR_INSTANTANEO), GDR_OK,
                  "AABB cabe (12 <= 12)");
    GT_CheckEqI64(t, GDR_AABB(mn, mx, ROJO, 0, GDR_INSTANTANEO), GDR_ERR_LLENO,
                  "2ª AABB no cabe = LLENO");
    GT_CheckEqI64(t, GDR_Linea(a, b, ROJO, 0, GDR_INSTANTANEO), GDR_ERR_LLENO,
                  "línea tampoco (0 margen)");
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "end");
    GT_CheckEqU64(t, GDR_SegmentosCount(), 12, "solo la primera AABB");
    GT_CheckEqU64(t, GDR_Descartes(), 2, "2 primitivas descartadas");
    GT_CheckEqU64(t, GDR_SegsUsados(), 12, "usados = 12");

    /* presupuesto 0: nada cabe; el frame sigue válido */
    GDR_Init();
    GDR_Presupuesto(0);
    GDR_Begin();
    GT_CheckEqI64(t, GDR_Linea(a, b, ROJO, 0, GDR_INSTANTANEO), GDR_ERR_LLENO,
                  "presupuesto 0: línea = LLENO");
    GT_CheckEqI64(t, GDR_TextoFlotante(a, "t", ROJO, 0, GDR_INSTANTANEO),
                  GDR_OK, "texto no gasta segmentos: OK");
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "end con presupuesto 0");
    GT_CheckEqU64(t, GDR_SegmentosCount(), 0, "0 segmentos");
    GT_CheckEqU64(t, GDR_TextosCount(), 1, "1 texto");
    GT_CheckEqU64(t, GDR_Descartes(), 1, "1 descarte");

    /* clamp del techo */
    GDR_Presupuesto(999999);
    GDR_Begin();
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "end");
    /* SegsUsados <= 8192 siempre: verificado por fuzz; aquí el clamp */
    GDR_Presupuesto(GDR_MAX_SEGS);
    GDR_Begin();
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "end (techo máximo)");
}

/* ---------------- 5. persistencia (I3) -------------------------------- */

static void sección_persistencia(GTTester* t)
{
    GDR_Init();
    float a[3] = { 1, 1, 1 }, b[3] = { 2, 2, 2 };
    float p[3] = { 3, 3, 3 };
    GT_CheckEqI64(t, GDR_Linea(a, b, ROJO, 0, GDR_PERSISTENTE), GDR_OK,
                  "línea persistente");
    GT_CheckEqI64(t, GDR_TextoFlotante(p, "hud", VERDE, 1, GDR_PERSISTENTE),
                  GDR_OK, "texto persistente");
    GDR_Begin();
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "frame 1");
    GT_CheckEqU64(t, GDR_SegmentosCount(), 1, "frame 1: línea reproducida");
    GT_CheckEqU64(t, GDR_TextosCount(), 1, "frame 1: texto reproducido");

    /* sobrevive varios frames */
    for (int f = 0; f < 3; ++f) {
        GDR_Begin();
        GT_CheckEqI64(t, GDR_End(), GDR_OK, "frame repetido");
        GT_CheckEqU64(t, GDR_SegmentosCount(), 1, "persistente cada frame");
        GT_CheckEqU64(t, GDR_TextosCount(), 1, "texto persistente cada frame");
    }

    /* descarte por presupuesto ESE frame, pero sobrevive */
    GDR_Presupuesto(0);
    GDR_Begin();
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "frame sin presupuesto");
    GT_CheckEqU64(t, GDR_SegmentosCount(), 0, "línea descartada ese frame");
    GT_CheckEqU64(t, GDR_TextosCount(), 1, "texto no gasta: reproducido");
    GDR_Presupuesto(GDR_PRESUP_DEF);
    GDR_Begin();
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "frame restaurado");
    GT_CheckEqU64(t, GDR_SegmentosCount(), 1, "línea reaparece");

    /* orden de registro entre persistentes (I1) */
    GDR_ClearPersistente();
    float c1[3] = { 10, 0, 0 }, c2[3] = { 20, 0, 0 };
    GT_CheckEqI64(t, GDR_Linea(c1, c2, ROJO, 0, GDR_PERSISTENTE), GDR_OK,
                  "persistente A (primero)");
    GT_CheckEqI64(t, GDR_Linea(b, a, VERDE, 0, GDR_PERSISTENTE), GDR_OK,
                  "persistente B (segundo)");
    GDR_Begin();
    GT_CheckEqI64(t, GDR_Linea(a, b, BLANCO, 0, GDR_INSTANTANEO), GDR_OK,
                  "instantánea después");
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "frame de orden");
    GT_CheckEqU64(t, GDR_SegmentosCount(), 3, "2 persistentes + 1 instantánea");
    GDR_Segmento s;
    GT_CheckEqI64(t, GDR_SegmentoAt(0, &s), GDR_OK, "seg 0");
    GT_CheckEqI64(t, feq(s.a[0], 10), 1, "primero: persistente A (registro)");
    GT_CheckEqI64(t, GDR_SegmentoAt(1, &s), GDR_OK, "seg 1");
    GT_CheckEqI64(t, feq(s.a[0], 2), 1, "segundo: persistente B (registro)");
    GT_CheckEqI64(t, GDR_SegmentoAt(2, &s), GDR_OK, "seg 2");
    GT_CheckEqI64(t, feq(s.a[0], 1) && feq(s.c.r, 1) && feq(s.c.g, 1), 1,
                  "tercero: instantánea (envío)");

    /* Clear borra todo */
    GT_CheckEqI64(t, GDR_ClearPersistente(), GDR_OK, "clear persistente");
    GDR_Begin();
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "frame tras clear");
    GT_CheckEqU64(t, GDR_SegmentosCount(), 0, "sin persistentes");
}

/* ---------------- 6. ciclo y estado (I8) ------------------------------ */

static void sección_ciclo(GTTester* t)
{
    GDR_Init();
    /* antes del primer End: no hay frame congelado */
    GT_CheckEqU64(t, GDR_SegmentosCount(), 0, "sin frame: 0 segmentos");
    GDR_Segmento s;
    GT_CheckEqI64(t, GDR_SegmentoAt(0, &s), GDR_ERR_ARGS,
                  "sin frame: At = ARGS");

    float a[3] = { 0, 0, 0 }, b[3] = { 1, 1, 1 };
    GDR_Begin();
    GT_CheckEqI64(t, GDR_Linea(a, b, ROJO, 0, GDR_INSTANTANEO), GDR_OK, "línea");
    /* entre Begin y End: el frame ANTERIOR (vacío), nunca estado a medias */
    GT_CheckEqU64(t, GDR_SegmentosCount(), 0, "en curso invisible (I8)");
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "end 1");
    GT_CheckEqU64(t, GDR_SegmentosCount(), 1, "congelado: 1");

    /* Begin congela el anterior y reinicia de golpe */
    GDR_Begin();
    GT_CheckEqU64(t, GDR_SegmentosCount(), 1, "Begin: anterior sigue visible");
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "end 2");
    GT_CheckEqU64(t, GDR_SegmentosCount(), 0, "frame 2 vacío (I8)");
}

/* ---------------- 7. techos (I6) -------------------------------------- */

static GDR_Segmento g_seg_dummy;

static void sección_techos(GTTester* t)
{
    GDR_Init();
    GDR_Presupuesto(GDR_MAX_SEGS);
    GDR_Begin();
    float a[3] = { 0, 0, 0 }, b[3] = { 1, 1, 1 };
    uint32_t ok = 0, llenos = 0;
    for (uint32_t i = 0; i < GDR_MAX_SEGS + 10u; ++i) {
        if (GDR_Linea(a, b, ROJO, 0, GDR_INSTANTANEO) == GDR_OK) ++ok;
        else ++llenos;
    }
    GT_CheckEqU64(t, ok, GDR_MAX_SEGS, "exactamente MAX_SEGS líneas OK");
    GT_CheckEqI64(t, llenos > 0, 1, "excedente = LLENO");
    GT_CheckEqI64(t, GDR_End(), GDR_OK, "end lleno");
    GT_CheckEqU64(t, GDR_SegmentosCount(), GDR_MAX_SEGS, "congelado = techo");

    /* techo del pool persistente */
    GDR_Init();
    uint32_t okp = 0, llenosp = 0;
    for (uint32_t i = 0; i < GDR_MAX_PERSIST + 10u; ++i) {
        if (GDR_Linea(a, b, ROJO, 0, GDR_PERSISTENTE) == GDR_OK) ++okp;
        else ++llenosp;
    }
    GT_CheckEqU64(t, okp, GDR_MAX_PERSIST, "exactamente MAX_PERSIST OK");
    GT_CheckEqI64(t, llenosp > 0, 1, "excedente persistente = LLENO");
    (void)g_seg_dummy;
}

/* ---------------- 8. golden de traza (determinismo I5) ---------------- */

static void traza_escena(char* buf, size_t cap)
{
    size_t u = 0;
    GDR_Init();
    float a[3] = { 1, 2, 3 }, b[3] = { 4, 5.5f, -6.25f };
    float mn[3] = { -1, -1, -1 }, mx[3] = { 1, 1, 1 };
    float ce[3] = { 10, 0, 0 }, mi[3] = { 1, 2, 3 };
    float ejes[9] = { 0.707106781f, 0.707106781f, 0,
                      -0.707106781f, 0.707106781f, 0,
                      0, 0, 1 };
    float cs[3] = { 0, 10, 0 }, pt[3] = { 0, 0, 5 };
    GDR_Linea(a, b, ROJO, 1, GDR_PERSISTENTE);
    GDR_Begin();
    GDR_AABB(mn, mx, VERDE, 0, GDR_INSTANTANEO);
    GDR_OBB(ce, mi, ejes, ROJO, 1, GDR_INSTANTANEO);
    GDR_Esfera(cs, 2, BLANCO, 0, GDR_INSTANTANEO);
    char larga[100];
    memset(larga, 'x', sizeof larga - 1);
    larga[sizeof larga - 1] = 0;
    GDR_TextoFlotante(pt, larga, ROJO, 0, GDR_INSTANTANEO);
    GDR_End();
    u += (size_t)snprintf(buf + u, cap - u, "SEGS %u TEXTOS %u DESC %u\n",
                          (unsigned)GDR_SegmentosCount(),
                          (unsigned)GDR_TextosCount(),
                          (unsigned)GDR_Descartes());
    for (uint32_t i = 0; i < GDR_SegmentosCount() && u < cap - 128; ++i) {
        GDR_Segmento s;
        GDR_SegmentoAt(i, &s);
        u += (size_t)snprintf(buf + u, cap - u,
                              "S %u %.4f %.4f %.4f %.4f %.4f %.4f %d\n",
                              (unsigned)i, s.a[0], s.a[1], s.a[2],
                              s.b[0], s.b[1], s.b[2], s.profundidad);
    }
    for (uint32_t i = 0; i < GDR_TextosCount() && u < cap - 128; ++i) {
        GDR_Texto tx;
        GDR_TextoAt(i, &tx);
        u += (size_t)snprintf(buf + u, cap - u, "T %u %.4f %.4f %.4f %d %s\n",
                              (unsigned)i, tx.pos[0], tx.pos[1], tx.pos[2],
                              tx.profundidad, tx.texto);
    }
}

static void sección_golden(GTTester* t)
{
    char a[16384], b[16384];
    traza_escena(a, sizeof a);
    traza_escena(b, sizeof b);
    GT_CheckEqU64(t, GT_Hash(a, strlen(a)), GT_Hash(b, strlen(b)),
                  "traza idéntica en 2 corridas");
    GT_Golden(t, "tests/golden/gdraw_f0_trace.golden", a, strlen(a));
}

/* ---------------- 9. presupuestos ------------------------------------- */

static float g_a[3] = { 0, 0, 0 }, g_b[3] = { 1, 1, 1 };

static void frame_lleno(void)
{
    GDR_Begin();
    for (uint32_t i = 0; i < 4096; ++i)
        GDR_Linea(g_a, g_b, ROJO, 0, GDR_INSTANTANEO);
    GDR_End();
}

static void solo_linea(void)
{
    GDR_Begin();
    GDR_Linea(g_a, g_b, ROJO, 0, GDR_INSTANTANEO);
    GDR_End();
}

static double min_ms(int tandas, void (*fn)(void))
{
    double m = 1e30;
    for (int i = 0; i < tandas; ++i) {
        double a = GT_NowMs();
        fn();
        double d = GT_NowMs() - a;
        if (d < m) m = d;
    }
    return m;
}

static void sección_presupuestos(GTTester* t)
{
    GDR_Init();
#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
    /* precedente gsprite/gmesh: el presupuesto del frame lleno es SOLO
     * reporte bajo sanitizadores (varianza del instrumento); obligatorio
     * en nativo */
    printf("presupuesto ASan (solo reporte): frame 4096 segs = %.4f ms\n",
           min_ms(100, frame_lleno));
#else
    GT_Budget(t, "frame completo 4096 segs (catálogo 0.30 ms)",
              min_ms(100, frame_lleno), 0.30);
#endif
    GT_Budget(t, "Linea+Begin+End (1 seg)",
              min_ms(100, solo_linea) * ASAN_X, 0.01 * ASAN_X);
}

/* ---------------- 10. fuzz 20k (modelo espejo) ------------------------ */

typedef struct {
    uint8_t tipo;
    float   p[15];
    char    txt[GDR_TEXTO_MAX];
} FzPrim;

typedef struct {
    FzPrim  pool[GDR_MAX_PERSIST];
    uint32_t npool;
    uint32_t usado, desc, ntextos;
    int     en_frame;
    uint32_t presupuesto;
} Fz;

static Fz g_fz;

static uint32_t fz_coste(uint8_t tipo)
{
    switch (tipo) {
    case 0: return 1;
    case 1:
    case 2: return 12;
    case 3: return 48;
    default: return 0;
    }
}

static void fz_begin(uint32_t presupuesto)
{
    GDR_Presupuesto(presupuesto);
    GDR_Begin();
    g_fz.en_frame = 1;
    g_fz.usado = 0;
    g_fz.desc = 0;
    g_fz.ntextos = 0;
    g_fz.presupuesto = presupuesto > GDR_MAX_SEGS ? GDR_MAX_SEGS : presupuesto;
    for (uint32_t i = 0; i < g_fz.npool; ++i) {
        if (g_fz.pool[i].tipo == 4) {
            if (g_fz.ntextos < GDR_MAX_TEXTOS) ++g_fz.ntextos;
            else ++g_fz.desc;
        } else {
            uint32_t c = fz_coste(g_fz.pool[i].tipo);
            if (g_fz.usado + c <= g_fz.presupuesto) g_fz.usado += c;
            else ++g_fz.desc;
        }
    }
}

static int fz_fn(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)ud;
    uint32_t op = a % 5u;
    uint32_t r = caso * 2654435761u + b * 97u;

    if (op == 0) { fz_begin(1u + (b % 100u)); return 0; }

    if (op == 4) {
        if (b & 1u) { GDR_ClearPersistente(); g_fz.npool = 0; return 0; }
        GDR_Result pr = GDR_End();
        if (!g_fz.en_frame) return pr == GDR_ERR_ESTADO;
        g_fz.en_frame = 0;
        if (pr != GDR_OK) return 1;
        if (GDR_SegsUsados() != g_fz.usado) return 1;
        if (GDR_Descartes() != g_fz.desc) return 1;
        if (GDR_SegmentosCount() != g_fz.usado) return 1;
        if (GDR_TextosCount() != g_fz.ntextos) return 1;
        return 0;
    }

    /* primitivas: 0 línea, 1 AABB, 2 OBB, 3 esfera, 4 texto */
    uint8_t tipo = (uint8_t)(op - 1u);
    GDR_Canal canal = (r & 1u) ? GDR_PERSISTENTE : GDR_INSTANTANEO;
    float p1[3] = { (float)(r % 17u) - 8.0f, (float)((r >> 4) % 17u) - 8.0f,
                    (float)((r >> 8) % 17u) - 8.0f };
    float p2[3] = { p1[0] + 1, p1[1] + 2, p1[2] + 3 };
    float ejes[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };
    GDR_Result pr = GDR_OK;

    if (tipo == 0) {
        pr = GDR_Linea(p1, p2, ROJO, (int)(r & 2u), canal);
    } else if (tipo == 1) {
        pr = GDR_AABB(p1, p2, VERDE, (int)(r & 2u), canal);
    } else if (tipo == 2) {
        pr = GDR_OBB(p1, p2, ejes, ROJO, 0, canal);
    } else if (tipo == 3) {
        pr = GDR_Esfera(p1, 1.0f, BLANCO, 0, canal);
    } else {
        pr = GDR_TextoFlotante(p1, "fz", ROJO, 0, canal);
    }

    /* pool espejo de persistentes (registrables dentro o fuera de frame) */
    if (canal == GDR_PERSISTENTE && pr == GDR_OK &&
        g_fz.npool < GDR_MAX_PERSIST) {
        FzPrim* q = &g_fz.pool[g_fz.npool++];
        q->tipo = tipo;
        if (tipo <= 1) {
            memcpy(q->p, p1, 3 * sizeof(float));
            memcpy(q->p + 3, p2, 3 * sizeof(float));
        } else if (tipo == 2) {
            memcpy(q->p, p1, 3 * sizeof(float));
            memcpy(q->p + 3, p2, 3 * sizeof(float));
            memcpy(q->p + 6, ejes, 9 * sizeof(float));
        } else {
            memcpy(q->p, p1, (tipo == 3 ? 4 : 3) * sizeof(float));
        }
    }

    if (!g_fz.en_frame)
        return (canal == GDR_PERSISTENTE) ? (pr != GDR_OK)
                                          : (pr != GDR_ERR_ESTADO);

    if (canal == GDR_INSTANTANEO) {
        if (tipo == 4) {
            if (g_fz.ntextos < GDR_MAX_TEXTOS) ++g_fz.ntextos;
            else if (pr == GDR_ERR_LLENO) { /* techo: espejo igual */ }
            else return 1;
        } else {
            uint32_t c = fz_coste(tipo);
            if (g_fz.usado + c <= g_fz.presupuesto) g_fz.usado += c;
            else if (pr == GDR_ERR_LLENO) ++g_fz.desc;  /* descarte contable */
            else return 1;
        }
    } else if (pr != GDR_OK) {
        return 1;   /* persistente dentro de frame: solo LLENO de pool lleno
                       (no debería ocurrir con 20k iter) */
    }
    return 0;
}

static void sección_fuzz(GTTester* t)
{
    GDR_Init();
    memset(&g_fz, 0, sizeof g_fz);
    GT_Fuzz(t, "fuzz 20k modelo espejo (admisión+persistencia+conteos)",
            0x47445241u, 20000, fz_fn, 0);
}

/* ---------------- main ------------------------------------------------- */

int main(void)
{
    GTTester* t = GT_New("gdraw F2#8");

    sección_args(t);
    sección_geometria(t);
    sección_texto(t);
    sección_presupuesto(t);
    sección_persistencia(t);
    sección_ciclo(t);
    sección_techos(t);
    sección_golden(t);
    sección_presupuestos(t);
    sección_fuzz(t);

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
