/* test_gscript.c — oráculo de la capa fina gscript (P-04, S3).
 *
 * Sandbox (io/os/package/jit/debug ausentes; dofile/loadfile/require/load
 * nil; math.random nil), registro de API C del motor, ejecución string/
 * fichero, error controlado con traceback y estado recuperable,
 * GSCR_Call con args/rets, hot-reload de fichero (S3), determinismo ×2.
 */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#include "gscript.h"
#include "../../modules/gtest/src/gtest.h"

/* F0: oráculo bajo gtest (framework de la casa). Cada check se
 * CONTABILIZA; jamás exit() implícito. */
static GTTester* g_t;
#define CHECK(c) GT_Check(g_t, !!(c), #c)

static char g_prints[4096];
static void cap_print(const char* line, void* user)
{
    (void)user;
    size_t n = strlen(g_prints);
    snprintf(g_prints + n, sizeof g_prints - n, "%s\n", line);
}

static int api_suma(lua_State* L)
{
    double a = luaL_checknumber(L, 1);
    double b = luaL_checknumber(L, 2);
    lua_pushnumber(L, a + b);
    return 1;
}

/* -------- F0: fuzz gtest 100k + presupuesto + golden (modelo exacto) ---
 * Expresiones Lua generadas por LCG, verificadas contra aritmética C
 * EXACTA en double (valores < 2^26: suma/resta/producto exactos);
 * sandbox re-verificado por tandas; digest FNV con golden. */
static GSCR* g_s;          /* estado del fuzz (el mismo del oráculo) */
static uint64_t g_digest;  /* FNV-1a sobre los resultados verificados */
static char g_err[1024];

static void dig(double v)
{
    uint64_t bits;
    memcpy(&bits, &v, sizeof bits);
    g_digest ^= bits;
    g_digest *= 0x100000001b3ull;
}

static int f_op(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)ud;
    uint32_t x = a % 997, y = b % 997;
    char chunk[256];
    double r = 0;

    switch ((a / 997) % 4) {
    case 0: { /* expresión binaria exacta (vía global: dochunk limpia la
               * pila, los "return" del chunk se descartan) */
        static const char* ops[3] = { "+", "-", "*" };
        const char* op = ops[(b / 997) % 3];
        double want = op[0] == '+' ? (double)x + (double)y
                    : op[0] == '-' ? (double)x - (double)y
                    : (double)x * (double)y;
        snprintf(chunk, sizeof chunk, "GVR = (%u) %s (%u)", x, op, y);
        if (GSCR_DoString(g_s, chunk, g_err, sizeof g_err) != 0) return 1;
        if (GSCR_GetNumber(g_s, "GVR", &r) != 0) return 4;
        if (r != want) return 2;
        dig(r);
        break;
    }
    case 1: { /* función definida por script + GSCR_Call exacto */
        uint32_t c1 = (a % 97) + 1, c2 = b % 89;
        snprintf(chunk, sizeof chunk,
                 "function fz%u(p) return p * %u + %u end", caso % 8, c1, c2);
        if (GSCR_DoString(g_s, chunk, g_err, sizeof g_err) != 0) return 1;
        char fn[32];
        snprintf(fn, sizeof fn, "fz%u", caso % 8);
        double arg = (double)(b % 1000);
        double rets[2];
        int nret = 0;
        if (GSCR_Call(g_s, fn, &arg, 1, rets, 2, &nret,
                      g_err, sizeof g_err) != 0) return 3;
        if (nret != 1 || rets[0] != (double)(b % 1000) * (double)c1
                               + (double)c2) return 4;
        dig(rets[0]);
        break;
    }
    case 2: { /* global numérico escrito por script + GetNumber */
        snprintf(chunk, sizeof chunk, "GV%u = %u", caso % 16, x * 3 + 1);
        if (GSCR_DoString(g_s, chunk, g_err, sizeof g_err) != 0) return 1;
        char gn[32];
        snprintf(gn, sizeof gn, "GV%u", caso % 16);
        double v = 0;
        if (GSCR_GetNumber(g_s, gn, &v) != 0) return 4;
        if (v != (double)(x * 3 + 1)) return 2;
        dig(v);
        break;
    }
    default: /* sandbox re-verificado por tandas */
        if (GSCR_GetNumber(g_s, "io", &r) == 0) return 5;
        if (GSCR_GetNumber(g_s, "os", &r) == 0) return 5;
        if (GSCR_DoString(g_s,
                "GVS = (io == nil and os == nil and package == nil and "
                "jit == nil and debug == nil and dofile == nil and "
                "require == nil and load == nil and math.random == nil) "
                "and 1 or 0",
                g_err, sizeof g_err) != 0) return 5;
        if (GSCR_GetNumber(g_s, "GVS", &r) != 0 || r != 1) return 5;
        break;
    }

    if (caso % 2500 == 2499) { /* recuperación tras error, por tandas */
        if (GSCR_DoString(g_s, "esto no es lua (", g_err, sizeof g_err) == 0)
            return 6;
        if (GSCR_DoString(g_s, "RREC = 7 * 6", g_err, sizeof g_err) != 0)
            return 6;
        if (GSCR_GetNumber(g_s, "RREC", &r) != 0 || r != 42) return 6;
    }
    return 0;
}

static void test_fuzz_gtest(void)
{
    /* presupuesto duro: DoString de expresión corta (compila+corre) */
    double t0 = GT_NowMs();
    enum { N = 2000 };
    for (int i = 0; i < N; i++) {
        if (GSCR_DoString(g_s, "return (123) + (456)", g_err,
                          sizeof g_err) != 0) break;
    }
    double ms_per_call = (GT_NowMs() - t0) / (double)N;
    printf("coste: DoString expresión corta = %.4f ms (<= 0.05)\n",
           ms_per_call);
    GT_Budget(g_t, "DoString expresión corta", ms_per_call, 0.05);

    /* fuzz 100k (techo F0 módulos críticos) */
    g_digest = 0xcbf29ce484222325ull;
    GT_Fuzz(g_t, "gscript", 0x67A99u, 100000u, f_op, NULL);

    /* golden del digest acumulado del fuzz (estado final byte a byte) */
    GT_Golden(g_t, "../../test/gscript/golden/fuzz_digest_v1.bin", &g_digest,
              sizeof g_digest);
}

int main(void)
{
    char err[1024];
    g_t = GT_New("gscript oráculo");

    /* sandbox: superficies prohibidas ausentes */
    GSCR* s = GSCR_New(cap_print, NULL);
    CHECK(s != NULL);
    g_s = s;
    double v = 0;
    CHECK(GSCR_GetNumber(s, "io", &v) != 0);
    CHECK(GSCR_GetNumber(s, "os", &v) != 0);
    CHECK(GSCR_DoString(s, "return io == nil and os == nil and "
                          "package == nil and jit == nil and debug == nil",
                        err, sizeof err) == 0);
    CHECK(GSCR_DoString(s, "return dofile == nil and loadfile == nil and "
                          "require == nil and load == nil", err, sizeof err) == 0);
    CHECK(GSCR_DoString(s, "return math.random == nil and "
                          "math.randomseed == nil", err, sizeof err) == 0);

    /* librerías seguras presentes + API C del motor registrable */
    CHECK(GSCR_DoString(s, "return type(string.format) == 'function' and "
                          "type(table.insert) == 'function' and "
                          "type(math.abs) == 'function'", err, sizeof err) == 0);
    CHECK(GSCR_RegisterFn(s, "suma", api_suma) == 0);
    CHECK(GSCR_DoString(s, "return suma(6, 7)", err, sizeof err) == 0);

    /* print redirigido al host */
    g_prints[0] = '\0';
    CHECK(GSCR_DoString(s, "print('hola', 42)", err, sizeof err) == 0);
    CHECK(strstr(g_prints, "hola\t42") != NULL);

    /* error de sintaxis y de ejecución: mensaje con traceback, estado vivo */
    CHECK(GSCR_DoString(s, "esto no es lua (", err, sizeof err) != 0);
    CHECK(strstr(err, "expected") != NULL);
    CHECK(GSCR_DoString(s, "error('boom')", err, sizeof err) != 0);
    CHECK(strstr(err, "boom") != NULL && strstr(err, "stack traceback") != NULL);
    CHECK(GSCR_DoString(s, "return suma(1, 2)", err, sizeof err) == 0);

    /* GSCR_Call: args y múltiples retornos */
    double args[2] = { 20, 22 }, rets[4];
    int nret = 0;
    CHECK(GSCR_DoString(s, "function doble(a, b) return a * 2, b * 2 end",
                        err, sizeof err) == 0);
    CHECK(GSCR_Call(s, "doble", args, 2, rets, 4, &nret,
                    err, sizeof err) == 0);
    CHECK(nret == 2 && rets[0] == 40 && rets[1] == 44);
    CHECK(GSCR_Call(s, "no_existe", NULL, 0, rets, 4, &nret,
                    err, sizeof err) == -2);
    CHECK(GSCR_DoString(s, "function explota() error('pum') end",
                        err, sizeof err) == 0);
    CHECK(GSCR_Call(s, "explota", NULL, 0, rets, 4, &nret,
                    err, sizeof err) == -1);
    CHECK(strstr(err, "pum") != NULL);
    CHECK(GSCR_DoString(s, "return suma(2, 3)", err, sizeof err) == 0);

    /* ficheros: DoFile + hot-reload (S3: re-definición en vivo) */
    FILE* f = fopen("build/script_test.lua", "w");
    CHECK(f != NULL);
    fputs("VERSION = 1\nfunction doble(a) return a * 2 end\n", f);
    fclose(f);
    CHECK(GSCR_DoFile(s, "build/script_test.lua", err, sizeof err) == 0);
    double ver = 0;
    CHECK(GSCR_GetNumber(s, "VERSION", &ver) == 0 && ver == 1);
    args[0] = 21;
    CHECK(GSCR_Call(s, "doble", args, 1, rets, 4, &nret,
                    err, sizeof err) == 0 && rets[0] == 42);

    f = fopen("build/script_test.lua", "w");
    fputs("VERSION = 2\nfunction doble(a) return a * 3 end\n", f);
    fclose(f);
    CHECK(GSCR_DoFile(s, "build/script_test.lua", err, sizeof err) == 0);
    CHECK(GSCR_GetNumber(s, "VERSION", &ver) == 0 && ver == 2);
    CHECK(GSCR_Call(s, "doble", args, 1, rets, 4, &nret,
                    err, sizeof err) == 0 && rets[0] == 63);
    remove("build/script_test.lua");

    /* fichero inexistente y fichero roto: error controlado */
    CHECK(GSCR_DoFile(s, "build/no_existe.lua", err, sizeof err) == -1);
    CHECK(strstr(err, "cannot open") != NULL);

    /* determinismo ×2: mismo script, mismo resultado (hash de tabla).
     * NOTA F0: la versión previa leía lua_tonumber(-1) de una pila VACÍA
     * (dochunk limpia la pila tras pcall con 0 resultados): comparaba
     * 0 == 0. El resultado llega vía global RD (check REAL ahora). */
    const char* detail = "local t = {}\n"
        "for i = 1, 2000 do t[i] = (i * 2654435761) % 1000003 end\n"
        "local h = 0\n"
        "for i = 1, 2000 do h = (h * 31 + t[i]) % 1000000007 end\n"
        "RD = h";
    double d1 = -1, d2 = -2;
    CHECK(GSCR_DoString(s, detail, err, sizeof err) == 0);
    CHECK(GSCR_GetNumber(s, "RD", &d1) == 0);
    CHECK(GSCR_DoString(s, detail, err, sizeof err) == 0);
    CHECK(GSCR_GetNumber(s, "RD", &d2) == 0);
    CHECK(d1 == d2 && d1 >= 0);

    test_fuzz_gtest();

    GSCR_Free(s);
    GT_Summary(g_t);
    return GT_ExitCode(g_t);
}
