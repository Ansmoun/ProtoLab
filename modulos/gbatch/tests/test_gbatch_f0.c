/* test_gbatch_f0.c — oráculo F1 #5 de gbatch: culling por frustum (I1),
 * lotes por material (I2), orden estable (I3), determinismo (I4),
 * techos (I5), ciclo Begin/End (I6). Golden de traza SIN timings + FNV;
 * presupuestos GT_Budget; fuzz 20k con modelo counting-sort estable
 * (precedente gsprite). Determinista, headless, sin raylib.
 */
#include "../src/gbatch.h"
#include "../../gtest/src/gtest.h"

#include <stdio.h>
#include <string.h>

#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
#define ASAN_X 10
#else
#define ASAN_X 1
#endif

/* frustum canónico: cubo [-10,10]^3 visto desde dentro */
static GBA_Plano g_frustum[6];

static void frustum_cubo(void)
{
    const float n[6][3] = {
        { 1, 0, 0}, {-1, 0, 0},
        { 0, 1, 0}, { 0,-1, 0},
        { 0, 0, 1}, { 0, 0,-1}};
    for (int i = 0; i < 6; ++i) {
        for (int c = 0; c < 3; ++c) g_frustum[i].n[c] = -n[i][c]; /* normales hacia dentro */
        g_frustum[i].d = 9.0f;   /* dentro: |x|<=9 (dot(n,p)+d >= 0) */
    }
}

/* espejo del culling (I1) */
static int espejo_dentro(const GBA_Plano fr[6], const GBA_Item* it)
{
    if (it->r < 0.0f) return 1;
    for (int i = 0; i < 6; ++i) {
        float d = fr[i].n[0]*it->x + fr[i].n[1]*it->y + fr[i].n[2]*it->z + fr[i].d;
        if (d < -it->r) return 0;
    }
    return 1;
}

/* ---------------- 1. culling (I1) ------------------------------------ */

static void sección_culling(GTTester* t)
{
    frustum_cubo();
    GBA_Begin();
    GBA_Item a = { 0, 0, 0, 0, 5, 0, 7 };       /* centro, r=5: pasa */
    GBA_Item b = { 50, 0, 0, 1, 5, 0, 7 };      /* fuera en +x */
    GBA_Item c = { 50, 0, 0, -1, 5, 0, 7 };     /* r<0: omnipresente */
    GBA_Item borde = { 14.0f, 0, 0, 5.0f, 5, 0, 7 }; /* dist -x = -5 == -r: PASA */
    GT_CheckEqI64(t, GBA_Push(&a), GBA_OK, "push centro");
    GT_CheckEqI64(t, GBA_Push(&b), GBA_OK, "push fuera");
    GT_CheckEqI64(t, GBA_Push(&c), GBA_OK, "push omnipresente");
    GT_CheckEqI64(t, GBA_Push(&borde), GBA_OK, "push tangente");
    GT_CheckEqI64(t, GBA_End(g_frustum), GBA_OK, "end");
    GT_CheckEqU64(t, GBA_VisibleCount(), 3, "visibles = 3");
    GT_CheckEqU64(t, GBA_Descartados(), 1, "descartados = 1");
    GBA_Item v;
    GT_CheckEqI64(t, GBA_VisibleAt(0, &v), GBA_OK, "visible 0");
    GT_CheckEqU64(t, v.usuario, 7, "el tangente entra (borde inclusivo)");
    /* NULos */
    GT_CheckEqI64(t, GBA_Push(0), GBA_ERR_ARGS, "push NULL = ARGS");
    GT_CheckEqI64(t, GBA_End(0), GBA_ERR_ARGS, "end NULL = ARGS");
    GT_CheckEqI64(t, GBA_VisibleAt(99, &v), GBA_ERR_ARGS, "visible fuera = ARGS");
}

/* ---------------- 2. lotes y estabilidad (I2/I3) --------------------- */

static void sección_lotes(GTTester* t)
{
    frustum_cubo();
    GBA_Begin();
    /* materiales intercalados; el orden de envío debe conservarse dentro */
    const uint32_t mats[8] = { 30, 10, 30, 20, 10, 30, 20, 10 };
    for (int i = 0; i < 8; ++i) {
        GBA_Item it = { 0, 0, 0, -1.0f, mats[i], 0, (uint32_t)(100 + i) };
        GT_CheckEqI64(t, GBA_Push(&it), GBA_OK, "push intercalado");
    }
    GT_CheckEqI64(t, GBA_End(g_frustum), GBA_OK, "end sin cull");
    GT_CheckEqU64(t, GBA_VisibleCount(), 8, "todos visibles (r<0)");
    GT_CheckEqU64(t, GBA_LoteCount(), 3, "3 lotes (10/20/30)");

    GBA_Lote l;
    GT_CheckEqI64(t, GBA_LoteAt(0, &l), GBA_OK, "lote 0");
    GT_CheckEqU64(t, l.material, 10, "lote 0 = material 10");
    GT_CheckEqU64(t, l.primero, 0, "lote 10 empieza en 0");
    GT_CheckEqU64(t, l.cuenta, 3, "lote 10 = 3");
    GT_CheckEqI64(t, GBA_LoteAt(1, &l), GBA_OK, "lote 1");
    GT_CheckEqU64(t, l.material, 20, "lote 1 = material 20");
    GT_CheckEqU64(t, l.cuenta, 2, "lote 20 = 2");
    GT_CheckEqI64(t, GBA_LoteAt(2, &l), GBA_OK, "lote 2");
    GT_CheckEqU64(t, l.material, 30, "lote 2 = material 30");
    GT_CheckEqU64(t, l.cuenta, 3, "lote 30 = 3");

    /* I3: dentro del material 10, el orden de envío (100+1,100+4,100+7) */
    GBA_Item v;
    uint32_t esperado[3] = { 101, 104, 107 };
    int ok = 1;
    for (uint32_t i = 0; i < 3; ++i) {
        GBA_VisibleAt(i, &v);
        if (v.usuario != esperado[i]) ok = 0;
    }
    GT_Check(t, ok, "estabilidad dentro del lote 10");

    /* suma de cuentas = visibles; monotonia de materiales */
    uint32_t suma = 0, previo = 0, mono = 1;
    for (uint32_t i = 0; i < GBA_LoteCount(); ++i) {
        GBA_LoteAt(i, &l);
        suma += l.cuenta;
        if (i > 0 && l.material <= previo) mono = 0;
        previo = l.material;
    }
    GT_CheckEqU64(t, suma, GBA_VisibleCount(), "suma de cuentas = visibles");
    GT_Check(t, mono, "materiales de lotes monótonos crecientes");

    /* secuencia del host como desempate DENTRO del material */
    GBA_Begin();
    GBA_Item s1 = { 0, 0, 0, -1, 5, 30, 1 };
    GBA_Item s2 = { 0, 0, 0, -1, 5, 10, 2 };
    GBA_Item s3 = { 0, 0, 0, -1, 5, 20, 3 };
    GBA_Push(&s1); GBA_Push(&s2); GBA_Push(&s3);
    GBA_End(g_frustum);
    GT_CheckEqU64(t, GBA_VisibleAt(0, &v) == GBA_OK ? v.usuario : 0, 2,
                  "secuencia 10 primero");
    GT_CheckEqU64(t, GBA_VisibleAt(1, &v) == GBA_OK ? v.usuario : 0, 3,
                  "secuencia 20 segundo");
    GT_CheckEqU64(t, GBA_VisibleAt(2, &v) == GBA_OK ? v.usuario : 0, 1,
                  "secuencia 30 tercero");
}

/* ---------------- 3. ciclo Begin/End (I6) ---------------------------- */

static void sección_ciclo(GTTester* t)
{
    frustum_cubo();
    GBA_Begin();
    GBA_Item a = { 0, 0, 0, -1, 1, 0, 1 };
    GBA_Push(&a);
    GT_CheckEqI64(t, GBA_End(g_frustum), GBA_OK, "end frame 1");
    GT_CheckEqU64(t, GBA_VisibleCount(), 1, "frame 1: 1 visible");
    /* End doble = ESTADO */
    GT_CheckEqI64(t, GBA_End(g_frustum), GBA_ERR_ESTADO, "end doble = ESTADO");
    /* Begin limpia; consultas devuelven frame vacío nuevo */
    GBA_Begin();
    GT_CheckEqU64(t, GBA_VisibleCount(), 0, "tras Begin: frame nuevo vacío");
    GT_CheckEqI64(t, GBA_VisibleAt(0, &a), GBA_ERR_ARGS, "visible 0 no existe");
    GBA_Item b = { 0, 0, 0, -1, 2, 0, 2 };
    GBA_Push(&b);
    GBA_End(g_frustum);
    GT_CheckEqU64(t, GBA_VisibleCount(), 1, "frame 2: 1 visible");
    /* Push tras End = ESTADO */
    GT_CheckEqI64(t, GBA_Push(&b), GBA_ERR_ESTADO, "push tras end = ESTADO");
}

/* ---------------- 4. techos (I5) ------------------------------------- */

static void sección_techos(GTTester* t)
{
    frustum_cubo();
    GBA_Begin();
    GBA_Item it = { 0, 0, 0, -1, 1, 0, 0 };
    uint32_t hechos = 0;
    for (uint32_t i = 0; i < GBA_MAX_ITEMS; ++i) {
        it.usuario = i;
        if (GBA_Push(&it) == GBA_OK) ++hechos;
    }
    GT_CheckEqU64(t, hechos, GBA_MAX_ITEMS, "MAX_ITEMS caben");
    GT_CheckEqI64(t, GBA_Push(&it), GBA_ERR_LLENO, "push 8193 = LLENO");
    /* el frame sigue válido tras el rebote */
    GT_CheckEqI64(t, GBA_End(g_frustum), GBA_OK, "end tras rebote");
    GT_CheckEqU64(t, GBA_VisibleCount(), GBA_MAX_ITEMS, "8192 visibles");
    /* techo de lotes: 1025 materiales distintos */
    GBA_Begin();
    for (uint32_t i = 0; i < 1025; ++i) {
        it.material = i + 1;
        it.usuario = i;
        GBA_Push(&it);
    }
    GT_CheckEqI64(t, GBA_End(g_frustum), GBA_ERR_LLENO, "1025 lotes = LLENO");
    GT_CheckEqU64(t, GBA_LoteCount(), 0, "frame vacío tras LLENO de lotes");
}

/* ---------------- 5. determinismo + golden --------------------------- */

static void traza(char* buf, size_t cap)
{
    size_t n = 0;
    frustum_cubo();
    GBA_Begin();
    const uint32_t mats[12] = { 7, 3, 7, 1, 3, 7, 1, 3, 1, 7, 3, 1 };
    for (int i = 0; i < 12; ++i) {
        GBA_Item it = { (float)(i * 3 - 15), 0.0f, 0.0f,
                        (i % 4 == 3) ? -1.0f : 2.0f,
                        mats[i], 0, (uint32_t)(i + 1) };
        GBA_Push(&it);
    }
    GBA_End(g_frustum);
    n += (size_t)snprintf(buf + n, cap - n,
                          "vis=%u desc=%u lotes=%u\n",
                          GBA_VisibleCount(), GBA_Descartados(),
                          GBA_LoteCount());
    GBA_Lote l;
    for (uint32_t i = 0; i < GBA_LoteCount(); ++i) {
        GBA_LoteAt(i, &l);
        n += (size_t)snprintf(buf + n, cap - n,
                              "lote %u: mat=%u primero=%u cuenta=%u usuarios=",
                              i, l.material, l.primero, l.cuenta);
        for (uint32_t j = 0; j < l.cuenta; ++j) {
            GBA_Item v;
            GBA_VisibleAt(l.primero + j, &v);
            n += (size_t)snprintf(buf + n, cap - n, "%u,", v.usuario);
        }
        n += (size_t)snprintf(buf + n, cap - n, "\n");
    }
}

static void sección_golden(GTTester* t)
{
    static char a[2048], b[2048];
    traza(a, sizeof a);
    traza(b, sizeof b);
    GT_CheckEqHash(t, GT_Hash(a, strlen(a)), GT_Hash(b, strlen(b)),
                   "I4: traza reproducible (FNV igual)");
    GT_Golden(t, "tests/golden/gbatch_f0_trace.golden", a, strlen(a));
}

/* ---------------- 6. presupuestos ------------------------------------ */

static GBA_Item g_bitem[4096];

static void b_push(void)
{
    for (uint32_t i = 0; i < 4096; ++i) {
        g_bitem[i].x = (float)(i % 64) * 0.3f - 9.6f;
        g_bitem[i].y = 0;
        g_bitem[i].z = 0;
        g_bitem[i].r = 1.0f;
        g_bitem[i].material = i % 16;
        g_bitem[i].secuencia = 0;
        g_bitem[i].usuario = i;
        GBA_Push(&g_bitem[i]);
    }
}

static void b_end(void)
{
    GBA_End(g_frustum);
    GBA_Begin();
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
    frustum_cubo();
    GBA_Begin();
    GT_Budget(t, "Push 4096 items", min_ms(100, b_push) * ASAN_X, 0.05 * ASAN_X);
    GT_Budget(t, "End 4096 (cull+radix+lotes)",
              min_ms(100, b_end) * ASAN_X, 0.30 * ASAN_X);
}

/* ---------------- 7. fuzz (modelo espejo) ---------------------------- */

typedef struct {
    GBA_Item  push[GBA_MAX_ITEMS];
    uint32_t  npush;
    uint32_t  seq;
} Fz;

static Fz g_fz;

static int cmp_item(const void* A, const void* B)
{
    /* el espejo NO usa qsort: orden por inserción estable fuera */
    (void)A; (void)B;
    return 0;
}

static int fz_fn(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)ud; (void)cmp_item;
    uint32_t op = a % 4u;
    if (op == 0) {
        GBA_Begin();
        g_fz.npush = 0;
        g_fz.seq = 0;
        /* push de un frame pequeño determinista */
        uint32_t n = 2 + (b % 30u);
        for (uint32_t i = 0; i < n; ++i) {
            uint32_t r = (caso * 2654435761u + i * 97u);
            GBA_Item it;
            it.x = (float)((r >> 3) % 41u) - 20.0f;
            it.y = (float)((r >> 9) % 41u) - 20.0f;
            it.z = (float)((r >> 15) % 41u) - 20.0f;
            it.r = (r & 8u) ? -1.0f : (float)(1u + ((r >> 21) % 5u));
            it.material = (r >> 5) % 7u;
            it.secuencia = (r & 16u) ? ((r >> 7) % 1000u + 1u) : 0;
            it.usuario = i;
            GBA_Result pr = GBA_Push(&it);
            if (pr != GBA_OK) return 1;
            g_fz.push[g_fz.npush++] = it;
            if (it.secuencia == 0) {
                /* espejo del autoincremento */
                g_fz.push[g_fz.npush - 1].secuencia = ++g_fz.seq;
            }
        }
        /* frustum espejo del cubo */
        GBA_Plano fr[6];
        const float nn[6][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
        for (int i = 0; i < 6; ++i) {
            for (int c = 0; c < 3; ++c) fr[i].n[c] = -nn[i][c];
            fr[i].d = 9.0f;
        }
        GBA_Result er = GBA_End(fr);
        if (er != GBA_OK) return 2;
        /* espejo: culling + inserción estable por (material, secuencia) */
        GBA_Item esp[GBA_MAX_ITEMS];
        uint32_t ne = 0;
        for (uint32_t i = 0; i < g_fz.npush; ++i)
            if (espejo_dentro(fr, &g_fz.push[i])) esp[ne++] = g_fz.push[i];
        for (uint32_t i = 1; i < ne; ++i) {           /* inserción estable */
            GBA_Item x = esp[i];
            uint64_t kx = ((uint64_t)x.material << 32) | x.secuencia;
            uint32_t j = i;
            while (j > 0) {
                uint64_t kj = ((uint64_t)esp[j-1].material << 32) |
                              esp[j-1].secuencia;
                if (kj > kx) { esp[j] = esp[j-1]; --j; } else break;
            }
            esp[j] = x;
        }
        if (ne != GBA_VisibleCount()) return 3;
        for (uint32_t i = 0; i < ne; ++i) {
            GBA_Item v;
            if (GBA_VisibleAt(i, &v) != GBA_OK) return 4;
            if (v.material != esp[i].material || v.usuario != esp[i].usuario)
                return 5;
        }
        /* lotes espejo */
        uint32_t le = 0;
        for (uint32_t i = 0; i < ne; ++i)
            if (i == 0 || esp[i].material != esp[i-1].material) ++le;
        if (le != GBA_LoteCount()) return 6;
        return 0;
    }
    if (op == 1) {
        /* Push tras End = ESTADO (frame anterior congelado) */
        GBA_Item it = { 0, 0, 0, -1, 1, 0, 0 };
        if (GBA_Push(&it) != GBA_ERR_ESTADO) return 7;
        return 0;
    }
    if (op == 2) {
        /* End doble = ESTADO */
        if (GBA_End(0) != GBA_ERR_ARGS) return 8;
        return 0;
    }
    /* op 3: consulta fuera de rango */
    GBA_Item v;
    if (GBA_VisibleAt(GBA_VisibleCount(), &v) != GBA_ERR_ARGS) return 9;
    return 0;
}

static void sección_fuzz(GTTester* t)
{
    memset(&g_fz, 0, sizeof g_fz);
    GBA_Begin();
    GBA_End(g_frustum); /* frame congelado para los ops 1-3 */
    GT_Fuzz(t, "fuzz 20k modelo espejo", 0x67424154u, 20000, fz_fn, 0);
}

/* ---------------- main ------------------------------------------------ */

int main(void)
{
    GTTester* t = GT_New("gbatch F1#5");

    sección_culling(t);
    sección_lotes(t);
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
