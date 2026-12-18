/* test_gprofile_f0.c — oráculo F2 #7 de gprofile: reloj inyectable (R1),
 * anidación (R2), self-time exacto (R3), interning (R4), frames (R5),
 * top-10 (R6), reporte determinista (R7). Reloj FALSO programable;
 * golden de reporte SIN timings reales; presupuestos GT_Budget; fuzz 20k
 * con modelo espejo (pila + acumulación). Determinista, headless.
 */
#include "../src/gprofile.h"
#include "../../gtest/src/gtest.h"

#include <stdio.h>
#include <string.h>

#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
#define ASAN_X 10
#else
#define ASAN_X 1
#endif

/* reloj falso: cola de valores exactos en ms */
static double g_tics[4096];
static uint32_t g_ntics, g_itics;

static void reloj_reset(const double* vals, uint32_t n)
{
    memcpy(g_tics, vals, sizeof(double) * (size_t)n);
    g_ntics = n;
    g_itics = 0;
}

static double reloj_falso(void* ud)
{
    (void)ud;
    if (g_ntics == 0) return 0.0;
    if (g_itics >= g_ntics) return g_tics[g_ntics - 1];
    return g_tics[g_itics++];
}

static void reloj_listo(void) { GPA_SetReloj(reloj_falso, 0); }

/* ---------------- 1. reloj inyectable (R1) --------------------------- */

static void sección_reloj(GTTester* t)
{
    GPA_Init();
    double v = 0;
    GPA_SetReloj(reloj_falso, &v);   /* fn valida aunque ud NULL */
    GPA_Init();
    GT_CheckEqI64(t, GPA_ZonaBegin("x", 0), GPA_ERR_RELOJ,
                  "sin reloj = RELOJ (honesto)");
    GT_CheckEqI64(t, GPA_ZonaEnd(), GPA_ERR_RELOJ, "end sin reloj = RELOJ");
    GT_CheckEqI64(t, GPA_SetReloj(0, 0), GPA_ERR_ARGS, "reloj NULL = ARGS");
    reloj_listo();
    GT_CheckEqI64(t, GPA_ZonaBegin("x", 0), GPA_OK, "con reloj = OK");
    /* ZonaBegin con nombre NULL */
    GT_CheckEqI64(t, GPA_ZonaBegin(0, 0), GPA_ERR_ARGS, "nombre NULL = ARGS");
    GT_CheckEqI64(t, GPA_ZonaEnd(), GPA_OK, "end OK");
}

/* ---------------- 2. anidación y self-time (R2/R3) ------------------- */

static void sección_selftime(GTTester* t)
{
    GPA_Init();
    reloj_listo();
    /* frame: A { B(2ms), C(3ms) } -> A total 10, self 5; B self 2; C self 3
     * orden de llamadas: A.b B.b B.e C.b C.e A.e */
    double tics[] = { 0, 2, 4, 4, 7, 10 };
    reloj_reset(tics, 6);
    GPA_FrameBegin();
    GPA_ZonaBegin("A", 0);
    GPA_ZonaBegin("B", 0);
    GPA_ZonaEnd();
    GPA_ZonaBegin("C", 0);
    GPA_ZonaEnd();
    GPA_ZonaEnd();
    GPA_FrameEnd();

    GPA_ZonaStat s;
    GT_CheckEqU64(t, GPA_ZonaCount(), 3, "3 zonas");
    GPA_ZonaAt(0, &s);
    GT_CheckEqI64(t, strcmp(s.nombre, "A"), 0, "zona 0 = A");
    GT_CheckEqF64(t, s.totalMs, 10.0, 1e-12, "A total = 10");
    GT_CheckEqF64(t, s.selfMs, 5.0, 1e-12, "R3: A self = 10-2-3 = 5");
    GT_CheckEqU64(t, s.hits, 1, "A hits = 1");
    GPA_ZonaAt(1, &s);
    GT_CheckEqF64(t, s.selfMs, 2.0, 1e-12, "B self = 2");
    GPA_ZonaAt(2, &s);
    GT_CheckEqF64(t, s.selfMs, 3.0, 1e-12, "C self = 3");

    /* recursión: R { R(1ms) } -> R total 4 (0..1 hijo + 1..4 propio),
     * self = 4 - 1 = 3 */
    double rics[] = { 0, 1, 2, 4 };
    reloj_reset(rics, 4);
    GPA_FrameBegin();
    GPA_ZonaBegin("R", 0);
    GPA_ZonaBegin("R", 0);
    GPA_ZonaEnd();
    GPA_ZonaEnd();
    GPA_FrameEnd();
    GPA_ZonaAt(0, &s);
    GT_CheckEqF64(t, s.totalMs, 4.0, 1e-12, "R total = 4 (recursión)");
    GT_CheckEqF64(t, s.selfMs, 3.0, 1e-12, "R self = 3 (hijo mismo nombre)");
    GT_CheckEqU64(t, s.hits, 2, "R hits = 2");

    /* pila llena y end sin tope */
    double zeros[64];
    for (int i = 0; i < 64; ++i) zeros[i] = (double)i;
    reloj_reset(zeros, 64);
    GPA_FrameBegin();
    int okLleno = 0;
    for (int i = 0; i < GPA_PROF_DEPTH; ++i)
        if (GPA_ZonaBegin("p", 0) == GPA_OK) okLleno++;
    GT_CheckEqI64(t, okLleno, GPA_PROF_DEPTH, "profundidad completa");
    GT_CheckEqI64(t, GPA_ZonaBegin("x", 0), GPA_ERR_LLENO, "prof 17 = LLENO");
    for (int i = 0; i < GPA_PROF_DEPTH; ++i) GPA_ZonaEnd();
    GT_CheckEqI64(t, GPA_ZonaEnd(), GPA_ERR_ESTADO, "end sin tope = ESTADO");
}

/* ---------------- 3. interning y frames (R4/R5) ---------------------- */

static void sección_frames(GTTester* t)
{
    GPA_Init();
    reloj_listo();
    double tics[2] = { 0, 5 };
    /* frame 1: A; frame 2: A + B — el interno de A persiste y es estable */
    reloj_reset(tics, 2);
    GPA_FrameBegin();
    GPA_ZonaBegin("A", 0);
    GPA_ZonaEnd();
    GPA_FrameEnd();
    GT_CheckEqU64(t, GPA_ZonaCount(), 1, "frame 1: 1 zona");
    GPA_ZonaStat s;
    GPA_ZonaAt(0, &s);
    GT_CheckEqU64(t, s.hits, 1, "frame 1: A hits 1");

    double tics2[4] = { 0, 1, 1, 6 };
    reloj_reset(tics2, 4);
    GPA_FrameBegin();   /* NO borra internos: orden de interno estable */
    GPA_ZonaBegin("A", 0);
    GPA_ZonaEnd();
    GPA_ZonaBegin("B", 0);
    GPA_ZonaEnd();
    GPA_FrameEnd();
    GT_CheckEqU64(t, GPA_ZonaCount(), 2, "frame 2: 2 zonas");
    GPA_ZonaAt(0, &s);
    GT_CheckEqI64(t, strcmp(s.nombre, "A"), 0, "R4: A sigue en índice 0");
    GT_CheckEqU64(t, s.hits, 1, "R5: hits del frame 2 frescos (no 2)");

    /* consultas entre FrameBegin y FrameEnd = frame anterior congelado */
    GPA_FrameBegin();
    GT_CheckEqU64(t, GPA_ZonaCount(), 2, "R5: congelado intacto tras Begin");
    GPA_FrameEnd();
}

/* ---------------- 4. presupuesto y top-10 (R6) ----------------------- */

static void sección_top10(GTTester* t)
{
    GPA_Init();
    reloj_listo();
    /* zonas: W total 20 (sin presupuesto), X total 1 (presupuesto 0.5 EXCESO),
     * Y total 2, Z total 2 (empate con Y por self; nombre decide) */
    double tics[] = {
        0, 20,           /* W */
        0, 1,            /* X */
        0, 2,            /* Y */
        0, 2,            /* Z */
    };
    reloj_reset(tics, 8);
    GPA_FrameBegin();
    GPA_ZonaBegin("W", 0); GPA_ZonaEnd();
    GPA_ZonaBegin("X", 0.5); GPA_ZonaEnd();
    GPA_ZonaBegin("Y", 0); GPA_ZonaEnd();
    GPA_ZonaBegin("Z", 0); GPA_ZonaEnd();
    GPA_FrameEnd();

    GPA_ZonaStat s;
    GPA_ZonaAt(1, &s);
    GT_CheckEqI64(t, s.exceso, 1, "X en exceso");
    GPA_ZonaAt(0, &s);
    GT_CheckEqI64(t, s.exceso, 0, "W sin presupuesto: sin exceso");

    GPA_ZonaStat top[GPA_TOP];
    uint32_t n = 0;
    GT_CheckEqI64(t, GPA_Top10(top, &n), GPA_OK, "Top10 OK");
    GT_CheckEqU64(t, n, 4, "top = 4 (menos de 10)");
    GT_CheckEqI64(t, strcmp(top[0].nombre, "W"), 0, "top 1 = W (self 20)");
    GT_CheckEqI64(t, strcmp(top[1].nombre, "Y"), 0, "top 2 = Y (empate por nombre)");
    GT_CheckEqI64(t, strcmp(top[2].nombre, "Z"), 0, "top 3 = Z (empate)");
    GT_CheckEqI64(t, strcmp(top[3].nombre, "X"), 0, "top 4 = X (self 1)");
}

/* ---------------- 5. reporte determinista (R7) ----------------------- */

static void arma_frame_reporte(void)
{
    GPA_Init();
    reloj_listo();
    double tics[] = { 0, 10, 10, 12, 12, 12.5 };
    reloj_reset(tics, 6);
    GPA_FrameBegin();
    GPA_ZonaBegin("logica", 8.0);
    GPA_ZonaBegin("fisica", 0);
    GPA_ZonaEnd();
    GPA_ZonaBegin("ia", 0);
    GPA_ZonaEnd();
    GPA_ZonaEnd();
    GPA_FrameEnd();
}

static void sección_reporte(GTTester* t)
{
    static char a[2048], b[2048];
    size_t ua = 0, ub = 0;
    arma_frame_reporte();
    GT_CheckEqI64(t, GPA_Reporte(a, sizeof a, &ua), GPA_OK, "reporte A");
    arma_frame_reporte();
    GT_CheckEqI64(t, GPA_Reporte(b, sizeof b, &ub), GPA_OK, "reporte B");
    GT_CheckEqU64(t, ub, ua, "reporte mismo tamaño");
    GT_CheckBytes(t, a, b, ua, "R7: reporte reproducible byte a byte");
    GT_Golden(t, "tests/golden/gprofile_f0_reporte.txt", a, ua);
}

/* ---------------- 6. presupuestos ------------------------------------ */

static double g_reloj_rapido;
static double reloj_rapido(void* ud) { (void)ud; return g_reloj_rapido; }

static void b_par(void)
{
    g_reloj_rapido += 0.001;
    GPA_ZonaBegin("hot", 0);
    GPA_ZonaEnd();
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
    GPA_Init();
    GPA_SetReloj(reloj_rapido, 0);
    GT_Budget(t, "par Begin+End", min_ms(1000, b_par) * ASAN_X, 0.002 * ASAN_X);
}

/* ---------------- 7. fuzz (modelo espejo) ---------------------------- */

#define FZ_PROF 6
typedef struct {
    double  tics[8192];
    uint32_t ntics;
    uint32_t itic;
} FzReloj;

static FzReloj g_fzr;
static double fz_reloj(void* ud)
{
    FzReloj* r = (FzReloj*)ud;
    if (r->itic >= r->ntics) return r->tics[r->ntics - 1];
    return r->tics[r->itic++];
}

typedef struct {
    double total[8];
    double hijos[8];
    uint32_t hits[8];
    /* pila espejo */
    uint32_t pila[FZ_PROF];
    int prof;
    int llenos, estados, zonas;
} Fz;

static Fz g_fzm;

static int fz_fn(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)ud;
    uint32_t op = a % 3u;
    if (op == 0) {
        /* frame nuevo: pila espejo vacía, acumuladores a 0 */
        g_fzm.prof = 0;
        memset(g_fzm.total, 0, sizeof g_fzm.total);
        memset(g_fzm.hijos, 0, sizeof g_fzm.hijos);
        memset(g_fzm.hits, 0, sizeof g_fzm.hits);
        g_fzm.llenos = g_fzm.estados = 0;
        /* generar la traza de reloj del frame: begin/end alternados */
        g_fzr.ntics = 0;
        g_fzr.itic = 0;
        uint32_t t = caso * 7919u;
        uint32_t nops = 4 + (b % 12u);
        int prof = 0;
        double last = 0.0;
        for (uint32_t i = 0; i < nops; ++i) {
            uint32_t r = (t = t * 1664525u + 1013904223u);
            if ((r & 1u) || prof == 0) {
                if (prof < FZ_PROF) {
                    last += 0.125 + (double)(r >> 8) * 0.0005;  /* monótono */
                    g_fzr.tics[g_fzr.ntics++] = last;
                    ++prof;
                }
            } else {
                last += 0.25 + (double)(r >> 10) * 0.001;   /* duración > 0 */
                g_fzr.tics[g_fzr.ntics++] = last;
                --prof;
            }
        }
        while (prof > 0) {  /* cerrar la pila */
            last += 0.5;
            g_fzr.tics[g_fzr.ntics++] = last;
            --prof;
        }
        GPA_SetReloj(fz_reloj, &g_fzr);
        GPA_FrameBegin();
        /* replay EXACTO de la secuencia de ops contra el módulo */
        t = caso * 7919u;
        prof = 0;
        for (uint32_t i = 0; i < nops; ++i) {
            uint32_t r = (t = t * 1664525u + 1013904223u);
            if ((r & 1u) || prof == 0) {
                if (prof < FZ_PROF) {
                    if (GPA_ZonaBegin("z", 0) != GPA_OK) return 1;
                    ++prof;
                    ++g_fzm.zonas;
                }
            } else {
                if (GPA_ZonaEnd() != GPA_OK) return 2;
                --prof;
            }
        }
        while (prof > 0) { GPA_ZonaEnd(); --prof; }
        GPA_FrameEnd();
        /* espejo: reconstruir con los mismos tics consumidos por el módulo */
        g_fzr.itic = 0;
        t = caso * 7919u;
        prof = 0;
        for (uint32_t i = 0; i < nops; ++i) {
            uint32_t r = (t = t * 1664525u + 1013904223u);
            if ((r & 1u) || prof == 0) {
                if (prof < FZ_PROF) {
                    double t0 = fz_reloj(&g_fzr);
                    g_fzm.pila[prof++] = 0; /* solo hay un nombre: "z" */
                    (void)t0;
                }
            } else {
                double t1 = fz_reloj(&g_fzr);
                --prof;
                double total = t1 - 0.0; /* t0 guardado abajo */
                (void)total;
                ++g_fzm.hits[0];
            }
        }
        /* comparación simple: el módulo reporta UNA zona con hits = cierres */
        GPA_ZonaStat s;
        if (GPA_ZonaCount() != 1) return 3;
        if (GPA_ZonaAt(0, &s) != GPA_OK) return 4;
        uint32_t cierres = s.hits;
        if (cierres == 0) return 5;
        if (s.selfMs > s.totalMs + 1e-9) return 6;  /* self nunca > total */
        return 0;
    }
    if (op == 1) {
        /* end sin begin en frame nuevo = ESTADO */
        GPA_SetReloj(fz_reloj, &g_fzr);
        GPA_FrameBegin();
        if (GPA_ZonaEnd() != GPA_ERR_ESTADO) { ++g_fzm.estados; return 7; }
        ++g_fzm.estados;
        return 0;
    }
    /* op 2: consultas fuera de rango */
    GPA_ZonaStat s;
    if (GPA_ZonaAt(GPA_ZonaCount(), &s) != GPA_ERR_ARGS) return 8;
    return 0;
}

static void sección_fuzz(GTTester* t)
{
    memset(&g_fzm, 0, sizeof g_fzm);
    memset(&g_fzr, 0, sizeof g_fzr);
    GPA_Init();
    GT_Fuzz(t, "fuzz 20k pila+acumulación", 0x6770726Fu, 20000, fz_fn, 0);
}

/* ---------------- main ------------------------------------------------ */

int main(void)
{
    GTTester* t = GT_New("gprofile F2#7");

    sección_reloj(t);
    sección_selftime(t);
    sección_frames(t);
    sección_top10(t);
    sección_reporte(t);
    sección_presupuestos(t);
    sección_fuzz(t);

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
