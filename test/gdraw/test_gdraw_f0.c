/* test_gdraw_f0 — oráculo F0 de gdraw (gtest, la casa).
 *
 * Contrato: docs/DISENO.md. Estrategia de la casa:
 *   - checks contabilizados con números exactos (aristas de cubo, tabla
 *     de círculo repetida con la MISMA fórmula del núcleo, M·v column-major)
 *   - rechazo SIN efecto parcial (el frame queda igual tras un -1)
 *   - gemelos memcmp (misma secuencia = mismos streams byte a byte)
 *   - fuzz 20k contra modelo espejo (presupuesto + capacidad, nunca
 *     overflow) + golden del digest del frame
 *   - presupuesto GT_Budget (Begin + Adds mezclados + End ≤ 0.30 ms)
 */
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "../../modules/gdraw/src/gdraw.h"
#include "gtest.h"

static uint64_t digest_frame(const GDView* v) {
    /* FNV-1a sobre TODOS los streams: orden de recorrido fijo */
    uint64_t h = 1469598103934665603ull;
    uint32_t ns[5] = {v->nLines, v->nAabb, v->nObb, v->nSphere, v->nText};
    for (int i = 0; i < 5; i++) {
        h ^= ns[i];
        h *= 1099511628211ull;
    }
    h ^= v->nPrims;
    h *= 1099511628211ull;
    for (uint32_t i = 0; i < v->nLines; i++) {
        const float f[3] = {v->lines[i].x, v->lines[i].y, v->lines[i].z};
        h ^= v->lines[i].c;
        h *= 1099511628211ull;
        for (int k = 0; k < 3; k++) {
            uint32_t bits;
            memcpy(&bits, &f[k], 4);
            h ^= bits;
            h *= 1099511628211ull;
        }
    }
    const GDVert* cubos[2] = {v->aabb, v->obb};
    uint32_t ncubos[2] = {v->nAabb, v->nObb};
    for (int s = 0; s < 2; s++)
        for (uint32_t i = 0; i < ncubos[s]; i++) {
            const float f[3] = {cubos[s][i].x, cubos[s][i].y, cubos[s][i].z};
            h ^= cubos[s][i].c;
            h *= 1099511628211ull;
            for (int k = 0; k < 3; k++) {
                uint32_t bits;
                memcpy(&bits, &f[k], 4);
                h ^= bits;
                h *= 1099511628211ull;
            }
        }
    for (uint32_t i = 0; i < v->nSphere; i++) {
        const float f[3] = {v->sphere[i].x, v->sphere[i].y, v->sphere[i].z};
        h ^= v->sphere[i].c;
        h *= 1099511628211ull;
        for (int k = 0; k < 3; k++) {
            uint32_t bits;
            memcpy(&bits, &f[k], 4);
            h ^= bits;
            h *= 1099511628211ull;
        }
    }
    for (uint32_t i = 0; i < v->nText; i++) {
        h ^= v->text[i].c;
        h *= 1099511628211ull;
        for (int k = 0; k < 3; k++) {
            uint32_t bits;
            memcpy(&bits, &v->text[i].pos[k], 4);
            h ^= bits;
            h *= 1099511628211ull;
        }
        for (uint32_t k = 0; k < v->text[i].len; k++) {
            h ^= (uint8_t)v->textPool[v->text[i].off + k];
            h *= 1099511628211ull;
        }
    }
    return h;
}

/* checks geométricos de UNA primitiva: la expansión exacta */
static int fase_primitivas(GTTester* t) {
    GDDraw d;
    GT_CheckEqI64(t, GD_Init(&d), 0, "init");
    GDView v;

    /* línea: 2 verts TAL CUAL (el núcleo no interpreta el espacio) */
    float a[3] = {1.5f, -2.f, 3.25f}, b[3] = {0.f, 0.f, 0.f};
    GT_CheckEqI64(t, GD_Line(&d, a, b, 0xFF0000FFu), 0, "line ok");
    GD_End(&d);
    GD_View(&d, &v);
    GT_CheckEqU64(t, v.nLines, 2, "línea = 2 verts");
    GT_CheckEqU64(t, v.nPrims, 1, "línea cuesta 1 primitiva");
    GT_Check(t, v.lines[0].x == 1.5f && v.lines[0].y == -2.f &&
                    v.lines[0].z == 3.25f && v.lines[0].c == 0xFF0000FFu,
             "vert A copiado tal cual");
    GT_Check(t, v.lines[1].x == 0.f && v.lines[1].c == 0xFF0000FFu,
             "vert B copiado tal cual");

    /* AABB: 12 aristas × 2 = 24 verts; corners por bit (j&1 → max.x) */
    float mn[3] = {0.f, 0.f, 0.f}, mx[3] = {1.f, 2.f, 3.f};
    GD_Begin(&d);
    GT_CheckEqI64(t, GD_AABB(&d, mn, mx, 0x00FF00FFu), 0, "aabb ok");
    GD_End(&d);
    GD_View(&d, &v);
    GT_CheckEqU64(t, v.nAabb, 24, "aabb = 24 verts");
    GT_CheckEqU64(t, v.nPrims, 12, "cubo cuesta 12");
    /* arista 0 = (0,1): corners 0 (000) y 1 (001 → max.x) */
    GT_Check(t, v.aabb[0].x == 0.f && v.aabb[0].y == 0.f && v.aabb[0].z == 0.f,
             "corner 000 = min");
    GT_Check(t, v.aabb[1].x == 1.f && v.aabb[1].y == 0.f && v.aabb[1].z == 0.f,
             "corner 001 = max.x");
    /* las 12 aristas del diseño (tabla GD_ARISTAS) */
    static const uint8_t esp[12][2] = {{0,1},{1,3},{3,2},{2,0},{4,5},{5,7},
                                       {7,6},{6,4},{0,4},{1,5},{2,6},{3,7}};
    bool aristas_ok = true;
    for (int e = 0; e < 12 && aristas_ok; e++) {
        const GDVert* p = v.aabb + e * 2;
        int i0 = esp[e][0], i1 = esp[e][1];
        float c0[3] = {(i0 & 1) ? 1.f : 0.f, (i0 & 2) ? 2.f : 0.f,
                       (i0 & 4) ? 3.f : 0.f};
        float c1[3] = {(i1 & 1) ? 1.f : 0.f, (i1 & 2) ? 2.f : 0.f,
                       (i1 & 4) ? 3.f : 0.f};
        if (memcmp(&p[0].x, c0, 12) != 0 || memcmp(&p[1].x, c1, 12) != 0)
            aristas_ok = false;
    }
    GT_Check(t, aristas_ok, "12 aristas en orden de inserción exacto");

    /* OBB: identidad debe dar el MISMO cubo que el AABB equivalente
     * (M·v column-major con M = I + traslación (10,0,0)) */
    float centro[3] = {10.f, 0.f, 0.f}, half[3] = {0.5f, 1.f, 1.5f};
    float mI[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    GD_Begin(&d);
    GD_OBB(&d, centro, half, mI, 0xFFFFFFFFu);
    GD_End(&d);
    GD_View(&d, &v);
    GT_CheckEqU64(t, v.nObb, 24, "obb = 24 verts");
    bool obb_ok = true;
    for (uint32_t i = 0; i < 24 && obb_ok; i++) {
        float esperado[3];
        /* comparación por pares de arista: el vert i pertenece a la
         * arista e=i/2 y es su extremo lado=i%2 (tabla esp[]) */
        int e = (int)(i / 2), lado = (int)(i % 2);
        int idx = esp[e][lado];
        esperado[0] = 10.f + ((idx & 1) ? 0.5f : -0.5f);
        esperado[1] = (idx & 2) ? 1.f : -1.f;
        esperado[2] = (idx & 4) ? 1.5f : -1.5f;
        if (memcmp(&v.obb[i].x, esperado, 12) != 0) obb_ok = false;
    }
    GT_Check(t, obb_ok, "OBB con M=I y centro (10,0,0) = AABB desplazado (M·v)");

    /* esfera: 3 círculos × SEG segmentos × 2 verts; tabla de círculo
     * EXACTA (misma fórmula que el núcleo) */
    float c0[3] = {0.f, 0.f, 0.f};
    GD_Begin(&d);
    GT_CheckEqI64(t, GD_Sphere(&d, c0, 2.f, 0xFFFF00FFu), 0, "esfera ok");
    GD_End(&d);
    GD_View(&d, &v);
    GT_CheckEqU64(t, v.nSphere, 3 * GD_SPHERE_SEG * 2,
                  "esfera = 3 círculos × SEG × 2 verts");
    GT_CheckEqU64(t, v.nPrims, 3 * GD_SPHERE_SEG, "esfera cuesta 3·SEG");
    bool sph_ok = true;
    for (int plano = 0; plano < 3 && sph_ok; plano++)
        for (int i = 0; i < GD_SPHERE_SEG && sph_ok; i++) {
            int j = (i + 1) % GD_SPHERE_SEG;
            const GDVert* p = v.sphere +
                              (uint32_t)(plano * GD_SPHERE_SEG + i) * 2;
            float e0[3], e1[3];
            float ci = (float)cos(2.0 * 3.14159265358979323846 * i / GD_SPHERE_SEG);
            float si = (float)sin(2.0 * 3.14159265358979323846 * i / GD_SPHERE_SEG);
            float cj = (float)cos(2.0 * 3.14159265358979323846 * j / GD_SPHERE_SEG);
            float sj = (float)sin(2.0 * 3.14159265358979323846 * j / GD_SPHERE_SEG);
            if (plano == 0) {
                e0[0] = 2.f * ci; e0[1] = 2.f * si; e0[2] = 0.f;
                e1[0] = 2.f * cj; e1[1] = 2.f * sj; e1[2] = 0.f;
            } else if (plano == 1) {
                e0[0] = 2.f * ci; e0[1] = 0.f; e0[2] = 2.f * si;
                e1[0] = 2.f * cj; e1[1] = 0.f; e1[2] = 2.f * sj;
            } else {
                e0[0] = 0.f; e0[1] = 2.f * ci; e0[2] = 2.f * si;
                e1[0] = 0.f; e1[1] = 2.f * cj; e1[2] = 2.f * sj;
            }
            if (memcmp(&p[0].x, e0, 12) != 0 || memcmp(&p[1].x, e1, 12) != 0)
                sph_ok = false;
        }
    GT_Check(t, sph_ok, "círculos XY/XZ/YZ con cos/sin bit a bit");
    /* radio <= 0 se rechaza */
    GD_Begin(&d);
    GT_CheckEqI64(t, GD_Sphere(&d, c0, 0.f, 1u), -1, "radio 0 rechazado");
    GT_CheckEqI64(t, GD_Sphere(&d, c0, -1.f, 1u), -1, "radio negativo");
    GD_End(&d);
    GD_View(&d, &v);
    GT_CheckEqU64(t, v.nSphere, 0, "sin efecto parcial tras radio inválido");

    /* texto: copia al pool, len sin NUL, entero o nada */
    GD_Begin(&d);
    float tp[3] = {1.f, 2.f, 3.f};
    GT_CheckEqI64(t, GD_Text(&d, tp, "hola", 0x11223344u), 0, "texto ok");
    GT_CheckEqI64(t, GD_Text(&d, tp, "", 1u), -1, "texto vacío rechazado");
    GT_CheckEqI64(t, GD_Text(&d, tp, NULL, 1u), -1, "texto NULL rechazado");
    GD_End(&d);
    GD_View(&d, &v);
    GT_CheckEqU64(t, v.nText, 1, "un texto");
    GT_CheckEqU64(t, v.text[0].len, 4, "len sin NUL");
    GT_Check(t, memcmp(v.textPool + v.text[0].off, "hola", 4) == 0 &&
                    v.textPool[v.text[0].off + 4] == 0,
             "cadena + NUL en el pool");
    GT_CheckEqU64(t, v.textPoolLen, 5, "pool = len+1");
    return 0;
}

static int fase_errores(GTTester* t) {
    GDDraw d;
    GT_CheckEqI64(t, GD_Init(&d), 0, "init");
    GT_CheckEqI64(t, GD_Init(NULL), -1, "init NULL");
    GT_CheckEqI64(t, GD_Begin(NULL), -1, "begin NULL");
    GT_CheckEqI64(t, GD_End(NULL), -1, "end NULL");
    GDView v;
    GD_View(NULL, &v);
    GT_CheckEqU64(t, v.nLines, 0, "view de NULL = vacío (no explota)");
    float a[3] = {0, 0, 0}, b[3] = {1, 1, 1};
    GT_CheckEqI64(t, GD_Line(&d, NULL, b, 1u), -1, "line con a NULL");
    GT_CheckEqI64(t, GD_Line(&d, a, NULL, 1u), -1, "line con b NULL");
    GT_CheckEqI64(t, GD_Line(NULL, a, b, 1u), -1, "line con d NULL");
    GT_CheckEqI64(t, GD_AABB(&d, NULL, b, 1u), -1, "aabb con min NULL");
    GT_CheckEqI64(t, GD_OBB(&d, a, b, NULL, 1u), -1, "obb con m NULL");
    GD_Begin(&d);
    GD_Line(&d, a, b, 1u);
    GD_End(&d);
    GD_View(&d, &v);
    uint64_t antes = digest_frame(&v);
    GD_Line(&d, NULL, NULL, 0u);       /* rechazo sin efecto parcial */
    GD_Text(&d, a, "", 0u);
    GD_End(&d);
    GD_View(&d, &v);
    GT_CheckEqU64(t, digest_frame(&v), antes,
                  "frame idéntico tras solo rechazos");
    /* idempotencia de End: sellar dos veces no cambia la vista */
    GD_End(&d);
    GD_View(&d, &v);
    GT_CheckEqU64(t, digest_frame(&v), antes, "End idempotente");
    /* techo de textos */
    GD_Begin(&d);
    int metidos = 0;
    char txt[8] = "t00000";
    for (int i = 0; i < GD_MAX_TEXT + 8; i++) {
        snprintf(txt, sizeof txt, "t%05d", i);
        if (GD_Text(&d, a, txt, 1u) == 0) metidos++;
    }
    GT_CheckEqI64(t, metidos, GD_MAX_TEXT, "techo MAX_TEXT exacto");
    GD_End(&d);
    /* presupuesto: 4096 prims exactas caben; la 4097ª no */
    GDDraw g;
    GD_Init(&g);
    int lines_ok = 0;
    for (int i = 0; i < GD_MAX_PRIMS + 4; i++)
        if (GD_Line(&g, a, b, 1u) == 0) lines_ok++;
    GT_CheckEqI64(t, lines_ok, GD_MAX_PRIMS, "cola llena en MAX_PRIMS");
    GD_End(&g);
    GD_View(&g, &v);
    GT_CheckEqU64(t, v.nLines, (uint64_t)GD_MAX_PRIMS * 2,
                  "streams sin overflow jamás");
    return 0;
}

/* gemelos: la MISMA secuencia en dos GDDraw = streams byte a byte */
typedef struct {
    uint32_t sem;
} Secuencia;

static void correr_secuencia(GDDraw* d, Secuencia s) {
    float a[3] = {0, 0, 0}, b[3] = {3, 1, -2};
    float mn[3] = {-1, -1, -1}, mx[3] = {2, 2, 2};
    float centro[3] = {1, 2, 3}, half[3] = {0.5f, 0.5f, 0.5f};
    float mY[16] = {0.8660254f, 0, -0.5f, 0, 0, 1, 0, 0, 0.5f, 0,
                    0.8660254f, 0, 0, 0, 0, 1};
    GD_Init(d);
    GD_Begin(d);
    uint32_t x = s.sem;
    for (int i = 0; i < 200; i++) {
        x = x * 1664525u + 1013904223u;
        switch (x % 5) {
        case 0:
            GD_Line(d, a, b, x | 1u);
            break;
        case 1:
            GD_AABB(d, mn, mx, x | 1u);
            break;
        case 2:
            GD_OBB(d, centro, half, mY, x | 1u);
            break;
        case 3:
            GD_Sphere(d, centro, 0.5f + (float)(x % 100) / 1000.f, x | 1u);
            break;
        default:
            GD_Text(d, a, "marca", x | 1u);
            break;
        }
    }
    GD_End(d);
}

static int fase_gemelos(GTTester* t) {
    GDDraw d1, d2;
    Secuencia s = {0xDEADBEEFu};
    correr_secuencia(&d1, s);
    correr_secuencia(&d2, s);
    GDView v1, v2;
    GD_View(&d1, &v1);
    GD_View(&d2, &v2);
    GT_CheckEqU64(t, v1.nLines, v2.nLines, "gemelos: mismas líneas");
    GT_CheckEqU64(t, v1.nAabb, v2.nAabb, "gemelos: mismos AABBs");
    GT_CheckEqU64(t, v1.nObb, v2.nObb, "gemelos: mismos OBBs");
    GT_CheckEqU64(t, v1.nSphere, v2.nSphere, "gemelos: mismas esferas");
    GT_CheckEqU64(t, v1.nText, v2.nText, "gemelos: mismos textos");
    GT_Check(t, v1.nLines == 0 ||
                    memcmp(v1.lines, v2.lines,
                           v1.nLines * sizeof(GDVert)) == 0,
             "gemelos: líneas byte a byte");
    GT_Check(t, v1.nAabb == 0 ||
                    memcmp(v1.aabb, v2.aabb, v1.nAabb * sizeof(GDVert)) == 0,
             "gemelos: aabb byte a byte");
    GT_Check(t, v1.nObb == 0 ||
                    memcmp(v1.obb, v2.obb, v1.nObb * sizeof(GDVert)) == 0,
             "gemelos: obb byte a byte");
    GT_Check(t, v1.nSphere == 0 ||
                    memcmp(v1.sphere, v2.sphere,
                           v1.nSphere * sizeof(GDVert)) == 0,
             "gemelos: esferas byte a byte");
    GT_Check(t, memcmp(v1.textPool, v2.textPool, v1.textPoolLen) == 0,
             "gemelos: pool de texto byte a byte");

    /* Begin descarga el frame: dibujar de nuevo da OTRO frame igual al
     * primero si la secuencia se repite (frame memory T7) */
    uint64_t d1_frame1 = digest_frame(&v1);
    GD_Begin(&d1);
    GD_Line(&d1, (float[3]){0, 0, 0}, (float[3]){1, 0, 0}, 7u);
    GD_End(&d1);
    GD_View(&d1, &v1);
    GT_Check(t, digest_frame(&v1) != d1_frame1, "Begin descarga el frame");

    /* golden del digest de una secuencia fija */
    GT_Check(t, d1_frame1 != 0, "digest no trivial");
    char golden[64];
    snprintf(golden, sizeof golden, "%016llx",
             (unsigned long long)d1_frame1);
    GT_Golden(t, "../../test/gdraw/golden/gd_digest_v1.txt", golden, strlen(golden));
    return 0;
}

/* ---- fuzz 20k: modelo espejo de presupuesto + capacidad ------------------ */

typedef struct {
    GDDraw d;
    uint32_t nPrims;      /* espejo del presupuesto cobrado */
    uint32_t nLines, nAabb, nObb, nSphere, nText, pool;
} FzCtx;

static const uint8_t FZ_ESP[12][2] = {{0,1},{1,3},{3,2},{2,0},{4,5},{5,7},
                                      {7,6},{6,4},{0,4},{1,5},{2,6},{3,7}};

static int fz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud) {
    FzCtx* c = (FzCtx*)ud;
    float a3[3] = {(float)(a % 7) - 3.f, (float)(b % 5) - 2.f,
                   (float)(a % 3)};
    float b3[3] = {(float)(b % 9), (float)(a % 11), (float)(b % 4)};
    float half[3] = {0.25f, 0.5f, 0.75f};
    float mI[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    char txt[16];
    snprintf(txt, sizeof txt, "f%u", a % 1000);
    int rc = -2;
    switch (caso % 6) {
    case 0: rc = GD_Line(&c->d, a3, b3, a | 1u);
        if (rc == 0) { c->nPrims += 1; c->nLines += 2; }
        break;
    case 1: rc = GD_AABB(&c->d, a3, b3, a | 1u);
        if (rc == 0) {
            c->nPrims += 12; c->nAabb += 24;
            GDView vNow;
            GD_End(&c->d); GD_View(&c->d, &vNow);
            const GDVert* cubo = vNow.aabb + vNow.nAabb - 24;
            for (int k = 0; k < 12; k++) {
                int i0 = FZ_ESP[k][0], i1 = FZ_ESP[k][1];
                const GDVert* p = cubo + k * 2;
                float esp0[3], esp1[3];
                esp0[0] = (i0 & 1) ? b3[0] : a3[0];
                esp0[1] = (i0 & 2) ? b3[1] : a3[1];
                esp0[2] = (i0 & 4) ? b3[2] : a3[2];
                esp1[0] = (i1 & 1) ? b3[0] : a3[0];
                esp1[1] = (i1 & 2) ? b3[1] : a3[1];
                esp1[2] = (i1 & 4) ? b3[2] : a3[2];
                if (memcmp(&p[0].x, esp0, 12) != 0 ||
                    memcmp(&p[1].x, esp1, 12) != 0)
                    return 8;
            }
        }
        break;
    case 2: rc = GD_OBB(&c->d, a3, half, mI, a | 1u);
        if (rc == 0) { c->nPrims += 12; c->nObb += 24; }
        break;
    case 3: rc = GD_Sphere(&c->d, a3, 0.1f + (float)(b % 100) / 10.f, a | 1u);
        if (rc == 0) { c->nPrims += 3 * GD_SPHERE_SEG;
                       c->nSphere += 3 * GD_SPHERE_SEG * 2; }
        break;
    case 4: rc = GD_Text(&c->d, a3, txt, a | 1u);
        if (rc == 0) { c->nPrims += 1; c->nText += 1;
                       c->pool += (uint32_t)strlen(txt) + 1; }
        break;
    default: /* rechazos sin efecto parcial */
        rc = GD_Line(&c->d, NULL, NULL, 0u);
        if (rc != -1) return 9;
        rc = GD_Sphere(&c->d, a3, 0.f, 0u);
        if (rc != -1) return 9;
        rc = 0;
        break;
    }
    /* invariante 1: rechazo y estado del espejo de acuerdo */
    if (rc != 0 && rc != -1) return 1;
    GDView v;
    GD_End(&c->d);
    GD_View(&c->d, &v);
    if (v.nPrims != c->nPrims) return 2;
    if (v.nLines != c->nLines || v.nAabb != c->nAabb || v.nObb != c->nObb)
        return 3;
    if (v.nSphere != c->nSphere || v.nText != c->nText) return 4;
    if (v.textPoolLen != c->pool) return 5;
    /* invariante 2: techo del presupuesto respetado SIEMPRE */
    if (c->nPrims > GD_MAX_PRIMS) return 6;
    /* invariante 3: streams dentro de capacidad (sin overflow jamás) */
    if (v.nLines > GD_MAX_PRIMS * 2) return 7;
    if (v.nSphere > (GD_MAX_PRIMS / (3 * GD_SPHERE_SEG)) *
                        GD_SPHERE_VERTS)
        return 7;
    return 0;
}

static int fase_fuzz(GTTester* t) {
    FzCtx* c = calloc(1, sizeof(FzCtx));
    GD_Init(&c->d);
    GD_Begin(&c->d);
    GT_Fuzz(t, "gdraw-f0-fuzz", 0x47445241u, 20000u, fz_op, c);
    GDView v;
    GD_View(&c->d, &v);
    char resumen[64];
    snprintf(resumen, sizeof resumen, "%u/%u/%u", v.nLines, v.nAabb, v.nPrims);
    GT_Check(t, strlen(resumen) > 0, "frame del fuzz consultable");
    free(c);
    return 0;
}

/* ---- presupuesto (roadmap §6.10 F1: cola ≤ 0.3 ms) ---------------------- */

static int fase_presupuesto(GTTester* t) {
    GDDraw d;
    GD_Init(&d);
    float a[3] = {0, 0, 0}, b[3] = {1, 1, 1};
    float mn[3] = {-1, -1, -1}, mx[3] = {1, 1, 1};
    float mI[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
#ifdef __SANITIZE_ADDRESS__
    const double factor = 4.0; /* ASan+UBSan -O1: el muro es la
                                  instrumentación, no el núcleo */
#else
    const double factor = 1.0;
#endif
    const int N = 2000;
    double t0 = GT_NowMs();
    for (int i = 0; i < N; i++) {
        GD_Begin(&d);
        for (int k = 0; k < 500; k++) GD_Line(&d, a, b, 1u);
        for (int k = 0; k < 100; k++) GD_AABB(&d, mn, mx, 2u);
        for (int k = 0; k < 50; k++) GD_OBB(&d, a, b, mI, 3u);
        for (int k = 0; k < 10; k++) GD_Sphere(&d, a, 1.f, 4u);
        for (int k = 0; k < 20; k++) GD_Text(&d, a, "coste", 5u);
        GD_End(&d);
    }
    double frameMs = (GT_NowMs() - t0) / N;
    printf("presupuesto: frame completo (680 prims: 500 líneas + 100 aabb "
           "+ 50 obb + 10 esferas + 20 textos) = %.5f ms (<= %.2f)\n",
           frameMs, 0.30 * factor);
    GT_Budget(t, "frame gdraw 680 prims", frameMs, 0.30 * factor);
    return 0;
}

int main(void) {
    GTTester* t = GT_New("gdraw-f0");
    fase_primitivas(t);
    fase_errores(t);
    fase_gemelos(t);
    fase_fuzz(t);
    fase_presupuesto(t);
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
