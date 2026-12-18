#include "gshadows.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static float rand01(uint32_t x)
{
    return (float)(x & 0xFFFFu) / 65535.0f;
}

static uint64_t run_case(uint32_t a, uint32_t b, int *error)
{
    GSHConfig cfg;
    GSHTriangle tris[4];
    float expected[16 * 16];
    uint32_t size = 2 + a % 15;
    uint32_t count = b % 5;
    uint32_t i;
    uint32_t x;
    uint32_t y;
    char dump[8192];
    int n;

    *error = 0;
    GSH_Shutdown();
    GSH_Init();
    cfg.size = size;
    cfg.direction.x = 0.0f;
    cfg.direction.y = 0.0f;
    cfg.direction.z = 1.0f;
    cfg.left = -1.0f;
    cfg.right = 1.0f;
    cfg.bottom = -1.0f;
    cfg.top = 1.0f;
    cfg.near = 0.0f;
    cfg.far = 10.0f;
    cfg.bias = (float)(b % 7) * 0.001f;
    if (GSH_Config(&cfg) != GSH_OK) {
        *error = 1;
        return 0;
    }
    for (i = 0; i < count; i++) {
        int k;
        for (k = 0; k < 3; k++) {
            uint32_t mix = a + (uint32_t)(i * 3 + k) * 0x9E3779B9u;
            tris[i].v[k].x = -1.0f + rand01(mix) * 2.0f;
            tris[i].v[k].y = -1.0f + rand01(mix ^ b) * 2.0f;
            tris[i].v[k].z = 0.5f + rand01(mix ^ (b << 7)) * 4.5f;
        }
    }
    if (GSH_SetTriangles(tris, count) != GSH_OK || GSH_Build() != GSH_OK) {
        *error = 2;
        return 0;
    }
    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            double wx = -1.0 + (double)x / (double)(size - 1) * 2.0;
            double wy = -1.0 + (double)y / (double)(size - 1) * 2.0;
            double best = 1.0;
            for (i = 0; i < count; i++) {
                double x0 = tris[i].v[0].x;
                double y0 = tris[i].v[0].y;
                double x1 = tris[i].v[1].x;
                double y1 = tris[i].v[1].y;
                double x2 = tris[i].v[2].x;
                double y2 = tris[i].v[2].y;
                double denom = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2);
                double l0;
                double l1;
                double l2;
                double z;
                double d;
                if (fabs(denom) < 1e-8) continue;
                l0 = ((y1 - y2) * (wx - x2) + (x2 - x1) * (wy - y2)) / denom;
                l1 = ((y2 - y0) * (wx - x2) + (x0 - x2) * (wy - y2)) / denom;
                l2 = 1.0 - l0 - l1;
                if (l0 < -1e-6 || l1 < -1e-6 || l2 < -1e-6) continue;
                z = l0 * tris[i].v[0].z + l1 * tris[i].v[1].z + l2 * tris[i].v[2].z;
                d = z / 10.0;
                if (d < best) best = d;
            }
            expected[y * size + x] = (float)best;
            if (fabsf(GSH_DepthAt(x, y) - expected[y * size + x]) > 0.002f) {
                *error = 3;
            }
        }
    }
    if (GSH_Stats()->trianglesRegistered != count ||
        GSH_Stats()->trianglesBuilt + GSH_Stats()->clipped +
        GSH_Stats()->degenerate != count ||
        GSH_Stats()->pixelsWritten > GSH_Stats()->pixelsTested) {
        *error = 4;
    }
    n = GSH_Dump(dump, sizeof dump);
    if (n <= 0) *error = 5;
    return GT_Hash(dump, (size_t)n);
}

static int fz_iter(uint32_t caso, uint32_t a, uint32_t b, void *ud)
{
    int e1 = 0;
    int e2 = 0;
    uint64_t h1;
    uint64_t h2;
    (void)caso;
    (void)ud;
    h1 = run_case(a, b, &e1);
    if (e1) return e1;
    h2 = run_case(a, b, &e2);
    if (e2) return e2;
    if (h1 != h2) return 6;
    return 0;
}

int main(void)
{
    GTTester *t = GT_New("gshadows fuzz");
    GT_Fuzz(t, "fuzz 12k", 0x67535848u, 12000, fz_iter, NULL);
    GT_Summary(t);
    {
        int rc = GT_ExitCode(t);
        GT_Free(t);
        return rc;
    }
}
