/* test_bridge_r3.c — oraculo puente: Procedural (9) -> Representacion 3D (7).
 * Solo API pública: RLPG_Fbm2Field alimenta RLR3_TerrainFromHeight.
 * Contrato: misma semilla => misma malla, bit a bit. */
#define _POSIX_C_SOURCE 199309L
#include "../../modules/procedural/src/rlpg.h"
#include "../../modules/representa3d/src/rlr3.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <time.h>

#define W 33
#define H 33

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-52s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-52s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

int main(void) {
    printf("== Puente Procedural -> Representacion 3D (solo API publica) ==\n");

    float f1[W * H], f2[W * H], f3[W * H];
    RLPG_Fbm2Field(2026u, 0.0f, 0.0f, 0.08f, 4, 0.5f, f1, W, H);
    RLPG_Fbm2Field(2026u, 0.0f, 0.0f, 0.08f, 4, 0.5f, f2, W, H);
    RLPG_Fbm2Field(777u,  0.0f, 0.0f, 0.08f, 4, 0.5f, f3, W, H);

    CHECK(memcmp(f1, f2, sizeof(f1)) == 0,
          "Fbm2Field: misma semilla = campo identico", "");
    CHECK(memcmp(f1, f3, sizeof(f1)) != 0,
          "Fbm2Field: otra semilla = campo distinto", "");

    RLR3_TerrainCfg cfg = { .heightScale = 8.0f, .gridStep = 1.0f, .step = 1 };
    RLR3_Init(1u);
    int m1 = RLR3_TerrainFromHeight(f1, W, H, &cfg);
    CHECK(m1 >= 0, "campo fBm aceptado como terreno", "meshId=%d", m1);

    int gw = 0, gh = 0, vn = 0;
    RLR3_MeshGrid(m1, &gw, &gh);
    const float *v1 = RLR3_MeshVerts(m1, &vn);
    CHECK(gw == W && gh == H, "rejilla efectiva = campo", "%dx%d", gw, gh);
    CHECK(v1 && vn == W * H, "vertCount = w*h", "%d", vn);

    int k = (H / 2) * gw + (W / 2);
    int si = W / 2, sj = H / 2;
    CHECK(fabsf(v1[k * 3 + 0] - si * cfg.gridStep) < 1e-4f,
          "vert.x = columna * gridStep", "");
    CHECK(fabsf(v1[k * 3 + 1] - f1[sj * W + si] * cfg.heightScale) < 1e-5f,
          "vert.y = altura fBm * heightScale", "");
    CHECK(fabsf(v1[k * 3 + 2] - sj * cfg.gridStep) < 1e-4f,
          "vert.z = fila * gridStep", "");

    const float *n1 = RLR3_MeshNormals(m1);
    int normOk = n1 != 0;
    for (int i = 0; normOk && i < vn; i++) {
        float x = n1[i * 3], y = n1[i * 3 + 1], z = n1[i * 3 + 2];
        if (!isfinite(x) || !isfinite(y) || !isfinite(z)) { normOk = 0; break; }
        if (x * x + y * y + z * z < 1e-6f) { normOk = 0; break; }
    }
    CHECK(normOk, "normales finitas y no nulas", "");

    float sv1[W * H * 3], sn1[W * H * 3];
    memcpy(sv1, v1, sizeof(sv1));
    memcpy(sn1, n1, sizeof(sn1));
    RLR3_Shutdown();

    RLR3_Init(1u);
    int m2 = RLR3_TerrainFromHeight(f1, W, H, &cfg);
    const float *v2 = RLR3_MeshVerts(m2, &vn);
    const float *n2 = RLR3_MeshNormals(m2);
    CHECK(v2 && memcmp(sv1, v2, sizeof(sv1)) == 0,
          "pipeline determinista: misma semilla = malla bit a bit", "");
    CHECK(n2 && memcmp(sn1, n2, sizeof(sn1)) == 0,
          "normales deterministas", "");

    float sv3[W * H * 3];
    int m3 = RLR3_TerrainFromHeight(f3, W, H, &cfg);
    const float *v3 = RLR3_MeshVerts(m3, &vn);
    if (v3) memcpy(sv3, v3, sizeof(sv3));
    RLR3_Shutdown();
    CHECK(m3 >= 0 && memcmp(sv3, sv1, sizeof(sv3)) != 0,
          "otra semilla = terreno distinto", "");

    /* presupuesto: campo 64x64 + terreno 64x64 en un frame */
    float big[64 * 64];
    double t0 = now_ms();
    RLPG_Fbm2Field(9u, 0.0f, 0.0f, 0.06f, 5, 0.5f, big, 64, 64);
    RLR3_Init(2u);
    RLR3_TerrainCfg bc = { .heightScale = 6.0f, .gridStep = 1.0f, .step = 1 };
    int mb = RLR3_TerrainFromHeight(big, 64, 64, &bc);
    double t1 = now_ms();
    RLR3_Shutdown();
    CHECK(mb >= 0, "puente 64x64 construido", "");
    CHECK((t1 - t0) < 1.0, "presupuesto: fBm 64x64 + terreno < 1 ms",
          "%.4f ms", t1 - t0);

    /* ---------- puente 2: mazo -> ruta 3D sobre el campo ---------- */
    {
        RLPG_DungeonCfg dc = { 48, 48, 8, 3, 3, 6, 6, 40 };
        RLPG_Dungeon d1, d2;
        int r1 = RLPG_DungeonGen(505u, &dc, &d1);
        int r2 = RLPG_DungeonGen(505u, &dc, &d2);
        CHECK(r1 > 0 && r1 == r2, "mazo: mismas salas con misma semilla",
              "%d", r1);
        CHECK(memcmp(d1.grid, d2.grid, sizeof(d1.grid)) == 0 &&
              d1.roomCount == d2.roomCount,
              "mazo: determinista (grid memcmp=0)", "");
        CHECK(RLPG_DungeonConnected(&d1), "mazo: todas las salas conectadas",
              "");

        float field[64 * 64];
        RLPG_Fbm2Field(505u, 0.0f, 0.0f, 0.09f, 4, 0.5f, field, 64, 64);

        float wp[RLPG_MAX_ROOMS * 3];
        for (int i = 0; i < d1.roomCount; i++) {
            int cx = d1.rooms[i].x + d1.rooms[i].w / 2;
            int cy = d1.rooms[i].y + d1.rooms[i].h / 2;
            if (cx > 63) cx = 63;
            if (cy > 63) cy = 63;
            wp[i * 3 + 0] = (float)cx;
            wp[i * 3 + 1] = field[cy * 64 + cx] * 8.0f;
            wp[i * 3 + 2] = (float)cy;
        }

        RLR3_Init(3u);
        int route = RLR3_AddRoute(wp, d1.roomCount, 256);
        CHECK(route >= 0, "ruta: centros de sala aceptados como waypoints",
              "id=%d", route);
        int rn = 0;
        const float *rp = RLR3_RoutePts(route, &rn);
        CHECK(rp && rn == 256, "ruta remuestreada a 256 puntos", "%d", rn);
        int finite = rp != 0;
        for (int i = 0; finite && i < rn * 3; i++)
            if (!isfinite(rp[i])) { finite = 0; break; }
        CHECK(finite, "puntos de ruta finitos", "");
        if (rp) {
            CHECK(fabsf(rp[0] - wp[0]) < 1e-3f &&
                  fabsf(rp[2] - wp[2]) < 1e-3f,
                  "ruta pasa por el primer waypoint", "");
            CHECK(fabsf(rp[(rn - 1) * 3] - wp[(d1.roomCount - 1) * 3]) < 1e-3f &&
                  fabsf(rp[(rn - 1) * 3 + 2] -
                        wp[(d1.roomCount - 1) * 3 + 2]) < 1e-3f,
                  "ruta pasa por el último waypoint", "");
        }
        float srp[256 * 3];
        if (rp) memcpy(srp, rp, sizeof(srp));
        RLR3_Shutdown();

        RLR3_Init(3u);
        int route2 = RLR3_AddRoute(wp, d1.roomCount, 256);
        int rn2 = 0;
        const float *rp2 = RLR3_RoutePts(route2, &rn2);
        CHECK(route2 == route && rn2 == rn && rp2 &&
              memcmp(srp, rp2, sizeof(srp)) == 0,
              "ruta determinista bit a bit", "");
        RLR3_Shutdown();
    }

    printf("== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
