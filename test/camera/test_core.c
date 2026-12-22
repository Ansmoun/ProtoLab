// test_core.c — oraculo de Camara (3): determinista, sin raylib.
#define _POSIX_C_SOURCE 199309L
#include "../../modulos/camera/src/rlc.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <time.h>

static int checks, fails;
#define CHECK(cond) do { checks++; if (!(cond)) { fails++; \
    printf("FALLO %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)
#define FEQ(a,b) (fabs((double)(a)-(double)(b)) < 1e-4)

static double now_ms(void)
{
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

int main(void)
{
    // ---- v0.4.1: transformada valida ANTES del primer Tick ----
    {
        RLC_Init();
        float pa[3] = {1, 2, 3}, ta[3] = {4, 5, 6};
        int s = RLC_AddShot3D("pre", pa, ta, 55.0f);
        RLC_Go(s, 0);                       // sin Tick
        float fp[3], ft[3], fov;
        RLC_Get3D(fp, ft, &fov);
        CHECK(FEQ(fp[0], 1.0f) && FEQ(fp[1], 2.0f) && FEQ(fp[2], 3.0f));
        CHECK(FEQ(ft[0], 4.0f) && FEQ(ft[1], 5.0f) && FEQ(ft[2], 6.0f));
        CHECK(FEQ(fov, 55.0f));

        // blend: antes del primer Tick se ve la toma PREVIA (arranque del blend)
        float pb[3] = {10, 20, 30}, tb[3] = {0, 0, 0};
        int s2 = RLC_AddShot3D("post", pb, tb, 70.0f);
        RLC_Go(s2, 1.0f);                   // sin Tick
        RLC_Get3D(fp, ft, &fov);
        CHECK(FEQ(fp[0], 1.0f) && FEQ(fov, 55.0f));   // = previa
        RLC_Tick(1.0f);                     // y el blend termina igual que antes
        RLC_Get3D(fp, ft, &fov);
        CHECK(FEQ(fp[0], 10.0f) && FEQ(fov, 70.0f));

        // orbit: SetOrbitShot consulta sin Tick tambien publica
        RLC_Init();
        RLC_Orbit o = {0};
        o.target[0] = 0; o.target[1] = 0; o.target[2] = 0;
        o.radius = 10.0f; o.azimuthDeg = 0.0f; o.elevationDeg = 0.0f;
        o.fov = 60.0f;
        int orb = RLC_SetOrbitShot("orb", &o);
        CHECK(orb >= 0);
        RLC_Get3D(fp, ft, &fov);            // sin Tick
        CHECK(FEQ(fp[0], 10.0f) && FEQ(fp[1], 0.0f));
        CHECK(FEQ(ft[0], 0.0f) && FEQ(fov, 60.0f));
    }

    // ---- corte seco y blend con smoothstep exacto ----
    RLC_Init();
    int wide  = RLC_AddShot2D("wide",  0.0f, 0.0f, 1.0f, 0.0f);
    int close = RLC_AddShot2D("close", 100.0f, 50.0f, 2.0f, 10.0f);
    CHECK(wide == 0 && close == 1);
    RLC_Go(wide, 0); CHECK(RLC_ActiveShot() == 0);
    RLC_Tick(0.016f);
    float x, y, z, r;
    RLC_Get2D(&x, &y, &z, &r);
    CHECK(FEQ(x, 0.0f) && FEQ(y, 0.0f) && FEQ(z, 1.0f) && FEQ(r, 0.0f));

    RLC_Go(close, 0); CHECK(RLC_ActiveShot() == 1);
    RLC_Tick(0.016f);
    RLC_Get2D(&x, &y, &z, &r);
    CHECK(FEQ(x, 100.0f) && FEQ(y, 50.0f) && FEQ(z, 2.0f) && FEQ(r, 10.0f));

    // blend 1 s de wide->close: a t=0.5 smoothstep=0.5 => punto medio exacto
    RLC_Go(wide, 1.0f);
    CHECK(RLC_ActiveShot() == 0);
    RLC_Tick(0.5f);
    RLC_Get2D(&x, &y, &z, &r);
    CHECK(FEQ(x, 50.0f) && FEQ(y, 25.0f) && FEQ(z, 1.5f) && FEQ(r, 5.0f));
    RLC_Tick(0.5f);                       // blend terminado: llegamos a wide
    RLC_Get2D(&x, &y, &z, &r);
    CHECK(FEQ(x, 0.0f) && FEQ(z, 1.0f) && FEQ(y, 0.0f) && FEQ(r, 0.0f));
    RLC_Tick(0.016f);                      // ya no cambia
    RLC_Get2D(&x, &y, &z, &r);
    CHECK(FEQ(x, 0.0f) && FEQ(z, 1.0f));

    // blend 3D con fov
    RLC_Init();
    float p0[3] = {0, 0, 10}, t0[3] = {0, 0, 0};
    float p1[3] = {10, 0, 20}, t1[3] = {5, 1, 0};
    int a3 = RLC_AddShot3D("a", p0, t0, 60.0f);
    int b3 = RLC_AddShot3D("b", p1, t1, 90.0f);
    CHECK(a3 == 0 && b3 == 1);
    RLC_Go(a3, 0); RLC_Tick(0.016f);       // corte inicial (primer Go tras Init)
    RLC_Go(b3, 1.0f); RLC_Tick(0.5f);
    float fp[3], ft[3], fov;
    RLC_Get3D(fp, ft, &fov);
    CHECK(FEQ(fp[0], 5.0f) && FEQ(fp[1], 0.0f) && FEQ(fp[2], 15.0f));
    CHECK(FEQ(ft[0], 2.5f) && FEQ(ft[1], 0.5f) && FEQ(fov, 75.0f));

    // trauma^2: medio trauma => 1/4 del offset maximo
    RLC_Init();
    RLC_AddShot2D("s", 0, 0, 1, 0); RLC_Go(0, 0);
    RLC_SetShake(1.0f, 10.0f, 2.0f);       // offset max 10, decae 1/s
    RLC_Trauma(0.5f);
    CHECK(FEQ(RLC_TraumaLevel(), 0.5f));
    RLC_Tick(0.0f);                         // amp = 10 * 0.25 = 2.5 max
    RLC_Get2D(&x, &y, &z, &r);
    CHECK(fabs(x) <= 2.5f + 1e-3 && fabs(y) <= 2.5f + 1e-3);
    for (int i = 0; i < 100 && RLC_TraumaLevel() > 0.0f; i++) RLC_Tick(0.01f);
    CHECK(FEQ(RLC_TraumaLevel(), 0.0f));    // decae a cero
    RLC_Tick(0.016f);
    RLC_Get2D(&x, &y, &z, &r);
    CHECK(FEQ(x, 0.0f) && FEQ(r, 0.0f));    // sin residuo

    // handheld on/off
    RLC_Init();
    int h = RLC_AddShot2D("h", 0, 0, 1, 0); RLC_Go(h, 0);
    RLC_Handheld(h, 1);
    RLC_Tick(0.1f); RLC_Get2D(&x, &y, &z, &r);
    CHECK(fabs(x) > 0.0f || fabs(y) > 0.0f || fabs(r) > 0.0f);
    float hx = x;
    RLC_Handheld(h, 0);
    RLC_Tick(0.1f); RLC_Get2D(&x, &y, &z, &r);
    CHECK(FEQ(x, 0.0f) && FEQ(y, 0.0f) && FEQ(r, 0.0f));
    (void)hx;

    // determinismo: misma secuencia => misma salida bit a bit
    float out1[4], out2[4];
    for (int run = 0; run < 2; run++) {
        RLC_Init();
        RLC_AddShot2D("d", 3.0f, 4.0f, 1.5f, 0.0f);
        RLC_Go(0, 0);
        RLC_SetShake(1.0f, 10.0f, 2.0f);
        RLC_Handheld(0, 1);
        RLC_Trauma(1.0f);
        for (int f = 0; f < 60; f++) RLC_Tick(1.0f / 60.0f);
        RLC_Get2D(&out1[0], &out1[1], &out1[2], &out1[3]);
        if (run == 1) {
            memcpy(out2, out1, sizeof out1);
        }
    }
    CHECK(FEQ(out1[0], out2[0]) && FEQ(out1[1], out2[1]) &&
          FEQ(out1[2], out2[2]) && FEQ(out1[3], out2[3]));

    // limites: tomas llenas, id invalido, shot no presente
    RLC_Init();
    for (int i = 0; i < RLC_MAX_SHOTS; i++)
        CHECK(RLC_AddShot2D("f", 0, 0, 1, 0) == i);
    CHECK(RLC_AddShot2D("x", 0, 0, 1, 0) == -1);
    RLC_MoveShot(-1, 0, 0, 0);              // no revienta
    RLC_MoveShot(999, 0, 0, 0);
    RLC_SetHandheld(-1, 1, 1);
    CHECK(RLC_ActiveShot() == -1);
    RLC_Tick(0.016f);                        // sin toma activa: no revienta

    // presupuesto de coste: <= 0.01 ms por tick con 16 tomas activas
    RLC_Init();
    for (int i = 0; i < 16; i++) {
        RLC_AddShot2D("c", (float)i, 0, 1, 0);
        RLC_SetHandheld(i, 1.0f, 2.0f);
    }
    RLC_Go(15, 0);
    RLC_Trauma(1.0f);
    const int N = 10000;
    double tstart = now_ms();
    for (int i = 0; i < N; i++) RLC_Tick(1.0f / 60.0f);
    double per = (now_ms() - tstart) / N;
    printf("coste Tick: %.6f ms (contrato <= 0.01)\n", per);
    CHECK(per <= 0.01);

    printf("\n%d/%d checks en verde\n", checks - fails, checks);
    return fails ? 1 : 0;
}
