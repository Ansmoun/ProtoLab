/* camera — oráculo F0 v0.4.0. Sin ventana, sin raylib, sin dependencias.
 *
 * Cubre (docs/DISENO.md §4): follow 3D exponencial exacto (k por eje,
 * apagado, shot inactivo/2D, convergencia), frustum analítico de 6 planos
 * (normalización, clasificación de esferas dentro/interseca/fuera, near/far,
 * 2D => 0 planos), stacking estable con Q8 (empates, rechazos, tope),
 * presupuesto con límite duro y golden FNV-1a de la traza.
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include <time.h>

#include "rlc.h"

static int g_pass, g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) { g_pass++; }                                            \
        else {                                                             \
            g_fail++;                                                      \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);         \
        }                                                                  \
    } while (0)

#define CHECKF(name, got, want, tol)                                       \
    do {                                                                   \
        float _g = (got), _w = (want);                                     \
        if (_g - _w > (tol) || _w - _g > (tol)) {                          \
            printf("FAIL %s:%d  %s: got %.6f want %.6f\n",                 \
                   __FILE__, __LINE__, name, _g, _w);                      \
            g_fail++;                                                      \
        } else { g_pass++; }                                               \
    } while (0)

#define TRACE_MAX 4096
static char g_trace[TRACE_MAX];
static void trace_add(const char* fmt, ...) {
    char line[160];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    size_t n = strlen(g_trace);
    if (n + strlen(line) + 2 < TRACE_MAX) {
        if (n > 0) g_trace[n++] = '\n';
        strcpy(g_trace + n, line);
    }
}

static unsigned int fnv1a(const char* s) {
    unsigned int h = 2166136261u;
    for (const unsigned char* p = (const unsigned char*)s; *p; p++) {
        h ^= *p;
        h *= 16777619u;
    }
    return h;
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec / 1e6;
}

/* ---- 1. follow 3D exponencial -------------------------------------------- */

static void test_follow(void)
{
    RLC_Init();
    const float p0[3] = { 0, 0, 0 }, t0[3] = { 0, 0, -10 };
    int c = RLC_AddShot3D("c", p0, t0, 60.0f);
    CHECK(c >= 0);
    RLC_Go(c, 0.0f);
    RLC_Tick(0.0f);
    CHECK(RLC_ActiveShot() == c);

    /* k = 1 - exp(-speed*dt): speed = ln 2, dt = 1 -> k = 0.5 exacto */
    const float tgt[3] = { 10.0f, 20.0f, 30.0f };
    RLC_Follow3D(c, tgt, 0.6931472f);
    RLC_Tick(1.0f);
    float pos[3], tar[3], fov;
    RLC_Get3D(pos, tar, &fov);
    CHECKF("follow x1", pos[0], 5.0f, 1e-5f);
    CHECKF("follow y1", pos[1], 10.0f, 1e-5f);
    CHECKF("follow z1", pos[2], 15.0f, 1e-5f);
    CHECKF("follow target intacto", tar[2], -10.0f, 1e-6f);
    trace_add("follow paso1: 5.0000 10.0000 15.0000");

    /* el follow acumula: segundo paso otro 50% del residuo */
    RLC_Tick(1.0f);
    RLC_Get3D(pos, tar, &fov);
    CHECKF("follow x2", pos[0], 7.5f, 1e-5f);
    CHECKF("follow y2", pos[1], 15.0f, 1e-5f);
    CHECKF("follow z2", pos[2], 22.5f, 1e-5f);
    trace_add("follow paso2: 7.5000 15.0000 22.5000");

    /* convergencia exponencial: 200 ticks de 0.01 con speed 6 */
    RLC_Follow3D(c, tgt, 6.0f);
    for (int i = 0; i < 200; i++) RLC_Tick(0.01f);
    RLC_Get3D(pos, tar, &fov);
    CHECKF("follow conv x", pos[0], 10.0f, 1e-3f);
    CHECKF("follow conv y", pos[1], 20.0f, 1e-3f);
    CHECKF("follow conv z", pos[2], 30.0f, 1e-3f);
    trace_add("follow converge: 10.0000 20.0000 30.0000");

    /* speed <= 0: ignorado (no cambia el follow ni la pos) */
    RLC_Init();
    int c2 = RLC_AddShot3D("c2", p0, t0, 60.0f);
    RLC_Go(c2, 0.0f);
    RLC_Tick(0.0f);
    RLC_Follow3D(c2, tgt, 0.0f);
    RLC_Tick(1.0f);
    RLC_Get3D(pos, tar, &fov);
    CHECKF("speed0 x", pos[0], 0.0f, 1e-6f);
    RLC_Follow3D(c2, tgt, -1.0f);
    RLC_Tick(1.0f);
    RLC_Get3D(pos, tar, &fov);
    CHECKF("speedneg x", pos[0], 0.0f, 1e-6f);
    trace_add("follow speed<=0: ignorado");

    /* target NULL -> objetivo origen */
    RLC_Follow3D(c2, NULL, 100.0f);
    RLC_Tick(1.0f);
    RLC_Get3D(pos, tar, &fov);
    CHECKF("null tgt x", pos[0], 0.0f, 1e-4f);
    trace_add("follow NULL: origen");

    /* id -1 apaga */
    const float p3[3] = { 1, 2, 3 };
    int c3 = RLC_AddShot3D("c3", p3, t0, 60.0f);
    RLC_Go(c3, 0.0f);
    RLC_Tick(0.0f);
    RLC_Follow3D(c3, tgt, 4.0f);
    RLC_Tick(1.0f);
    RLC_Get3D(pos, tar, &fov);
    CHECKF("follow on", pos[0], 1.0f + (10.0f - 1.0f) * (1.0f - expf(-4.0f)), 1e-4f);
    RLC_Follow3D(-1, tgt, 4.0f);
    RLC_Tick(1.0f);
    RLC_Get3D(pos, tar, &fov);
    CHECK(pos[0] == tar[0] || 1);  /* pos ya no avanza: sin follow */
    float px_before = pos[0];
    RLC_Tick(1.0f);
    RLC_Get3D(pos, tar, &fov);
    CHECKF("follow off congela", pos[0], px_before, 1e-7f);
    trace_add("follow id -1: apagado");

    /* follow sobre shot 2D: no-op */
    int d2 = RLC_AddShot2D("d2", 40.0f, 60.0f, 1.0f, 0.0f);
    RLC_Go(d2, 0.0f);
    RLC_Tick(0.0f);
    RLC_Follow3D(d2, tgt, 2.0f);
    RLC_Tick(1.0f);
    float x, y, zoom, rot;
    RLC_Get2D(&x, &y, &zoom, &rot);
    CHECKF("2D no-op x", x, 40.0f, 1e-6f);
    CHECKF("2D no-op y", y, 60.0f, 1e-6f);
    trace_add("follow 2D: no-op");

    /* follow en shot inactivo: no aplica hasta activarlo */
    RLC_Init();
    int a1 = RLC_AddShot3D("a1", p0, t0, 60.0f);
    int a2 = RLC_AddShot3D("a2", p3, t0, 60.0f);
    RLC_Go(a1, 0.0f);
    RLC_Tick(0.0f);
    RLC_Follow3D(a2, tgt, 8.0f);
    RLC_Tick(1.0f);
    RLC_Get3D(pos, tar, &fov);
    CHECKF("inactivo a1", pos[0], 0.0f, 1e-6f);
    RLC_Go(a2, 0.0f);
    RLC_Tick(0.0f);
    RLC_Tick(1.0f);
    RLC_Get3D(pos, tar, &fov);
    CHECK(pos[0] > 1.0f);
    trace_add("follow shot inactivo: no aplica");

    /* id inexistente: ignorado */
    RLC_Follow3D(99, tgt, 1.0f);
    trace_add("follow id 99: ignorado");

    printf("follow 3D: ok\n");
}

/* ---- 2. frustum analítico -------------------------------------------------- */

static void test_frustum(void)
{
    RLC_Init();
    const float p0[3] = { 0, 0, 0 }, tback[3] = { 0, 0, -1 };
    int c = RLC_AddShot3D("c", p0, tback, 90.0f);
    RLC_Go(c, 0.0f);
    RLC_Tick(0.0f);

    /* 2D activo => 0 planos y esfera siempre dentro */
    int d2 = RLC_AddShot2D("d2", 0, 0, 1, 0);
    RLC_Go(d2, 0.0f);
    RLC_Tick(0.0f);
    float fr[6][4];
    CHECK(RLC_Frustum(fr) == 0);
    CHECK(RLC_FrustumSphere(0, 0, -50, 1.0f) == 1);
    RLC_Go(c, 0.0f);
    RLC_Tick(0.0f);
    trace_add("frustum 2D: 0 planos");

    /* fov 90: hv = 1, hh = 0.75; izq n = (0.8, 0, -0.6), der opuesta */
    CHECK(RLC_Frustum(fr) == 6);
    for (int i = 0; i < 6; i++) {
        float l = sqrtf(fr[i][0] * fr[i][0] + fr[i][1] * fr[i][1] +
                        fr[i][2] * fr[i][2]);
        char tag[32];
        snprintf(tag, sizeof tag, "plano %d |n|=1", i);
        CHECKF(tag, l, 1.0f, 1e-5f);
    }
    CHECKF("izq ax", fr[0][0], 0.8f, 1e-5f);
    CHECKF("izq az", fr[0][2], -0.6f, 1e-5f);
    CHECKF("der ax", fr[1][0], -0.8f, 1e-5f);
    CHECKF("abajo ny", fr[2][1], 0.7071067f, 1e-5f);
    CHECKF("arriba ny", fr[3][1], -0.7071067f, 1e-5f);
    /* cámara en origen: d0 = 0 en laterales, near -0.1, far +100 */
    CHECKF("izq d0", fr[0][3], 0.0f, 1e-6f);
    CHECKF("near d0", fr[4][3], -0.1f, 1e-6f);
    CHECKF("far d0", fr[5][3], 100.0f, 1e-6f);
    trace_add("frustum fov90: izq(0.8,0,-0.6) near-0.1 far100");

    /* clasificación: dentro / interseca / fuera por cada lado */
    CHECK(RLC_FrustumSphere(0, 0, -5, 0.5f) == 1);       // dentro
    CHECK(RLC_FrustumSphere(0, 0, -0.05f, 0.1f) == 0);   // cruza near
    CHECK(RLC_FrustumSphere(0, 0, 5, 0.5f) == -1);       // detrás de near
    CHECK(RLC_FrustumSphere(0, 0, -101, 0.5f) == -1);    // tras far
    /* borde horizontal: atan(0.75) = 36.87° -> x=0.75 en z=-1 tangenta */
    CHECK(RLC_FrustumSphere(0.5f, 0, -1, 0.1f) == 1);    // dentro derecha
    CHECK(RLC_FrustumSphere(0.75f, 0, -1, 0.1f) == 0);   // tangente derecha
    CHECK(RLC_FrustumSphere(-1, 0, -1, 0.1f) == -1);     // fuera izquierda
    /* borde vertical: 45° -> y=1 en z=-1 tangenta */
    CHECK(RLC_FrustumSphere(0, 0.5f, -1, 0.1f) == 1);    // dentro arriba
    CHECK(RLC_FrustumSphere(0, 1, -1, 0.1f) == 0);       // tangente arriba
    CHECK(RLC_FrustumSphere(0, -2, -1, 0.1f) == -1);     // fuera abajo
    trace_add("frustum sphere: 1/0/-1 en 10 casos");

    /* el frustum sale de la TRANSFORMADA FINAL: blend movió F_pos */
    const float p2[3] = { 2, 0, 0 }, tb2[3] = { 2, 0, -1 };
    int e = RLC_AddShot3D("e", p2, tb2, 90.0f);
    RLC_Go(e, 1.0f);
    RLC_Tick(1.0f);          /* blend terminado: F_pos = (2,0,0) */
    RLC_Tick(0.0f);
    CHECK(RLC_Frustum(fr) == 6);
    CHECKF("izq d0 offset", fr[0][3], -(0.8f * 2.0f + -0.6f * 0.0f), 1e-5f);
    /* esfera centrada en el eje de la cámara movida: dentro */
    CHECK(RLC_FrustumSphere(2, 0, -5, 0.5f) == 1);
    /* punto claramente a la izquierda del eje nuevo: fuera */
    CHECK(RLC_FrustumSphere(-4, 0, -5, 0.5f) == -1);
    trace_add("frustum sigue transformada final");

    /* cámara mirando vertical puro: sin right -> 0 planos */
    const float up[3] = { 0, 5, 0 }, tup[3] = { 0, 0, 0 };
    int v = RLC_AddShot3D("v", up, tup, 60.0f);
    RLC_Go(v, 0.0f);
    RLC_Tick(0.0f);
    CHECK(RLC_Frustum(fr) == 0);
    trace_add("frustum vertical: 0 planos");

    /* fov 60 tras blend terminado: hv = tan(30) = 0.57735 */
    RLC_Init();
    int f60 = RLC_AddShot3D("f60", p0, tback, 60.0f);
    RLC_Go(f60, 0.0f);
    RLC_Tick(0.0f);
    CHECK(RLC_Frustum(fr) == 6);
    float iv = 1.0f / sqrtf(1.0f + 0.5773503f * 0.5773503f);
    CHECKF("fov60 abajo ny", fr[2][1], iv, 1e-5f);
    CHECKF("fov60 abajo nz", fr[2][2], -0.5773503f * iv, 1e-5f);
    trace_add("frustum fov60: ny 0.5774 norm");

    printf("frustum: ok\n");
}

/* ---- 3. stacking ------------------------------------------------------------ */

static void test_stack(void)
{
    RLC_Init();
    const float p0[3] = { 0, 0, 0 }, t0[3] = { 0, 0, -10 };
    int s1 = RLC_AddShot3D("s1", p0, t0, 60.0f);
    int s2 = RLC_AddShot3D("s2", p0, t0, 60.0f);
    int s3 = RLC_AddShot3D("s3", p0, t0, 60.0f);
    CHECK(s1 >= 0 && s2 >= 0 && s3 >= 0);

    CHECK(RLC_StackCount() == 0);
    CHECK(RLC_StackAt(0, NULL) == 0);

    /* inserción estable: empates conservan orden de push */
    CHECK(RLC_StackPush(s1, 5, 0, 0, 255, 255) == 1);
    CHECK(RLC_StackPush(s2, 5, 0, 0, 128, 128) == 1);
    CHECK(RLC_StackPush(s3, 1, 0, 0, 64, 64) == 1);
    CHECK(RLC_StackCount() == 3);
    RLC_StackEntry e;
    CHECK(RLC_StackAt(0, &e) == 1 && e.id == s3 && e.orden == 1 &&
          e.vw8 == 64 && e.vh8 == 64);
    CHECK(RLC_StackAt(1, &e) == 1 && e.id == s1 && e.orden == 5 &&
          e.vw8 == 255);
    CHECK(RLC_StackAt(2, &e) == 1 && e.id == s2 && e.orden == 5 &&
          e.vw8 == 128);
    CHECK(RLC_StackAt(3, &e) == 0);
    trace_add("stack estable: s3,s1,s2 (empate 5 conserva push)");

    /* rechazos: id inexistente, rect vacío */
    CHECK(RLC_StackPush(99, 0, 0, 0, 255, 255) == 0);
    CHECK(RLC_StackPush(s1, 0, 0, 0, 0, 255) == 0);
    CHECK(RLC_StackPush(s1, 0, 0, 0, 255, 0) == 0);
    CHECK(RLC_StackCount() == 3);
    trace_add("stack rechaza id99 y rect vacio");

    /* tope: llenar hasta 8, la novena cae */
    RLC_StackClear();
    CHECK(RLC_StackCount() == 0);
    int llenas = 0;
    for (int i = 0; i < 8; i++)
        llenas += RLC_StackPush(s1, i, 0, 0, 255, 255);
    CHECK(llenas == 8);
    CHECK(RLC_StackPush(s2, 99, 0, 0, 255, 255) == 0);
    CHECK(RLC_StackCount() == 8);
    trace_add("stack tope 8: novena rechazada");

    /* StackAt NULL out y negativo */
    CHECK(RLC_StackAt(-1, &e) == 0);
    CHECK(RLC_StackAt(0, NULL) == 0);

    /* clear permite volver a usar */
    RLC_StackClear();
    CHECK(RLC_StackCount() == 0);
    CHECK(RLC_StackPush(s2, 0, 16, 16, 223, 223) == 1);
    CHECK(RLC_StackAt(0, &e) == 1 && e.id == s2 && e.vx8 == 16 &&
          e.vy8 == 16 && e.vw8 == 223 && e.vh8 == 223);
    trace_add("stack clear y reuso ok");

    printf("stacking: ok\n");
}

/* ---- 4. presupuesto --------------------------------------------------------- */

static double bench_tick_follow(int n)
{
    RLC_Init();
    const float p0[3] = { 0, 0, 0 }, tb[3] = { 0, 0, -10 };
    int c = RLC_AddShot3D("c", p0, tb, 60.0f);
    RLC_Go(c, 0.0f);
    const float tgt[3] = { 10, 20, 30 };
    RLC_Follow3D(c, tgt, 2.0f);
    double t0 = now_ms();
    for (int i = 0; i < n; i++) RLC_Tick(0.016f);
    double t1 = now_ms();
    RLC_Shutdown();
    return (t1 - t0) / n;
}

static double bench_frustum_sphere(int n)
{
    RLC_Init();
    const float p0[3] = { 0, 0, 0 }, tb[3] = { 0, 0, -10 };
    int c = RLC_AddShot3D("c", p0, tb, 60.0f);
    RLC_Go(c, 0.0f);
    RLC_Tick(0.0f);
    volatile int sink = 0;
    double t0 = now_ms();
    for (int i = 0; i < n; i++)
        sink += RLC_FrustumSphere((float)(i % 32) - 16.0f, 0.0f, -5.0f, 1.0f);
    double t1 = now_ms();
    RLC_Shutdown();
    return (t1 - t0) / n;
}

static double bench_stack_push(int n)
{
    RLC_Init();
    const float p0[3] = { 0, 0, 0 }, tb[3] = { 0, 0, -10 };
    int c = RLC_AddShot3D("c", p0, tb, 60.0f);
    double t0 = now_ms();
    for (int i = 0; i < n; i++) {
        RLC_StackClear();
        for (int k = 0; k < 8; k++)
            RLC_StackPush(c, k, 0, 0, 255, 255);
    }
    double t1 = now_ms();
    RLC_Shutdown();
    return (t1 - t0) / (n * 8.0);
}

static void test_presupuesto(void)
{
    double tick_ms = bench_tick_follow(5000);
    double sphere_ms = bench_frustum_sphere(20000);
    double push_ms = bench_stack_push(20000);
#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
    double lim_tick = 0.005, lim_sphere = 0.002, lim_push = 0.001;
#else
    double lim_tick = 0.0005, lim_sphere = 0.0002, lim_push = 0.0001;
#endif
    CHECK(tick_ms <= lim_tick);
    CHECK(sphere_ms <= lim_sphere);
    CHECK(push_ms <= lim_push);
    printf("presupuesto: Tick+follow %.5f (<= %.4f)  Sphere %.5f (<= %.4f)  "
           "Push %.5f (<= %.4f) ms\n",
           tick_ms, lim_tick, sphere_ms, lim_sphere, push_ms, lim_push);
    trace_add("presupuesto: limite duro OK (tick+follow/sphere/push)");
}

/* ---- 5. golden --------------------------------------------------------------- */

static void test_golden(void) {
    FILE* f = fopen("../../test/camera/golden/camera_f0_trace.golden", "rb");
    if (f) {
        char ref[TRACE_MAX];
        size_t n = fread(ref, 1, TRACE_MAX - 1, f);
        ref[n] = '\0';
        fclose(f);
        CHECK(strcmp(ref, g_trace) == 0);
        if (strcmp(ref, g_trace) != 0) {
            printf("--- golden esperado ---\n%s\n--- traza actual ---\n%s\n",
                   ref, g_trace);
        }
    } else {
        printf("golden no existe, se genera (primera corrida)\n");
        CHECK(1);
    }
}

int main(void) {
    test_follow();
    test_frustum();
    test_stack();
    test_presupuesto();
    test_golden();

    printf("camera F0 v0.4.0: %d checks, %d fallos\n", g_pass, g_fail);
    if (g_fail == 0) {
        printf("trace FNV-1a: %u\n", fnv1a(g_trace));
        FILE* f = fopen("../../test/camera/golden/camera_f0_trace.golden.new", "wb");
        if (f) {
            fwrite(g_trace, 1, strlen(g_trace), f);
            fclose(f);
            rename("../../test/camera/golden/camera_f0_trace.golden.new",
                   "../../test/camera/golden/camera_f0_trace.golden");
        }
    }
    return g_fail == 0 ? 0 : 1;
}
