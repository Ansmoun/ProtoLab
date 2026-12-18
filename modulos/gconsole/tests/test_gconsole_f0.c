/* test_gconsole_f0.c — oráculo F2 #9 de gconsole: cola FIFO con recorte
 * honesto (I1), despachador único integrado>host>cvar>desconocido (I2),
 * cvars vivas de gconf por tipo con clamp/strict y reset (I3), historial
 * anillo (I4), salida anillo con descarte contable (I5), autocompletado
 * strcmp asc con techo (I6), determinismo con golden (I7), args honestos
 * (I8). Presupuestos GT_Budget; fuzz 20k con modelo espejo (cola +
 * despacho + anillos). Determinista, headless.
 */
#include "../src/gconsole.h"
#include "../../gconf/src/gconf.h"
#include "../../gtest/src/gtest.h"

#include <stdio.h>
#include <string.h>

#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
#define ASAN_X 10
#else
#define ASAN_X 1
#endif

/* host: comandos tp/spawn (T1: despachador único compartido) */
static char g_ultimo_tp[128];
static uint32_t g_spawns;

static void cmd_tp(int argc, char* argv[], void* ud)
{
    (void)ud;
    snprintf(g_ultimo_tp, sizeof g_ultimo_tp, "%s %s %s",
             argc > 1 ? argv[1] : "?", argc > 2 ? argv[2] : "?",
             argc > 3 ? argv[3] : "?");
}

static void cmd_spawn(int argc, char* argv[], void* ud)
{
    (void)argc; (void)argv; (void)ud;
    ++g_spawns;
}

static void schema(void)
{
    GC_Init(0);
    GC_Define("fullscreen", GC_BOOL, 0, 0, 0, 1);          /* false */
    GC_Define("gravedad", GC_FLOAT, 9.8, 0, 0, 100);       /* clamp */
    GC_Define("nombre", GC_STR, 0, "proto", 0, 0);
    GC_Define("vidas", GC_INT, 3, 0, 0, 99);
}

static void host(void)
{
    GCN_Registrar("spawn", cmd_spawn, 0);
    GCN_Registrar("tp", cmd_tp, 0);
}

static int salida_tiene(const char* esperada)
{
    for (uint32_t i = 0; i < GCN_SalidaCount(); ++i)
        if (strcmp(GCN_SalidaAt(i), esperada) == 0) return 1;
    return 0;
}

/* ---------------- 1. args honestos (I8) ------------------------------- */

static void sección_args(GTTester* t)
{
    GCN_Init();
    schema();
    GT_CheckEqI64(t, GCN_Enviar(0), GCN_ERR_ARGS, "enviar NULL = ARGS");
    GT_CheckEqI64(t, GCN_Registrar(0, cmd_tp, 0), GCN_ERR_ARGS,
                  "registrar NULL = ARGS");
    GT_CheckEqI64(t, GCN_Registrar("tp", 0, 0), GCN_ERR_ARGS,
                  "registrar fn NULL = ARGS");
    GT_CheckEqI64(t, GCN_Registrar("help", cmd_tp, 0), GCN_ERR_LLENO,
                  "registrar integrado = LLENO (sin sombras)");
    GT_CheckEqI64(t, GCN_Ejecutar(), GCN_OK, "ejecutar con cola vacía = OK");
    GT_CheckEqU64(t, GCN_Ejecutadas(), 0, "nada ejecutado");
    GT_CheckEqI64(t, GCN_SalidaAt(0) == 0, 1, "salida vacía");
    GT_CheckEqI64(t, GCN_HistorialAt(0) == 0, 1, "historial vacío");
}

/* ---------------- 2. cola FIFO y recorte (I1) ------------------------- */

static void sección_cola(GTTester* t)
{
    GCN_Init();
    schema();
    GCN_Enviar("echo a");
    GCN_Enviar("echo b");
    GCN_Enviar("echo c");
    /* entre Enviar y Ejecutar no hay salida (dos fases) */
    GT_CheckEqU64(t, GCN_SalidaCount(), 0, "dos fases: sin salida aún");
    GT_CheckEqI64(t, GCN_Ejecutar(), GCN_OK, "ejecutar");
    GT_CheckEqU64(t, GCN_SalidaCount(), 3, "3 líneas de salida");
    GT_CheckEqI64(t, strcmp(GCN_SalidaAt(0), "a") == 0 &&
                  strcmp(GCN_SalidaAt(1), "b") == 0 &&
                  strcmp(GCN_SalidaAt(2), "c") == 0, 1, "FIFO exacta");

    /* recorte honesto a 127 bytes */
    GCN_Init();
    schema();
    char larga[300];
    memset(larga, 'x', sizeof larga - 1);
    larga[sizeof larga - 1] = 0;
    GCN_Enviar(larga);
    GCN_Ejecutar();
    GT_CheckEqI64(t, (int)strlen(GCN_HistorialAt(0)), 127,
                  "línea recortada a 127 en historial");

    /* techo de cola: 32 OK, la 33ª = LLENO */
    GCN_Init();
    schema();
    for (int i = 0; i < 32; ++i)
        GT_CheckEqI64(t, GCN_Enviar("echo x"), GCN_OK, "cola llena exacta");
    GT_CheckEqI64(t, GCN_Enviar("echo y"), GCN_ERR_LLENO, "33ª = LLENO");
    GT_CheckEqI64(t, GCN_Ejecutar(), GCN_OK, "ejecutar cola llena");
    GT_CheckEqU64(t, GCN_SalidaCount(), 32, "32 ejecutadas");
    /* el rastro del descarte vive en stats */
    GCN_Enviar("stats");
    GCN_Ejecutar();
    GT_CheckEqI64(t, salida_tiene(
                  "ejecutadas=33 cambios=0 desconocidos=0 "
                  "descartes_cola=1 descartes_salida=0"), 1,
                  "stats: descartes_cola=1 contable");

    /* vacías: no-op sin historial */
    GCN_Init();
    schema();
    GCN_Enviar("");
    GCN_Enviar("   ");
    GCN_Ejecutar();
    GT_CheckEqU64(t, GCN_HistorialCount(), 0, "vacías no entran al historial");
    GT_CheckEqU64(t, GCN_Ejecutadas(), 0, "vacías no cuentan ejecutadas");
}

/* ---------------- 3. despachador único (I2) ---------------------------- */

static void sección_despacho(GTTester* t)
{
    GCN_Init();
    schema();
    host();

    /* host recibe argc/argv */
    GCN_Enviar("tp 1 2 3");
    GCN_Enviar("spawn");
    GCN_Enviar("spawn");
    GCN_Ejecutar();
    GT_CheckEqI64(t, strcmp(g_ultimo_tp, "1 2 3") == 0, 1, "tp: argv al host");
    GT_CheckEqU64(t, g_spawns, 2, "spawn x2");

    /* excedente de tokens pegado al último (echo crudo) */
    GCN_Enviar("echo hola mundo y resto");
    GCN_Ejecutar();
    GT_CheckEqI64(t, salida_tiene("hola mundo y resto"), 1,
                  "echo: resto crudo intacto");

    /* desconocido */
    uint32_t antes = GCN_Desconocidos();
    GCN_Enviar("patata 1");
    GCN_Ejecutar();
    GT_CheckEqU64(t, GCN_Desconocidos(), antes + 1, "desconocido contable");
    GT_CheckEqI64(t, salida_tiene("desconocido: patata"), 1,
                  "salida de desconocido");

    /* comando inexistente con nombre de integrado ya probado (sin sombras);
     * el host NO puede sombrear integrados pero SÍ convive con cvars */
    GCN_Enviar("vidas 7");
    GCN_Enviar("vidas");
    GCN_Ejecutar();
    GT_CheckEqI64(t, salida_tiene("vidas = 7"), 1, "cvar set + print");
}

/* ---------------- 4. cvars vivas (I3) ---------------------------------- */

static void sección_cvars(GTTester* t)
{
    GCN_Init();
    schema();

    GCN_Enviar("set gravedad 20.5");
    GCN_Ejecutar();
    GT_CheckEqI64(t, salida_tiene("gravedad = 20.5000"), 1, "set float");
    GT_CheckEqU64(t, GCN_Cambios(), 1, "cambios=1");
    GT_CheckEqF64(t, GC_GetFloat(GC_Id("gravedad"), 0), 20.5, 1e-9,
                  "gconf recibió el set");

    /* clamp del schema: 999 -> 100 */
    GCN_Enviar("set gravedad 999");
    GCN_Ejecutar();
    GT_CheckEqF64(t, GC_GetFloat(GC_Id("gravedad"), 0), 100.0, 1e-9,
                  "clamp del schema respetado");

    /* tipo malo */
    GCN_Enviar("set vidas hola");
    GCN_Ejecutar();
    GT_CheckEqI64(t, salida_tiene("error set vidas (tipo)"), 1,
                  "set tipo malo = error honesto");
    GT_CheckEqU64(t, GCN_Cambios(), 2, "el set fallido no cuenta (2 OK antes)");

    /* bool y str */
    GCN_Enviar("set fullscreen true");
    GCN_Enviar("set nombre motor");
    GCN_Ejecutar();
    GT_CheckEqI64(t, GC_GetBool(GC_Id("fullscreen"), 0) == 1, 1, "set bool");
    GT_CheckEqI64(t, strcmp(GC_GetStr(GC_Id("nombre"), ""), "motor") == 0, 1,
                  "set str");

    /* reset */
    GCN_Enviar("reset gravedad");
    GCN_Ejecutar();
    GT_CheckEqF64(t, GC_GetFloat(GC_Id("gravedad"), 0), 9.8, 1e-9,
                  "reset al default");
    GT_CheckEqI64(t, salida_tiene("gravedad = 9.8000"), 1, "reset con print");

    /* set directo sin "set" (T1: Cvar_Command) */
    GCN_Enviar("vidas 42");
    GCN_Ejecutar();
    GT_CheckEqI64(t, (int)GC_GetInt(GC_Id("vidas"), 0), 42, "set directo");

    /* cvar no declarada */
    GCN_Enviar("set cielo azul");
    GCN_Ejecutar();
    GT_CheckEqI64(t, salida_tiene("cvar no declarado: cielo"), 1,
                  "schema es la ley: no se inventa");
}

/* ---------------- 5. historial anillo (I4) ----------------------------- */

static void sección_historial(GTTester* t)
{
    GCN_Init();
    schema();
    char lin[32];
    for (int i = 0; i < 20; ++i) {
        snprintf(lin, sizeof lin, "echo n%d", i);
        GCN_Enviar(lin);
    }
    GCN_Ejecutar();
    GT_CheckEqU64(t, GCN_HistorialCount(), GCN_MAX_HISTORIAL,
                  "anillo lleno = 16");
    GT_CheckEqI64(t, strcmp(GCN_HistorialAt(0), "echo n4") == 0, 1,
                  "la más vieja viva = n4 (n0..n3 descartadas)");
    GT_CheckEqI64(t, strcmp(GCN_HistorialAt(15), "echo n19") == 0, 1,
                  "la más nueva = n19");
    /* el historial guarda la línea ORIGINAL, no tokenizada */
    GT_CheckEqI64(t, salida_tiene("n19"), 1, "salida del último echo");
}

/* ---------------- 6. salida anillo (I5) -------------------------------- */

static void sección_salida(GTTester* t)
{
    GCN_Init();
    schema();
    char lin[32];
    for (int i = 0; i < 80; ++i) {
        snprintf(lin, sizeof lin, "echo s%d", i);
        GCN_Enviar(lin);
        GCN_Ejecutar();          /* de a una: la cola tiene techo 32 */
    }
    GT_CheckEqU64(t, GCN_SalidaCount(), GCN_MAX_SALIDA, "anillo lleno = 64");
    GT_CheckEqI64(t, GCN_DescartesSalida() > 0, 1, "descartes contables");
    GT_CheckEqI64(t, strcmp(GCN_SalidaAt(0), "s16") == 0, 1,
                  "la más antigua viva = s16");
    GT_CheckEqI64(t, strcmp(GCN_SalidaAt(63), "s79") == 0, 1,
                  "la más nueva = s79");

    /* clear vacía sin rastro */
    GCN_Enviar("clear");
    GCN_Ejecutar();
    GT_CheckEqU64(t, GCN_SalidaCount(), 0, "clear: salida vacía");
}

/* ---------------- 7. autocompletado (I6) ------------------------------- */

static void sección_completar(GTTester* t)
{
    GCN_Init();
    schema();
    host();   /* spawn, tp */

    const char* out[GCN_MAX_COMPLETAR];
    uint32_t total = GCN_Autocompletar("s", out);
    GT_CheckEqI64(t, strcmp(out[0], "set") == 0, 1, "s: set primero");
    GT_CheckEqI64(t, strcmp(out[1], "spawn") == 0, 1, "s: spawn (host)");
    GT_CheckEqI64(t, strcmp(out[2], "stats") == 0, 1, "s: stats");
    GT_CheckEqU64(t, total, 3, "s: 3 matches (set/spawn/stats)");

    total = GCN_Autocompletar("", out);
    GT_CheckEqU64(t, total, 8u + 2u + 4u, "vacío: 8 integrados + 2 host + 4 cvars");
    GT_CheckEqI64(t, strcmp(out[0], "clear") == 0, 1, "asc: clear primero");

    total = GCN_Autocompletar("g", out);
    GT_CheckEqU64(t, total, 1, "g: solo gravedad");
    GT_CheckEqI64(t, strcmp(out[0], "gravedad") == 0, 1, "g: gravedad");

    total = GCN_Autocompletar("zzz", out);
    GT_CheckEqU64(t, total, 0, "sin matches = 0");

    /* techo: schema de 20 cvars con prefijo "c" + ningún comando */
    GCN_Shutdown();
    GC_Init(0);
    for (int i = 0; i < 20; ++i) {
        char nom[16];
        snprintf(nom, sizeof nom, "cvar%02d", i);
        GC_Define(nom, GC_INT, (double)i, 0, 0, 0);
    }
    total = GCN_Autocompletar("cvar", out);
    GT_CheckEqU64(t, total, 20, "total = 20 matches");
    GT_CheckEqI64(t, out[GCN_MAX_COMPLETAR - 1] != 0, 1, "tabla llena = 8");
    GT_CheckEqI64(t, strcmp(out[0], "cvar00") == 0 &&
                  strcmp(out[7], "cvar07") == 0, 1, "primeros 8 asc");
}

/* ---------------- 8. golden (I7) --------------------------------------- */

static void sesion_golden(char* buf, size_t cap)
{
    size_t u = 0;
    GCN_Init();
    GC_Init(0);
    schema();
    host();
    GCN_Enviar("help");
    GCN_Enviar("list");
    GCN_Enviar("set gravedad 12.5");
    GCN_Enviar("set fullscreen false");
    GCN_Enviar("reset vidas");
    GCN_Enviar("vidas 9");
    GCN_Enviar("tp 1 2 3");
    GCN_Enviar("echo hola mundo");
    GCN_Enviar("patata");
    GCN_Enviar("stats");
    GCN_Ejecutar();
    for (uint32_t i = 0; i < GCN_SalidaCount() && u < cap - 256; ++i)
        u += (size_t)snprintf(buf + u, cap - u, "| %s\n", GCN_SalidaAt(i));
}

static void sección_golden(GTTester* t)
{
    char a[8192], b[8192];
    sesion_golden(a, sizeof a);
    sesion_golden(b, sizeof b);
    GT_CheckEqU64(t, GT_Hash(a, strlen(a)), GT_Hash(b, strlen(b)),
                  "sesión idéntica en 2 corridas");
    GT_Golden(t, "tests/golden/gconsole_f0_sesion.golden", a, strlen(a));
}

/* ---------------- 9. presupuestos -------------------------------------- */

static void ejecutar_32(void)
{
    GCN_Enviar("list");
    for (int i = 0; i < 31; ++i) GCN_Enviar("echo x");
    GCN_Ejecutar();
}

static void completar(void)
{
    const char* out[GCN_MAX_COMPLETAR];
    GCN_Autocompletar("s", out);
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
    GCN_Init();
    GC_Init(0);
    schema();
    GT_Budget(t, "Ejecutar 32 líneas", min_ms(100, ejecutar_32) * ASAN_X,
              0.10 * ASAN_X);
    GT_Budget(t, "Autocompletar", min_ms(100, completar) * ASAN_X,
              0.02 * ASAN_X);
}

/* ---------------- 10. fuzz 20k (modelo espejo) ------------------------- */

typedef struct {
    char     cola[GCN_MAX_COLA][GCN_MAX_LINEA];
    uint32_t ncola;
    char     hist[GCN_MAX_HISTORIAL][GCN_MAX_LINEA];
    uint32_t nhist;
    char     sal[GCN_MAX_SALIDA][GCN_MAX_LINEA];
    uint32_t nsal;
    uint32_t ejec, desc_cola, desc_sal, desc_hist;
} Fz;

static Fz g_fz;

static void fz_salir(const char* l)
{
    if (g_fz.nsal == GCN_MAX_SALIDA) {
        memmove(g_fz.sal, g_fz.sal + 1,
                (GCN_MAX_SALIDA - 1) * GCN_MAX_LINEA);
        --g_fz.nsal;
        ++g_fz.desc_sal;
    }
    snprintf(g_fz.sal[g_fz.nsal++], GCN_MAX_LINEA, "%s", l);
}

static void fz_hist(const char* l)
{
    if (g_fz.nhist == GCN_MAX_HISTORIAL) {
        memmove(g_fz.hist, g_fz.hist + 1,
                (GCN_MAX_HISTORIAL - 1) * GCN_MAX_LINEA);
        --g_fz.nhist;
    }
    snprintf(g_fz.hist[g_fz.nhist++], GCN_MAX_LINEA, "%s", l);
}

static void fz_enviar(const char* l)
{
    if (g_fz.ncola == GCN_MAX_COLA) {
        ++g_fz.desc_cola;
        return;
    }
    char dst[GCN_MAX_LINEA];
    size_t n = strlen(l);
    if (n >= GCN_MAX_LINEA) n = GCN_MAX_LINEA - 1;
    memcpy(dst, l, n);
    dst[n] = 0;
    snprintf(g_fz.cola[g_fz.ncola++], GCN_MAX_LINEA, "%s", dst);
}

static void fz_ejecutar(void)
{
    while (g_fz.ncola > 0) {
        char lin[GCN_MAX_LINEA];
        memcpy(lin, g_fz.cola[0], GCN_MAX_LINEA);
        memmove(g_fz.cola, g_fz.cola + 1,
                (--g_fz.ncola) * GCN_MAX_LINEA);
        const char* p = lin;
        while (*p == ' ' || *p == '\t') ++p;
        if (*p == 0) continue;
        ++g_fz.ejec;
        fz_hist(lin);
        if (strncmp(p, "echo", 4) == 0 &&
            (p[4] == ' ' || p[4] == '\t')) {
            const char* r = p + 4;
            while (*r == ' ' || *r == '\t') ++r;
            fz_salir(r);
        } else if (strncmp(p, "zz", 2) == 0 &&
                   (p[2] == ' ' || p[2] == 0)) {
            fz_salir("desconocido: zz");
        }
        /* otras líneas: sin efecto en salida para el espejo */
    }
}

static int fz_fn(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)ud;
    uint32_t r = caso * 2654435761u + a * 97u + b;
    uint32_t op = b % 4u;
    char lin[GCN_MAX_LINEA];

    if (op == 0) {
        snprintf(lin, sizeof lin, "echo t%u", (unsigned)(r % 1000u));
        fz_enviar(lin);
        return GCN_Enviar(lin) == GCN_OK ? 0 : 1;
    }
    if (op == 1) {
        snprintf(lin, sizeof lin, "zz %u", (unsigned)(r % 1000u));
        fz_enviar(lin);
        return GCN_Enviar(lin) == GCN_OK ? 0 : 1;
    }
    if (op == 2) {
        fz_enviar("   ");               /* vacía: no-op en ambos */
        return GCN_Enviar("   ") == GCN_OK ? 0 : 1;
    }
    fz_ejecutar();
    GCN_Ejecutar();
    if (GCN_Ejecutadas() != g_fz.ejec) return 1;
    if (GCN_HistorialCount() != g_fz.nhist) return 1;
    if (GCN_SalidaCount() != g_fz.nsal) return 1;
    for (uint32_t i = 0; i < g_fz.nhist; ++i)
        if (strcmp(GCN_HistorialAt(i), g_fz.hist[i]) != 0) return 1;
    for (uint32_t i = 0; i < g_fz.nsal; ++i)
        if (strcmp(GCN_SalidaAt(i), g_fz.sal[i]) != 0) return 1;
    return 0;
}

static void sección_fuzz(GTTester* t)
{
    GCN_Init();
    memset(&g_fz, 0, sizeof g_fz);
    GT_Fuzz(t, "fuzz 20k modelo espejo (cola+anillos+despacho)",
            0x434F4E53u, 20000, fz_fn, 0);
}

/* ---------------- main -------------------------------------------------- */

int main(void)
{
    GTTester* t = GT_New("gconsole F2#9");

    sección_args(t);
    sección_cola(t);
    sección_despacho(t);
    sección_cvars(t);
    sección_historial(t);
    sección_salida(t);
    sección_completar(t);
    sección_golden(t);
    sección_presupuestos(t);
    sección_fuzz(t);

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
