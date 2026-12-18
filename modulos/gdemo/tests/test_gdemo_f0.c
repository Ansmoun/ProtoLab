/* test_gdemo_f0.c — oráculo F2 #10 de gdemo: ciclo de escena (I1),
 * huella bit-exacto entre corridas (I2, handmade H2), determinismo del
 * reporte (I3, golden), perfil headless con reloj falso (I4), techos del
 * registro (I5), args honestos (I6), cap del buffer (I7). Fuzz 20k con
 * escenas LCG espejo; presupuestos GT_Budget. Determinista, headless.
 */
#include "../src/gdemo.h"
#include "gprofile.h"
#include "../../gtest/src/gtest.h"

#include <stdio.h>
#include <string.h>

#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
#define ASAN_X 10
#else
#define ASAN_X 1
#endif

/* escenas de la casa del oráculo: estado = contadores LCG deterministas */
typedef struct {
    uint32_t estado;
    uint32_t avances;
} Estado;

static void esc_iniciar(void* ud)
{
    Estado* e = ud;
    e->estado = 12345u;
    e->avances = 0;
}

static void esc_avanzar(uint32_t frame, void* ud)
{
    Estado* e = ud;
    e->estado = e->estado * 1664525u + 1013904223u + frame;
    ++e->avances;
}

static uint32_t esc_huella(void* ud)
{
    Estado* e = ud;
    return e->estado ^ (e->avances * 2654435761u);
}

static GDM_Escena escena(const char* nombre, uint32_t frames, Estado* est)
{
    GDM_Escena e;
    memset(&e, 0, sizeof e);
    e.nombre = nombre;
    e.frames = frames;
    e.iniciar = esc_iniciar;
    e.avanzar = esc_avanzar;
    e.huella = esc_huella;
    e.ud = est;
    return e;
}

/* ---------------- 1. args honestos (I6) ------------------------------- */

static void sección_args(GTTester* t)
{
    GDM_Init();
    Estado est;
    GDM_Escena e = escena("x", 10, &est);
    GT_CheckEqI64(t, GDM_Registrar(0), GDM_ERR_ARGS, "registrar NULL = ARGS");
    GT_CheckEqI64(t, GDM_Registrar(&(GDM_Escena){0}), GDM_ERR_ARGS,
                  "registrar vacía = ARGS");
    e.iniciar = 0;
    GT_CheckEqI64(t, GDM_Registrar(&e), GDM_ERR_ARGS, "sin iniciar = ARGS");
    e = escena("x", 10, &est);
    e.avanzar = 0;
    GT_CheckEqI64(t, GDM_Registrar(&e), GDM_ERR_ARGS, "sin avanzar = ARGS");
    e = escena("x", 10, &est);
    e.huella = 0;
    GT_CheckEqI64(t, GDM_Registrar(&e), GDM_ERR_ARGS, "sin huella = ARGS");
    e = escena("", 10, &est);
    GT_CheckEqI64(t, GDM_Registrar(&e), GDM_ERR_ARGS, "nombre vacío = ARGS");
    char buf[64]; size_t u = 0;
    GT_CheckEqI64(t, GDM_Auto(0, sizeof buf, &u), GDM_ERR_ARGS, "auto buf NULL");
    GT_CheckEqI64(t, GDM_Auto(buf, 0, &u), GDM_ERR_ARGS, "auto cap 0");
    GT_CheckEqI64(t, GDM_Shot("x", 1, buf, sizeof buf, &u), GDM_ERR_ESTADO,
                  "shot desconocida = ESTADO");
    GT_CheckEqI64(t, GDM_Shot(0, 1, buf, sizeof buf, &u), GDM_ERR_ESTADO,
                  "shot nombre NULL = ESTADO");
}

/* ---------------- 2. ciclo y huella (I1, I2) --------------------------- */

static void sección_ciclo(GTTester* t)
{
    GDM_Init();
    Estado e1, e2, e3;
    GT_CheckEqI64(t, GDM_Registrar(&(GDM_Escena){0}), GDM_ERR_ARGS, "guard");
    GT_CheckEqU64(t, GDM_Count(), 0, "registro vacío");
    GDM_Escena a = escena("fisica", 100, &e1);
    GDM_Escena b = escena("render", 50, &e2);
    GDM_Escena c = escena("audio", 10, &e3);
    GT_CheckEqI64(t, GDM_Registrar(&a), GDM_OK, "registrar fisica");
    GT_CheckEqI64(t, GDM_Registrar(&b), GDM_OK, "registrar render");
    GT_CheckEqI64(t, GDM_Registrar(&c), GDM_OK, "registrar audio");
    GT_CheckEqU64(t, GDM_Count(), 3, "3 escenas");

    char r1[512], r2[512]; size_t u1 = 0, u2 = 0;
    GT_CheckEqI64(t, GDM_Auto(r1, sizeof r1, &u1), GDM_OK, "auto 1");
    GT_CheckEqI64(t, GDM_Auto(r2, sizeof r2, &u2), GDM_OK, "auto 2");
    GT_CheckEqI64(t, strcmp(r1, r2) == 0, 1, "2 corridas: reporte bit-exacto");
    GT_CheckEqU64(t, u1, u2, "mismos bytes usados");
    GT_CheckEqI64(t, strstr(r1, "fisica frames=100 huella=") == r1 +
                  strlen("DEMO auto: 3 escenas\n"), 1,
                  "formato: encabezado + escenas");

    /* huella estable entre corridas shot del mismo n */
    char s1[128], s2[128];
    GT_CheckEqI64(t, GDM_Shot("fisica", 40, s1, sizeof s1, &u1), GDM_OK,
                  "shot 40 (1)");
    GT_CheckEqI64(t, GDM_Shot("fisica", 40, s2, sizeof s2, &u2), GDM_OK,
                  "shot 40 (2)");
    GT_CheckEqI64(t, strcmp(s1, s2) == 0, 1, "shot bit-exacto");

    /* shot parcial: iniciar + 40 avances == estado de auto truncado */
    Estado manual;
    esc_iniciar(&manual);
    for (uint32_t f = 0; f < 40; ++f) esc_avanzar(f, &manual);
    uint32_t esperada = esc_huella(&manual);
    char esperado[128];
    snprintf(esperado, sizeof esperado,
             "DEMO shot fisica frames=40 huella=%08x\n", esperada);
    GT_CheckEqI64(t, strcmp(s1, esperado) == 0, 1, "shot == modelo manual");

    /* shot n=0: solo iniciar + huella inicial */
    GT_CheckEqI64(t, GDM_Shot("fisica", 0, s1, sizeof s1, &u1), GDM_OK,
                  "shot 0");
    esc_iniciar(&manual);
    snprintf(esperado, sizeof esperado,
             "DEMO shot fisica frames=0 huella=%08x\n", esc_huella(&manual));
    GT_CheckEqI64(t, strcmp(s1, esperado) == 0, 1, "shot 0 == estado inicial");

    /* n > frames = ESTADO */
    GT_CheckEqI64(t, GDM_Shot("fisica", 101, s1, sizeof s1, &u1),
                  GDM_ERR_ESTADO, "shot 101 > frames = ESTADO");
}

/* ---------------- 3. techos (I5) --------------------------------------- */

static void sección_techos(GTTester* t)
{
    GDM_Init();
    Estado est;
    GDM_Escena e = escena("a", 1, &est);
    GT_CheckEqI64(t, GDM_Registrar(&e), GDM_OK, "a");
    GT_CheckEqI64(t, GDM_Registrar(&e), GDM_ERR_LLENO, "duplicado = LLENO");
    for (int i = 1; i < 16; ++i) {
        char nom[8];
        snprintf(nom, sizeof nom, "e%02d", i);
        GT_CheckEqI64(t, GDM_Registrar(&(GDM_Escena){
            .nombre = nom, .frames = 1, .iniciar = esc_iniciar,
            .avanzar = esc_avanzar, .huella = esc_huella, .ud = &est}),
            GDM_OK, "llenar registro");
    }
    GT_CheckEqU64(t, GDM_Count(), GDM_MAX_ESCENAS, "16 escenas");
    GT_CheckEqI64(t, GDM_Registrar(&(GDM_Escena){
        .nombre = "extra", .frames = 1, .iniciar = esc_iniciar,
        .avanzar = esc_avanzar, .huella = esc_huella, .ud = &est}),
        GDM_ERR_LLENO, "17ª = LLENO");

    /* nombre de 24+ = ARGS */
    GDM_Escena larga = escena("nombre-de-24-caracteres-ok", 1, &est);
    GT_CheckEqI64(t, GDM_Registrar(&larga), GDM_ERR_ARGS, "nombre >= 24 = ARGS");
}

/* ---------------- 4. perfil headless (I4) ------------------------------ */

static double g_tics[4096];
static uint32_t g_ntics, g_itics;

static void reloj_reset(uint32_t n)
{
    g_ntics = n;
    g_itics = 0;
    for (uint32_t i = 0; i < n; ++i) g_tics[i] = (double)i * 0.016;
}

static double reloj_falso(void* ud)
{
    (void)ud;
    if (g_ntics == 0) return 0.0;
    if (g_itics >= g_ntics) return g_tics[g_ntics - 1];
    return g_tics[g_itics++];
}

static void sección_perfil(GTTester* t)
{
    GDM_Init();
    Estado e1, e2;
    GDM_Registrar(&(GDM_Escena){.nombre = "fisica", .frames = 10,
                   .iniciar = esc_iniciar, .avanzar = esc_avanzar,
                   .huella = esc_huella, .ud = &e1});
    GDM_Registrar(&(GDM_Escena){.nombre = "render", .frames = 5,
                   .iniciar = esc_iniciar, .avanzar = esc_avanzar,
                   .huella = esc_huella, .ud = &e2});

    /* sin reloj: la corrida NO falla, el perfil se desactiva de facto */
    GDM_Perfil(1);
    char r[512]; size_t u = 0;
    GT_CheckEqI64(t, GDM_Auto(r, sizeof r, &u), GDM_OK,
                  "perfil sin reloj: corrida OK (I4)");

    /* con reloj falso: zonas por escena con hits = frames */
    GPA_Init();
    GPA_SetReloj(reloj_falso, 0);
    reloj_reset(64);
    GDM_Perfil(1);
    GT_CheckEqI64(t, GDM_Auto(r, sizeof r, &u), GDM_OK, "auto perfilado");
    GPA_FrameEnd();
    GPA_ZonaStat s;
    GT_CheckEqU64(t, GPA_ZonaCount(), 3, "3 zonas (demo + 2 escenas)");
    GPA_ZonaAt(0, &s);
    GT_CheckEqI64(t, strcmp(s.nombre, "demo") == 0, 1, "zona 0 = demo");
    GPA_ZonaAt(1, &s);
    GT_CheckEqI64(t, strcmp(s.nombre, "fisica") == 0 && s.hits == 10, 1,
                  "fisica: hits = 10 frames");
    GPA_ZonaAt(2, &s);
    GT_CheckEqI64(t, strcmp(s.nombre, "render") == 0 && s.hits == 5, 1,
                  "render: hits = 5 frames");
    /* el reporte no cambia con perfil (determinismo I3) */
    GPA_Init();
    GDM_Perfil(0);
    char r2[512];
    GT_CheckEqI64(t, GDM_Auto(r2, sizeof r2, &u), GDM_OK, "auto sin perfil");
    GT_CheckEqI64(t, strcmp(r, r2) == 0, 1, "reporte idéntico con/sin perfil");
}

/* ---------------- 5. golden (I3) --------------------------------------- */

static void sesión_golden(char* buf, size_t cap)
{
    size_t u = 0;
    GDM_Init();
    Estado e1, e2, e3;
    GDM_Registrar(&(GDM_Escena){.nombre = "fisica", .frames = 100,
                   .iniciar = esc_iniciar, .avanzar = esc_avanzar,
                   .huella = esc_huella, .ud = &e1});
    GDM_Registrar(&(GDM_Escena){.nombre = "render", .frames = 50,
                   .iniciar = esc_iniciar, .avanzar = esc_avanzar,
                   .huella = esc_huella, .ud = &e2});
    GDM_Registrar(&(GDM_Escena){.nombre = "audio", .frames = 10,
                   .iniciar = esc_iniciar, .avanzar = esc_avanzar,
                   .huella = esc_huella, .ud = &e3});
    GDM_Auto(buf, cap, &u);
    GDM_Shot("fisica", 40, buf + u, cap - u, &u);
    GDM_Shot("audio", 0, buf + u, cap - u, &u);
}

static void sección_golden(GTTester* t)
{
    char a[1024], b[1024];
    sesión_golden(a, sizeof a);
    sesión_golden(b, sizeof b);
    GT_CheckEqU64(t, GT_Hash(a, strlen(a)), GT_Hash(b, strlen(b)),
                  "sesión idéntica en 2 corridas");
    GT_Golden(t, "tests/golden/gdemo_f0_sesion.golden", a, strlen(a));
}

/* ---------------- 6. cap del buffer (I7) ------------------------------- */

static void sección_cap(GTTester* t)
{
    GDM_Init();
    Estado e1;
    GDM_Registrar(&(GDM_Escena){.nombre = "fisica", .frames = 10,
                   .iniciar = esc_iniciar, .avanzar = esc_avanzar,
                   .huella = esc_huella, .ud = &e1});
    char chico[24]; size_t uchico = 0;
    GT_CheckEqI64(t, GDM_Auto(chico, sizeof chico, &uchico), GDM_OK,
                  "buffer chico: corrida OK");
    GT_CheckEqI64(t, uchico <= sizeof chico - 1, 1,
                  "usados <= cap-1 (truncado honesto)");
    char grande[512]; size_t ugrande = 0;
    GT_CheckEqI64(t, GDM_Auto(grande, sizeof grande, &ugrande), GDM_OK,
                  "buffer ok");
    GT_CheckEqI64(t, ugrande > uchico, 1, "el completo es más largo");
    GT_CheckEqI64(t, strncmp(grande, chico, uchico) == 0, 1,
                  "el truncado es prefijo del completo");
}

/* ---------------- 7. presupuestos -------------------------------------- */

static Estado g_e1, g_e2, g_e3;

static void auto_3x1000(void)
{
    char buf[512]; size_t u;
    GDM_Auto(buf, sizeof buf, &u);
}

static void shot_100(void)
{
    char buf[128]; size_t u;
    GDM_Shot("fisica", 100, buf, sizeof buf, &u);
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
    GDM_Init();
    GDM_Registrar(&(GDM_Escena){.nombre = "fisica", .frames = 1000,
                   .iniciar = esc_iniciar, .avanzar = esc_avanzar,
                   .huella = esc_huella, .ud = &g_e1});
    GDM_Registrar(&(GDM_Escena){.nombre = "render", .frames = 1000,
                   .iniciar = esc_iniciar, .avanzar = esc_avanzar,
                   .huella = esc_huella, .ud = &g_e2});
    GDM_Registrar(&(GDM_Escena){.nombre = "audio", .frames = 1000,
                   .iniciar = esc_iniciar, .avanzar = esc_avanzar,
                   .huella = esc_huella, .ud = &g_e3});
    GT_Budget(t, "Auto 3 escenas x 1000 frames",
              min_ms(100, auto_3x1000) * ASAN_X, 1.00 * ASAN_X);
    GT_Budget(t, "Shot 100 frames", min_ms(100, shot_100) * ASAN_X,
              0.10 * ASAN_X);
}

/* ---------------- 8. fuzz 20k (escenas LCG espejo) --------------------- */

typedef struct {
    uint32_t estado;
    uint32_t avances;
    uint32_t semilla;
} FzEst;

static void fz_iniciar(void* ud)
{
    FzEst* e = ud;
    e->estado = e->semilla;
    e->avances = 0;
}

static void fz_avanzar(uint32_t frame, void* ud)
{
    FzEst* e = ud;
    e->estado = e->estado * 22695477u + 1u + frame;
    ++e->avances;
}

static uint32_t fz_huella(void* ud)
{
    FzEst* e = ud;
    return e->estado ^ (e->avances * 668265263u);
}

static int fz_fn(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)ud;
    GDM_Init();
    uint32_t nesc = 1u + (a % 3u);
    uint32_t huella_espejo[3];
    uint32_t frames_espejo[3];
    char nombres[3][8];
    FzEst est[3];

    for (uint32_t i = 0; i < nesc; ++i) {
        uint32_t r = caso * 2654435761u + b * 97u + i * 31u;
        snprintf(nombres[i], sizeof nombres[i], "f%u", (unsigned)i);
        est[i].semilla = r;
        frames_espejo[i] = 1u + ((r >> 8) % 50u);
        GDM_Escena e;
        memset(&e, 0, sizeof e);
        e.nombre = nombres[i];
        e.frames = frames_espejo[i];
        e.iniciar = fz_iniciar;
        e.avanzar = fz_avanzar;
        e.huella = fz_huella;
        e.ud = &est[i];
        if (GDM_Registrar(&e) != GDM_OK) return 1;
        /* espejo: mismo cálculo que el módulo hará */
        fz_iniciar(&est[i]);
        for (uint32_t f = 0; f < frames_espejo[i]; ++f)
            fz_avanzar(f, &est[i]);
        huella_espejo[i] = fz_huella(&est[i]);
    }

    char buf[1024]; size_t u = 0;
    if (GDM_Auto(buf, sizeof buf, &u) != GDM_OK) return 1;

    /* espejo del reporte */
    char espejo[1024];
    size_t m = (size_t)snprintf(espejo, sizeof espejo,
                                "DEMO auto: %u escenas\n", (unsigned)nesc);
    for (uint32_t i = 0; i < nesc; ++i)
        m += (size_t)snprintf(espejo + m, sizeof espejo - m,
                              "%s frames=%u huella=%08x\n",
                              nombres[i], (unsigned)frames_espejo[i],
                              huella_espejo[i]);
    return strcmp(buf, espejo) == 0 ? 0 : 1;
}

static void sección_fuzz(GTTester* t)
{
    GT_Fuzz(t, "fuzz 20k escenas LCG espejo", 0x47444D4Fu, 20000, fz_fn, 0);
}

/* ---------------- main -------------------------------------------------- */

int main(void)
{
    GTTester* t = GT_New("gdemo F2#10");

    sección_args(t);
    sección_ciclo(t);
    sección_techos(t);
    sección_perfil(t);
    sección_golden(t);
    sección_cap(t);
    sección_presupuestos(t);
    sección_fuzz(t);

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
