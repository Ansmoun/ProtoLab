#include "gshadows.h"
#include "gtest.h"

#include <stdio.h>
#include <string.h>

static void budget_check(GTTester *t, const char *name, double measured, double limit)
{
#ifdef __SANITIZE_ADDRESS__
    (void)t;
    printf("GT_ASAN report: %s %.6f ms (limite %.6f)\n", name, measured, limit);
#else
    GT_Budget(t, name, measured, limit);
#endif
}

static GSHConfig small_config(uint32_t size, float bias)
{
    GSHConfig cfg;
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
    cfg.bias = bias;
    return cfg;
}

static GSHTriangle flat_triangle(float z)
{
    GSHTriangle tri;
    tri.v[0].x = -1.0f;
    tri.v[0].y = -1.0f;
    tri.v[0].z = z;
    tri.v[1].x = 1.0f;
    tri.v[1].y = -1.0f;
    tri.v[1].z = z;
    tri.v[2].x = -1.0f;
    tri.v[2].y = 1.0f;
    tri.v[2].z = z;
    return tri;
}

int main(void)
{
    GTTester *t = GT_New("gshadows oraculo");
    GSHConfig cfg;
    GSHTriangle tri;
    const GSHStats *stats;
    char buf[65536];
    char buf2[65536];
    uint64_t h1;

    GT_CheckEqI64(t, GSH_Build(), GSH_ERR_STATE, "build sin init");
    GT_CheckEqI64(t, GSH_Init(), GSH_OK, "init");
    GT_Check(t, GSH_Stats() != NULL, "stats disponibles");
    GT_CheckEqI64(t, (int)GSH_DepthAt(0, 0) == -1.0f, 1, "depth antes de build");
    GT_CheckEqI64(t, GSH_Test(0.0f, 0.0f, 1.0f), -1, "test antes de build");

    cfg = small_config(0, 0.001f);
    GT_CheckEqI64(t, GSH_Config(&cfg), GSH_ERR_INVALID, "size 0 invalida");
    cfg = small_config(GSH_MAX_MAP + 1, 0.001f);
    GT_CheckEqI64(t, GSH_Config(&cfg), GSH_ERR_INVALID, "size sobre max");
    cfg = small_config(16, 0.001f);
    cfg.direction.x = 0.0f;
    cfg.direction.y = 0.0f;
    cfg.direction.z = 0.0f;
    GT_CheckEqI64(t, GSH_Config(&cfg), GSH_ERR_INVALID, "direccion nula");
    cfg = small_config(16, 0.001f);
    cfg.left = 1.0f;
    cfg.right = -1.0f;
    GT_CheckEqI64(t, GSH_Config(&cfg), GSH_ERR_INVALID, "bounds invertidos");
    cfg = small_config(16, 0.001f);
    cfg.near = 10.0f;
    cfg.far = 0.0f;
    GT_CheckEqI64(t, GSH_Config(&cfg), GSH_ERR_INVALID, "near/far invalidos");
    cfg = small_config(16, -0.1f);
    GT_CheckEqI64(t, GSH_Config(&cfg), GSH_ERR_INVALID, "bias negativo");
    GT_CheckEqI64(t, GSH_SetTriangles(NULL, 1), GSH_ERR_INVALID, "triangles NULL");
    GT_CheckEqI64(t, GSH_SetTriangles(NULL, GSH_MAX_TRIANGLES + 1), GSH_ERR_FULL,
                  "demasiados triángulos");

    cfg = small_config(16, 0.001f);
    GT_CheckEqI64(t, GSH_Config(&cfg), GSH_OK, "config valida");
    tri = flat_triangle(2.0f);
    GT_CheckEqI64(t, GSH_SetTriangles(&tri, 1), GSH_OK, "set triangle");
    GT_CheckEqI64(t, GSH_Build(), GSH_OK, "build basico");
    stats = GSH_Stats();
    GT_CheckEqU64(t, stats->trianglesRegistered, 1, "registered=1");
    GT_CheckEqU64(t, stats->trianglesBuilt, 1, "built=1");
    GT_CheckEqU64(t, stats->clipped, 0, "clipped=0");
    GT_CheckEqU64(t, stats->degenerate, 0, "degenerate=0");
    GT_CheckEqU64(t, stats->builds, 1, "builds=1");
    GT_Check(t, stats->pixelsWritten > 0 && stats->pixelsWritten <= stats->pixelsTested,
             "stats de raster coherentes");
    GT_CheckEqI64(t, GSH_Test(-0.5f, -0.5f, 4.0f), 0, "sombra detras del caster");
    GT_CheckEqI64(t, GSH_Test(-0.5f, -0.5f, 2.0f), 1, "sobre el caster es luz");
    GT_CheckEqI64(t, GSH_Test(-0.5f, -0.5f, 0.5f), 1, "delante del caster es luz");
    GT_CheckEqI64(t, GSH_Test(0.5f, 0.5f, 4.0f), 1, "fuera del caster es luz");
    GT_CheckEqI64(t, GSH_Test(2.0f, 0.0f, 4.0f), -1, "fuera del frustum");
    GT_CheckEqF64(t, GSH_DepthAt(4, 4), 0.2, 0.001, "depth exacto en texel");
    GT_Check(t, GSH_DepthAt(99, 99) == -1.0f, "depth coord invalida");

    {
        int n = GSH_Dump(buf, sizeof buf);
        GT_Check(t, n > 0 && (size_t)n == strlen(buf), "dump devuelve strlen");
        GT_GoldenText(t, "tests/golden/mapa_v1.txt", buf);
        h1 = GT_Hash(buf, (size_t)n);
        GT_CheckEqI64(t, GSH_Build(), GSH_OK, "segundo build H2");
        GT_Check(t, GSH_Dump(buf2, sizeof buf2) == n &&
                  GT_Hash(buf2, (size_t)n) == h1,
                  "H2 depth map byte a byte");
        GT_CheckEqU64(t, GSH_Stats()->builds, 2, "builds=2");
    }
    {
        char small[32];
        size_t firstLen = strcspn(buf, "\n") + 1;
        int n = GSH_Dump(small, (int)firstLen + 1);
        GT_Check(t, n == (int)firstLen && strncmp(small, buf, firstLen) == 0 &&
                  small[firstLen] == '\0', "dump cap corta limpio por linea");
        memset(small, 0, sizeof small);
        n = GSH_Dump(small, (int)firstLen);
        GT_Check(t, n == 0 && small[0] == '\0', "dump cap exacto no parcial");
        GT_CheckEqI64(t, GSH_Dump(NULL, 10), 0, "dump NULL = 0");
    }

    cfg = small_config(16, 0.001f);
    GT_CheckEqI64(t, GSH_Config(&cfg), GSH_OK, "config bias bajo");
    tri = flat_triangle(2.0f);
    GT_CheckEqI64(t, GSH_SetTriangles(&tri, 1), GSH_OK, "bias set triangle");
    GT_CheckEqI64(t, GSH_Build(), GSH_OK, "bias build bajo");
    GT_CheckEqI64(t, GSH_Test(-0.5f, -0.5f, 2.02f), 0,
                  "diferencia mayor que bias = sombra");
    cfg.bias = 0.01f;
    GT_CheckEqI64(t, GSH_Config(&cfg), GSH_OK, "config bias alto");
    GT_CheckEqI64(t, GSH_Build(), GSH_OK, "bias build alto");
    GT_CheckEqI64(t, GSH_Test(-0.5f, -0.5f, 2.02f), 1,
                  "diferencia dentro del bias = luz");

    cfg = small_config(16, 0.001f);
    GT_CheckEqI64(t, GSH_Config(&cfg), GSH_OK, "config pendiente");
    tri.v[0].x = -1.0f;
    tri.v[0].y = -1.0f;
    tri.v[0].z = 1.9f;
    tri.v[1].x = 1.0f;
    tri.v[1].y = -1.0f;
    tri.v[1].z = 2.1f;
    tri.v[2].x = -1.0f;
    tri.v[2].y = 1.0f;
    tri.v[2].z = 1.9f;
    GT_CheckEqI64(t, GSH_SetTriangles(&tri, 1), GSH_OK, "pendiente set");
    GT_CheckEqI64(t, GSH_Build(), GSH_OK, "pendiente build");
    GT_CheckEqI64(t, GSH_Test(-0.5f, -0.5f, 1.95f), 1, "pendiente punto A sin acne");
    GT_CheckEqI64(t, GSH_Test(0.0f, -0.5f, 2.0f), 1, "pendiente punto B sin acne");
    GT_CheckEqI64(t, GSH_Test(-0.5f, 0.0f, 1.95f), 1, "pendiente punto C sin acne");
    GT_CheckEqI64(t, GSH_Test(0.0f, 0.0f, 2.0f), 1, "pendiente punto D sin acne");

    tri = flat_triangle(2.0f);
    {
        GSHTriangle rev;
        rev.v[0] = tri.v[0];
        rev.v[1] = tri.v[2];
        rev.v[2] = tri.v[1];
        GT_CheckEqI64(t, GSH_SetTriangles(&rev, 1), GSH_OK, "winding invertido set");
        GT_CheckEqI64(t, GSH_Build(), GSH_OK, "winding invertido build");
        GT_CheckEqI64(t, GSH_Test(-0.5f, -0.5f, 4.0f), 0,
                      "winding invertido conserva sombra");
        GT_CheckEqF64(t, GSH_DepthAt(4, 4), 0.2, 0.0001,
                      "winding invertido conserva depth");
    }

    cfg = small_config(16, 0.001f);
    GT_CheckEqI64(t, GSH_Config(&cfg), GSH_OK, "config degenerate");
    tri.v[0].x = 0.0f;
    tri.v[0].y = 0.0f;
    tri.v[0].z = 2.0f;
    tri.v[1].x = 1.0f;
    tri.v[1].y = 1.0f;
    tri.v[1].z = 2.0f;
    tri.v[2].x = 2.0f;
    tri.v[2].y = 2.0f;
    tri.v[2].z = 2.0f;
    GT_CheckEqI64(t, GSH_SetTriangles(&tri, 1), GSH_OK, "degenerate set");
    GT_CheckEqI64(t, GSH_Build(), GSH_OK, "degenerate build");
    GT_CheckEqU64(t, GSH_Stats()->degenerate, 1, "degenerate contado");
    GT_CheckEqU64(t, GSH_Stats()->trianglesBuilt, 0, "degenerate no built");
    GT_CheckEqI64(t, GSH_Test(0.0f, 0.0f, 4.0f), 1, "degenerate no proyecta sombra");

    tri = flat_triangle(20.0f);
    GT_CheckEqI64(t, GSH_SetTriangles(&tri, 1), GSH_OK, "clipped set");
    GT_CheckEqI64(t, GSH_Build(), GSH_OK, "clipped build");
    GT_CheckEqU64(t, GSH_Stats()->clipped, 1, "clipped contado");
    GT_CheckEqI64(t, GSH_Test(0.0f, 0.0f, 4.0f), 1, "clipped no proyecta sombra");
    GT_CheckEqI64(t, GSH_SetTriangles(NULL, 0), GSH_OK, "limpiar triangles");
    GT_CheckEqI64(t, GSH_Build(), GSH_OK, "build vacio");
    GT_CheckEqU64(t, GSH_Stats()->trianglesRegistered, 0, "registry vacio");
    GT_CheckEqI64(t, GSH_Test(0.0f, 0.0f, 4.0f), 1, "mapa vacio = todo luz");

    GSH_Shutdown();
    GSH_Init();
    GT_CheckEqI64(t, GSH_SetCascadeCount(2), GSH_OK, "activa 2 cascadas");
    cfg = small_config(16, 0.001f);
    GT_CheckEqI64(t, GSH_ConfigCascade(0, &cfg), GSH_OK, "config cascada 0");
    cfg.left = -2.0f;
    cfg.right = 2.0f;
    cfg.bottom = -2.0f;
    cfg.top = 2.0f;
    GT_CheckEqI64(t, GSH_ConfigCascade(1, &cfg), GSH_OK, "config cascada 1");
    tri = flat_triangle(2.0f);
    GT_CheckEqI64(t, GSH_SetTriangles(&tri, 1), GSH_OK, "cascadas set triangles");
    GT_CheckEqI64(t, GSH_BuildAll(), GSH_OK, "build all 2 cascadas");
    GT_CheckEqU64(t, GSH_StatsCascade(0)->builds, 1, "builds cascada 0");
    GT_CheckEqU64(t, GSH_StatsCascade(1)->builds, 1, "builds cascada 1");
    GT_CheckEqU64(t, GSH_StatsCascade(1)->trianglesRegistered, 1,
                  "registered compartida");
    GT_CheckEqI64(t, GSH_TestCascade(0, -0.5f, -0.5f, 4.0f), 0,
                  "sombra cascada 0");
    GT_CheckEqI64(t, GSH_TestCascade(1, -0.5f, -0.5f, 4.0f), 0,
                  "sombra cascada 1");
    GT_Check(t, GSH_DepthAtCascade(1, 4, 4) >= 0.0f &&
              GSH_DepthAtCascade(1, 4, 4) <= 1.0f, "depth cascada 1 valido");
    GT_CheckEqF64(t, GSH_DepthAtCascade(2, 0, 0), -1.0, 0.0001,
                  "depth cascada inactiva");
    GT_Check(t, GSH_StatsCascade(2) == NULL, "stats cascada inactiva NULL");
    {
        int n = GSH_DumpCascade(1, buf, sizeof buf);
        GT_Check(t, n > 0 && (size_t)n == strlen(buf), "dump cascada 1");
        GT_GoldenText(t, "tests/golden/cascada_v1.txt", buf);
        h1 = GT_Hash(buf, (size_t)n);
        GT_CheckEqI64(t, GSH_BuildAll(), GSH_OK, "build all H2");
        GT_Check(t, GSH_DumpCascade(1, buf2, sizeof buf2) == n &&
                  GT_Hash(buf2, (size_t)n) == h1, "H2 cascada byte a byte");
    }
    GT_CheckEqI64(t, GSH_SetCascadeCount(0), GSH_ERR_INVALID, "0 cascadas invalido");
    GT_CheckEqI64(t, GSH_SetCascadeCount(GSH_MAX_CASCADES + 1), GSH_ERR_INVALID,
                  "cascadas sobre max");
    GT_CheckEqI64(t, GSH_SetCascadeCount(3), GSH_OK, "activa 3 cascadas");
    cfg = small_config(16, 0.001f);
    GT_CheckEqI64(t, GSH_ConfigCascade(2, &cfg), GSH_OK, "config cascada 2");
    GT_CheckEqI64(t, GSH_BuildAll(), GSH_OK, "build all 3 cascadas");
    GT_CheckEqU64(t, GSH_StatsCascade(2)->builds, 1, "builds cascada 2");
    GT_CheckEqI64(t, GSH_SetCascadeCount(1), GSH_OK, "reduce a 1 cascada");
    GT_CheckEqI64(t, GSH_TestCascade(1, 0.0f, 0.0f, 4.0f), -1,
                  "cascada desactivada no consulta");

    GSH_Shutdown();
    GSH_Init();
    cfg = small_config(GSH_MAX_MAP, 0.001f);
    GT_CheckEqI64(t, GSH_Config(&cfg), GSH_OK, "config budget");
    {
        GSHTriangle tris[8];
        int i;
        for (i = 0; i < 8; i++) {
            float cx = -0.8f + (float)i * 0.2f;
            float cy = -0.8f;
            tris[i].v[0].x = cx;
            tris[i].v[0].y = cy;
            tris[i].v[0].z = 2.0f;
            tris[i].v[1].x = cx + 0.05f;
            tris[i].v[1].y = cy;
            tris[i].v[1].z = 2.0f;
            tris[i].v[2].x = cx;
            tris[i].v[2].y = cy + 0.05f;
            tris[i].v[2].z = 2.0f;
        }
        GT_CheckEqI64(t, GSH_SetTriangles(tris, 8), GSH_OK, "budget triangles");
        GT_CheckEqI64(t, GSH_Build(), GSH_OK, "budget warmup");
        {
            const int samples = 1000;
            double t0 = GT_NowMs();
            int j;
            for (j = 0; j < samples; j++) GSH_Build();
            budget_check(t, "build 1024x1024 8 tris", (GT_NowMs() - t0) / samples, 2.00);
        }
        {
            const int samples = 1000;
            double t0 = GT_NowMs();
            int j;
            for (j = 0; j < samples; j++) {
                int k;
                for (k = 0; k < 4096; k++) {
                    float x = -1.0f + (float)(k % 64) / 63.0f * 2.0f;
                    float y = -1.0f + (float)(k / 64) / 63.0f * 2.0f;
                    GSH_Test(x, y, 4.0f);
                }
            }
            budget_check(t, "4096 tests", (GT_NowMs() - t0) / samples, 0.05);
        }
    }

    GT_Summary(t);
    {
        int rc = GT_ExitCode(t);
        GT_Free(t);
        return rc;
    }
}
