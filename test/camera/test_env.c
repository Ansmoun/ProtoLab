// test_env.c — oráculo v0.3.0 (R4): niebla lineal, cielo, tonemap, órbita.
// Determinista, sin raylib, sin allocations.
#include "../../modules/camera/src/rlc.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

static int checks, fails;
#define CHECK(cond) do { checks++; if (!(cond)) { fails++; \
    printf("FALLO %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)
#define FEQ(a,b) (fabs((double)(a)-(double)(b)) < 1e-4)

int main(void)
{
    RLC_Init();

    // ---- defaults exactos ----
    const RLC_Env *d = RLC_GetEnv();
    CHECK(d != NULL);
    CHECK(FEQ(d->fogNear, 10.0f) && FEQ(d->fogFar, 100.0f));
    CHECK(FEQ(d->fogColor[0], 0.6f) && FEQ(d->fogColor[3], 1.0f));
    CHECK(FEQ(d->skyTop[2], 0.85f) && FEQ(d->skyBottom[1], 0.90f));
    CHECK(d->tonemap == 0 && FEQ(d->exposure, 1.0f));
    CHECK(FEQ(RLC_FogFactor(0.0f), 0.0f));   // d < near
    CHECK(FEQ(RLC_FogFactor(55.0f), 0.5f));  // (55-10)/(100-10)

    // ---- fog factor exacto con near=10 / far=50 ----
    RLC_Env e = *d;
    e.fogNear = 10.0f; e.fogFar = 50.0f;
    RLC_SetEnv(&e);
    CHECK(FEQ(RLC_FogFactor(0.0f), 0.0f));
    CHECK(FEQ(RLC_FogFactor(10.0f), 0.0f));
    CHECK(FEQ(RLC_FogFactor(30.0f), 0.5f));
    CHECK(FEQ(RLC_FogFactor(50.0f), 1.0f));
    CHECK(FEQ(RLC_FogFactor(1000.0f), 1.0f));
    // near>=far => niebla apagada
    RLC_Env off = e; off.fogNear = 50.0f; off.fogFar = 10.0f;
    RLC_SetEnv(&off);
    CHECK(RLC_FogFactor(30.0f) == 0.0f);
    RLC_SetEnv(&e);

    // ---- fog color lerp exacto ----
    const float black[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    float out[4];
    RLC_FogColor(black, 0.0f, out);   // f=0 -> color original
    CHECK(FEQ(out[0], 0.0f) && FEQ(out[3], 1.0f));
    RLC_FogColor(black, 30.0f, out);  // f=0.5 -> mitad hacia fogColor 0.6
    CHECK(FEQ(out[0], 0.3f) && FEQ(out[1], 0.3f) && FEQ(out[2], 0.3f));
    RLC_FogColor(black, 50.0f, out);  // f=1 -> fogColor pleno
    CHECK(FEQ(out[0], 0.6f) && FEQ(out[3], 1.0f));

    // ---- sky: cenit / horizonte / medio ----
    const float up[3]    = { 0.0f,  1.0f, 0.0f };
    const float down[3]  = { 0.0f, -1.0f, 0.0f };
    const float horiz[3] = { 1.0f,  0.0f, 0.0f };
    RLC_SkyColor(up, out);
    CHECK(FEQ(out[0], d->skyTop[0]) && FEQ(out[2], d->skyTop[2]) && FEQ(out[3], 1.0f));
    RLC_SkyColor(down, out);
    CHECK(FEQ(out[0], d->skyBottom[0]) && FEQ(out[1], d->skyBottom[1]));
    RLC_SkyColor(horiz, out);
    CHECK(FEQ(out[0], 0.5f * (d->skyTop[0] + d->skyBottom[0])));
    CHECK(FEQ(out[2], 0.5f * (d->skyTop[2] + d->skyBottom[2])));

    // ---- tonemap ----
    const float uno[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    RLC_Env t = e;
    t.tonemap = 0; RLC_SetEnv(&t);
    RLC_ToneColor(uno, out);
    CHECK(FEQ(out[0], 1.0f) && FEQ(out[3], 1.0f));            // none: identidad
    t.tonemap = 1; RLC_SetEnv(&t);
    RLC_ToneColor(uno, out);
    CHECK(FEQ(out[0], 0.5f));                                  // reinhard 1 -> 0.5
    RLC_ToneColor(uno, out); // reutilizable
    const float dos[4] = { 2.0f, 2.0f, 2.0f, 1.0f };
    RLC_ToneColor(dos, out);
    CHECK(FEQ(out[0], 0.666667f));                             // 2/3
    t.tonemap = 2; RLC_SetEnv(&t);
    RLC_ToneColor(uno, out);
    CHECK(FEQ(out[0], 2.54f / 3.16f));                         // aces aprox 0.8038
    CHECK(FEQ(out[3], 1.0f));                                  // alpha intacto
    // exposure: c*2 -> reinhard(2)=2/3
    t.tonemap = 1; t.exposure = 2.0f; RLC_SetEnv(&t);
    RLC_ToneColor(uno, out);
    CHECK(FEQ(out[0], 0.666667f));
    // clamps: tonemap fuera de rango -> 2, exposure <=0 -> 1
    t.tonemap = 7; t.exposure = -1.0f; RLC_SetEnv(&t);
    CHECK(RLC_GetEnv()->tonemap == 2 && FEQ(RLC_GetEnv()->exposure, 1.0f));

    // ---- órbita: posiciones exactas ----
    RLC_SetEnv(NULL);   // reset a defectos
    RLC_Orbit o = { { 10.0f, 2.0f, 3.0f }, 5.0f, 0.0f, 0.0f, 60.0f };
    int id = RLC_SetOrbitShot("orb", &o);
    CHECK(id >= 0 && RLC_ActiveShot() == id);
    RLC_Tick(0.016f);
    float pos[3], tgt[3], fov;
    RLC_Get3D(pos, tgt, &fov);
    CHECK(FEQ(pos[0], 15.0f) && FEQ(pos[1], 2.0f) && FEQ(pos[2], 3.0f)); // az=0 -> +X
    CHECK(FEQ(tgt[0], 10.0f) && FEQ(tgt[1], 2.0f) && FEQ(tgt[2], 3.0f));
    CHECK(FEQ(fov, 60.0f));
    // az=90 -> +Z ; elevacion 90 se acota a 89
    RLC_Orbit o2 = { { 0, 0, 0 }, 5.0f, 90.0f, 90.0f, 60.0f };
    id = RLC_SetOrbitShot("orb", &o2);   // reutiliza la toma por nombre
    CHECK(id >= 0);
    RLC_Tick(0.016f);
    RLC_Get3D(pos, tgt, &fov);
    CHECK(FEQ(pos[0], 0.0f) && FEQ(pos[1], 5.0f * sinf(89.0f * 3.14159265f / 180.0f)));
    CHECK(FEQ(pos[2], 5.0f * cosf(89.0f * 3.14159265f / 180.0f)));
    // az=0, el=-90 acotado a -89
    RLC_Orbit o3 = { { 0, 0, 0 }, 5.0f, 0.0f, -90.0f, 60.0f };
    RLC_SetOrbitShot("orb", &o3);
    RLC_Tick(0.016f);
    RLC_Get3D(pos, tgt, &fov);
    CHECK(FEQ(pos[0], 5.0f * cosf(-89.0f * 3.14159265f / 180.0f)));
    CHECK(FEQ(pos[1], 5.0f * sinf(-89.0f * 3.14159265f / 180.0f)));
    // args malos -> -1, sin tocar la toma activa
    RLC_Orbit bad = o; bad.radius = 0.0f;
    CHECK(RLC_SetOrbitShot("bad", &bad) == -1);
    CHECK(RLC_SetOrbitShot("bad2", NULL) == -1);

    // ---- determinismo x2: mismas entradas -> salida byte a byte ----
    float posA[3], posB[3], tgtA[3], tgtB[3], fovA, fovB;
    RLC_SetOrbitShot("det", &o);
    RLC_Tick(0.016f);
    RLC_Get3D(posA, tgtA, &fovA);
    RLC_SetOrbitShot("det", &o);
    RLC_Tick(0.016f);
    RLC_Get3D(posB, tgtB, &fovB);
    CHECK(memcmp(posA, posB, sizeof posA) == 0);
    CHECK(memcmp(tgtA, tgtB, sizeof tgtA) == 0);
    CHECK(memcmp(&fovA, &fovB, sizeof fovA) == 0);

    printf("%d/%d checks en verde\n", checks - fails, checks);
    return fails ? 1 : 0;
}
