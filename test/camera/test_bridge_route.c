/* test_bridge_route.c — oraculo puente: Representacion 3D (7) + Procedural (9)
 * -> Camara (3). Solo API pública: la ruta Catmull-Rom de un mazo procedural
 * sobre terreno fBm conduce la toma 3D de la cámara. */
#define _POSIX_C_SOURCE 199309L
#include "../../modulos/camera/src/rlc.h"
#include "../../modulos/procedural/src/rlpg.h"
#include "../../modulos/representa3d/src/rlr3.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

#define W 48
#define H 48
#define NPT 256

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-52s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-52s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

/* construye la ruta procedural -> 3D; devuelve routeId o -1 */
static int build_route(float out[NPT * 3]) {
    RLPG_DungeonCfg dc = { W, H, 8, 3, 3, 6, 6, 40 };
    RLPG_Dungeon d;
    if (RLPG_DungeonGen(909u, &dc, &d) <= 0) return -1;
    float field[64 * 64];
    RLPG_Fbm2Field(909u, 0.0f, 0.0f, 0.09f, 4, 0.5f, field, 64, 64);
    float wp[RLPG_MAX_ROOMS * 3];
    for (int i = 0; i < d.roomCount; i++) {
        int cx = d.rooms[i].x + d.rooms[i].w / 2;
        int cy = d.rooms[i].y + d.rooms[i].h / 2;
        if (cx > 63) cx = 63;
        if (cy > 63) cy = 63;
        wp[i * 3 + 0] = (float)cx;
        wp[i * 3 + 1] = field[cy * 64 + cx] * 8.0f + 2.0f;
        wp[i * 3 + 2] = (float)cy;
    }
    RLR3_Init(7u);
    int route = RLR3_AddRoute(wp, d.roomCount, NPT);
    if (route < 0) { RLR3_Shutdown(); return -1; }
    int n = 0;
    const float *rp = RLR3_RoutePts(route, &n);
    if (!rp || n != NPT) { RLR3_Shutdown(); return -1; }
    memcpy(out, rp, sizeof(float) * NPT * 3);
    RLR3_Shutdown();
    return route;
}

/* vuela la cámara por la ruta; deja la traza final en trace */
static void fly(const float rt[NPT * 3], float trace[NPT * 3]) {
    RLC_Init();
    int shot = RLC_AddShot3D("vuelo", &rt[0], &rt[3 * 4], 60.0f);
    RLC_Go(shot, 0.0f);
    RLC_Handheld(shot, 0);
    float dt = 1.0f / 60.0f;
    for (int i = 0; i < NPT; i++) {
        RLC_MoveShot(shot, rt[i * 3], rt[i * 3 + 1], rt[i * 3 + 2]);
        RLC_Tick(dt);
        RLC_Get3D(&trace[i * 6], &trace[i * 6 + 3], NULL);
    }
    RLC_Shutdown();
}

int main(void) {
    printf("== Puente Ruta 3D (procedural+representa3d) -> Camara ==\n");

    float rt[NPT * 3], rt2[NPT * 3];
    int r1 = build_route(rt);
    CHECK(r1 >= 0, "ruta procedural construida", "id=%d", r1);
    int r2 = build_route(rt2);
    CHECK(r2 == r1 && memcmp(rt, rt2, sizeof(rt)) == 0,
          "ruta determinista entre builds", "");

    float t1[NPT * 6], t2[NPT * 6];
    fly(rt, t1);
    fly(rt, t2);
    CHECK(memcmp(t1, t2, sizeof(t1)) == 0,
          "vuelo determinista: misma ruta = misma traza", "");

    int trackOk = 1;
    for (int i = 0; i < NPT; i++) {
        float dx = t1[i * 6] - rt[i * 3];
        float dy = t1[i * 6 + 1] - rt[i * 3 + 1];
        float dz = t1[i * 6 + 2] - rt[i * 3 + 2];
        if (sqrtf(dx * dx + dy * dy + dz * dz) > 1e-4f) { trackOk = 0; break; }
    }
    CHECK(trackOk, "la cámara sigue la ruta punto a punto (<1e-4)", "");

    CHECK(fabsf(t1[0] - rt[0]) < 1e-4f && fabsf(t1[2] - rt[2]) < 1e-4f,
          "arranque en el primer waypoint", "");
    CHECK(fabsf(t1[(NPT - 1) * 6] - rt[(NPT - 1) * 3]) < 1e-4f,
          "aterriza en el último waypoint", "");

    /* trauma: decae monotónico mientras la cámara vuela */
    RLC_Init();
    int shot = RLC_AddShot3D("shk", &rt[0], &rt[3 * 4], 60.0f);
    RLC_Go(shot, 0.0f);
    RLC_Trauma(0.8f);
    RLC_SetShake(2.0f, 20.0f, 5.0f);
    float prev = RLC_TraumaLevel();
    int decayOk = prev > 0.0f;
    for (int i = 0; i < 60 && decayOk; i++) {
        RLC_Tick(1.0f / 60.0f);
        float now = RLC_TraumaLevel();
        if (now > prev + 1e-6f) { decayOk = 0; }
        prev = now;
    }
    CHECK(decayOk && prev == 0.0f, "trauma decae monotónico hasta 0",
          "fin=%.4f", prev);
    RLC_Shutdown();

    printf("== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
