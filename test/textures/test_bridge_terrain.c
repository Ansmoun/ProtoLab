/* test_bridge_terrain.c — oracle puente: Procedural (9) -> Representacion
 * 3D (7) -> Texturas (5). Solo API pública. Demuestra el HOOK de decals
 * proyectados sobre geometría (ENGINE.md §5 de Texturas): el terreno fBm
 * se vuelve malla (RLR3), la altura se consulta por la malla pública y el
 * decal se proyecta al XZ del terreno con sus UVs (la GPU del consumidor
 * haria el render; aqui se valida la MATEMÁTICA de la proyeccion). */
#define _POSIX_C_SOURCE 199309L
#include "../../modules/textures/src/rl_tex.h"
#include "../../modules/procedural/src/rlpg.h"
#include "../../modules/repr3d/src/rlr3.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <time.h>

#define W 64
#define H 64

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-52s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-52s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

/* altura en (x,z) del mundo consultando SOLO la malla publica de RLR3
 * (bilineal sobre la rejilla de vertices) */
static float terrain_height_mesh(int meshId, float x, float z) {
    int gw = 0, gh = 0;
    RLR3_MeshGrid(meshId, &gw, &gh);
    const float *v = RLR3_MeshVerts(meshId, 0);
    float gs = v[3] - v[0];               /* paso de rejilla (x1-x0) */
    float fx = x / gs, fz = z / gs;
    if (fx < 0) fx = 0; if (fz < 0) fz = 0;
    if (fx > gw - 1) fx = (float)(gw - 1);
    if (fz > gh - 1) fz = (float)(gh - 1);
    int ix = (int)fx, iz = (int)fz;
    int ix1 = ix + 1 < gw ? ix + 1 : ix;
    int iz1 = iz + 1 < gh ? iz + 1 : iz;
    float tx = fx - ix, tz = fz - iz;
    float h00 = v[(size_t)(iz * gw + ix) * 3 + 1];
    float h10 = v[(size_t)(iz * gw + ix1) * 3 + 1];
    float h01 = v[(size_t)(iz1 * gw + ix) * 3 + 1];
    float h11 = v[(size_t)(iz1 * gw + ix1) * 3 + 1];
    return h00 * (1 - tx) * (1 - tz) + h10 * tx * (1 - tz)
         + h01 * (1 - tx) * tz + h11 * tx * tz;
}

/* proyeccion de un decal al terreno: centro+radio de mundo -> UV del
 * quad (el consumidor dibuja el quad sobre la malla con estas UVs) */
static int terrain_project_decal(int meshId, float wx, float wz,
                                 float ww, float wh, RL_TEX_Decal *out) {
    int gw = 0, gh = 0;
    if (RLR3_MeshGrid(meshId, &gw, &gh) != 0) return -1;
    const float *v = RLR3_MeshVerts(meshId, 0);
    float gs = v[3] - v[0];
    float extX = (gw - 1) * gs, extZ = (gh - 1) * gs;
    if (wx < 0 || wz < 0 || wx > extX || wz > extZ) return -1;
    out->u = wx / extX;
    out->v = wz / extZ;
    out->w = ww / extX;
    out->h = wh / extZ;
    return 0;
}

int main(void) {
    printf("== Puente Terreno (procedural+repr3d) -> Texturas ==\n");

    /* 1. campo fBm -> terreno RLR3 */
    float f[W * H];
    RLPG_Fbm2Field(20261215u, 0.0f, 0.0f, 0.09f, 4, 0.5f, f, W, H);
    RLR3_TerrainCfg tc = { 25.0f, 1.0f, 1 };
    RLR3_Init(1);
    int mesh = RLR3_TerrainFromHeight(f, W, H, &tc);
    CHECK(mesh >= 0, "puente: terreno fBm -> malla RLR3", "mesh=%d", mesh);

    /* 2. la altura por la malla publica coincide con el campo */
    int ok_h = 1;
    for (int k = 0; k < 16 && ok_h; k++) {
        float x = (float)(k * 17 % (W - 1));
        float z = (float)(k * 29 % (H - 1));
        float hm = terrain_height_mesh(mesh, x, z);
        float he = f[(int)z * W + (int)x] * 25.0f;
        if (fabsf(hm - he) > 1e-3f) ok_h = 0;
    }
    CHECK(ok_h, "puente: altura por malla publica = campo fBm (16 muestras)",
          "");

    /* 3. proyeccion del decal: UVs derivadas del XZ del terreno */
    RL_TEX_Init(20261215u);
    uint8_t tex[16 * 16 * 4];
    for (int i = 0; i < 16 * 16; i++) {
        tex[i * 4 + 0] = 220; tex[i * 4 + 1] = 60; tex[i * 4 + 2] = 60;
        tex[i * 4 + 3] = 255;
    }
    int texId = RL_TEX_AddTexture(tex, 16, 16);
    RL_TEX_Decal d = { .texId = texId, .u = 0, .v = 0, .w = 0, .h = 0,
                     .rotDeg = 0, .layer = 1,
                     .blend = RL_TEX_BLEND_ALPHA, .visible = true };
    int pr = terrain_project_decal(mesh, 30.0f, 22.0f, 10.0f, 8.0f, &d);
    CHECK(pr == 0, "puente: proyeccion al XZ del terreno", "");
    CHECK(fabsf(d.u - 30.0f / 63.0f) < 1e-5f &&
          fabsf(d.v - 22.0f / 63.0f) < 1e-5f &&
          fabsf(d.w - 10.0f / 63.0f) < 1e-5f &&
          fabsf(d.h - 8.0f / 63.0f) < 1e-5f,
          "puente: UVs = XZ normalizado (centro y tamano)",
          "u=%.4f v=%.4f w=%.4f h=%.4f", d.u, d.v, d.w, d.h);
    int did = RL_TEX_AddDecal(&d);
    CHECK(did >= 0, "puente: decal proyectado en la bandeja", "id=%d", did);

    /* 4. el decal cae SOBRE el terreno: su altura es la del terreno en
     * su centro (lo que la GPU usaria para pegarlo a la superficie) */
    float hc = terrain_height_mesh(mesh, 30.0f, 22.0f);
    float he = f[22 * W + 30] * 25.0f;
    CHECK(fabsf(hc - he) < 1e-3f,
          "puente: decal pegado a la superficie (altura en su centro)",
          "h=%.3f", hc);

    /* 5. las 4 esquinas proyectadas caen dentro del lienzo y en orden */
    int ok_c = 1;
    float cxs[4] = { 25.0f, 35.0f, 25.0f, 35.0f };
    float czs[4] = { 18.0f, 18.0f, 26.0f, 26.0f };
    RL_TEX_Decal cd;
    for (int k = 0; k < 4 && ok_c; k++) {
        if (terrain_project_decal(mesh, cxs[k], czs[k], 2.0f, 2.0f, &cd) != 0)
            ok_c = 0;
        if (cd.u < 0 || cd.u > 1 || cd.v < 0 || cd.v > 1) ok_c = 0;
        /* esquinas izquierdas a la izquierda del centro, etc. */
        if (k == 0 && !(cd.u < d.u && cd.v < d.v)) ok_c = 0;
        if (k == 3 && !(cd.u > d.u && cd.v > d.v)) ok_c = 0;
    }
    CHECK(ok_c, "puente: 4 esquinas proyectadas coherentes con el centro",
          "");

    /* 6. determinismo: reproyectar todo = bit a bit */
    RL_TEX_Decal d2 = d;
    float us[5], vs[5], ws[5], hs[5];
    RL_TEX_Decal tmp;
    terrain_project_decal(mesh, 30.0f, 22.0f, 10.0f, 8.0f, &tmp);
    us[0] = tmp.u; vs[0] = tmp.v; ws[0] = tmp.w; hs[0] = tmp.h;
    for (int k = 0; k < 4; k++) {
        terrain_project_decal(mesh, cxs[k], czs[k], 2.0f, 2.0f, &tmp);
        us[k + 1] = tmp.u; vs[k + 1] = tmp.v; ws[k + 1] = tmp.w; hs[k + 1] = tmp.h;
    }
    (void)d2;
    int same = 1;
    if (fabsf(us[0] - d.u) > 0 || fabsf(vs[0] - d.v) > 0 ||
        fabsf(ws[0] - d.w) > 0 || fabsf(hs[0] - d.h) > 0) same = 0;
    CHECK(same, "puente: reproyeccion bit a bit", "");

    /* 7. presupuesto: proyeccion completa <= 0.01 ms */
    struct timespec t0, t1;
    double best = 1e9;
    for (int r = 0; r < 100; r++) {
        clock_gettime(CLOCK_MONOTONIC, &t0);
        terrain_project_decal(mesh, 30.0f, 22.0f, 10.0f, 8.0f, &tmp);
        terrain_height_mesh(mesh, 30.0f, 22.0f);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        double ms = ((t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) / 1e6);
        if (ms < best) best = ms;
    }
    CHECK(best <= 0.01, "presupuesto: proyeccion+altura <= 0.01 ms",
          "%.5f ms (min de 100)", best);

    RLR3_Shutdown();
    RL_TEX_Shutdown();

    printf("\n== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
