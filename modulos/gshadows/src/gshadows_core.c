#include "gshadows.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct GSHContext {
    GSHConfig cfg;
    GSHVec3 right;
    GSHVec3 up;
    GSHVec3 forward;
    uint32_t *map;
    GSHStats stats;
    int built;
    float scaleX;
    float scaleY;
    float invDepth;
    uint32_t biasQ;
} GSHContext;

static uint32_t g_maps[GSH_MAX_CASCADES][GSH_MAX_MAP * GSH_MAX_MAP];
static GSHTriangle g_triangles[GSH_MAX_TRIANGLES];
static uint32_t g_count;
static uint32_t g_cascadeCount;
static GSHContext g_ctx[GSH_MAX_CASCADES];
static int g_inited;

static GSHVec3 vec_norm(GSHVec3 v)
{
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    GSHVec3 out = {0.0f, 0.0f, 0.0f};
    if (len > 1e-8f) {
        out.x = v.x / len;
        out.y = v.y / len;
        out.z = v.z / len;
    }
    return out;
}

static GSHVec3 vec_cross(GSHVec3 a, GSHVec3 b)
{
    GSHVec3 out;
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
    return out;
}

static float vec_dot(GSHVec3 a, GSHVec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static uint32_t depth_q(float d)
{
    if (d <= 0.0f) return 0;
    if (d >= 1.0f) return 0xFFFFFFFFu;
    if (d >= 0.99999994f) return 0xFFFFFF00u;
    return (uint32_t)(d * 4294967295.0f);
}

static float depth_float(uint32_t q)
{
    return (float)((double)q / 4294967295.0);
}

static void compute_basis(GSHContext *ctx)
{
    GSHVec3 helper;
    ctx->forward = vec_norm(ctx->cfg.direction);
    if (fabsf(ctx->forward.y) < 0.99f) {
        helper.x = 0.0f;
        helper.y = 1.0f;
        helper.z = 0.0f;
    } else {
        helper.x = 1.0f;
        helper.y = 0.0f;
        helper.z = 0.0f;
    }
    ctx->right = vec_norm(vec_cross(helper, ctx->forward));
    ctx->up = vec_cross(ctx->forward, ctx->right);
}

static void compute_params(GSHContext *ctx)
{
    compute_basis(ctx);
    ctx->scaleX = (float)(ctx->cfg.size - 1) / (ctx->cfg.right - ctx->cfg.left);
    ctx->scaleY = (float)(ctx->cfg.size - 1) / (ctx->cfg.top - ctx->cfg.bottom);
    ctx->invDepth = 1.0f / (ctx->cfg.far - ctx->cfg.near);
    ctx->biasQ = depth_q(ctx->cfg.bias);
}

static void set_default_config(GSHContext *ctx)
{
    ctx->cfg.size = GSH_MAX_MAP;
    ctx->cfg.direction.x = 0.0f;
    ctx->cfg.direction.y = 0.0f;
    ctx->cfg.direction.z = 1.0f;
    ctx->cfg.left = -1.0f;
    ctx->cfg.right = 1.0f;
    ctx->cfg.bottom = -1.0f;
    ctx->cfg.top = 1.0f;
    ctx->cfg.near = 0.0f;
    ctx->cfg.far = 10.0f;
    ctx->cfg.bias = 0.001f;
    compute_params(ctx);
}

static GSHVec3 light_coords(const GSHContext *ctx, GSHVec3 v)
{
    GSHVec3 out;
    out.x = vec_dot(v, ctx->right);
    out.y = vec_dot(v, ctx->up);
    out.z = vec_dot(v, ctx->forward);
    return out;
}

static float screen_x(const GSHContext *ctx, float x)
{
    return (x - ctx->cfg.left) * ctx->scaleX;
}

static float screen_y(const GSHContext *ctx, float y)
{
    return (y - ctx->cfg.bottom) * ctx->scaleY;
}

int GSH_Init(void)
{
    uint32_t i;
    memset(g_triangles, 0, sizeof g_triangles);
    memset(g_ctx, 0, sizeof g_ctx);
    g_count = 0;
    g_cascadeCount = 1;
    for (i = 0; i < GSH_MAX_CASCADES; i++) {
        g_ctx[i].map = g_maps[i];
        set_default_config(&g_ctx[i]);
    }
    g_inited = 1;
    return GSH_OK;
}

void GSH_Shutdown(void)
{
    uint32_t i;
    g_count = 0;
    g_cascadeCount = 1;
    g_inited = 0;
    for (i = 0; i < GSH_MAX_CASCADES; i++) {
        g_ctx[i].built = 0;
        memset(&g_ctx[i].stats, 0, sizeof g_ctx[i].stats);
    }
}

int GSH_SetCascadeCount(uint32_t count)
{
    uint32_t i;
    if (!g_inited) return GSH_ERR_STATE;
    if (count == 0 || count > GSH_MAX_CASCADES) return GSH_ERR_INVALID;
    if (count > g_cascadeCount) {
        for (i = g_cascadeCount; i < count; i++) {
            g_ctx[i].cfg = g_ctx[0].cfg;
            compute_params(&g_ctx[i]);
            g_ctx[i].built = 0;
            memset(&g_ctx[i].stats, 0, sizeof g_ctx[i].stats);
            g_ctx[i].stats.trianglesRegistered = g_count;
        }
    }
    g_cascadeCount = count;
    return GSH_OK;
}

int GSH_ConfigCascade(uint32_t index, const GSHConfig *cfg)
{
    GSHVec3 forward;
    GSHContext *ctx;
    if (!g_inited) return GSH_ERR_STATE;
    if (index >= g_cascadeCount || !cfg) return GSH_ERR_INVALID;
    if (cfg->size == 0 || cfg->size > GSH_MAX_MAP ||
        cfg->left >= cfg->right || cfg->bottom >= cfg->top ||
        cfg->near < 0.0f || cfg->near >= cfg->far ||
        cfg->bias < 0.0f || cfg->bias >= 1.0f) {
        return GSH_ERR_INVALID;
    }
    forward = vec_norm(cfg->direction);
    if (forward.x == 0.0f && forward.y == 0.0f && forward.z == 0.0f) {
        return GSH_ERR_INVALID;
    }
    ctx = &g_ctx[index];
    ctx->cfg = *cfg;
    compute_params(ctx);
    ctx->built = 0;
    return GSH_OK;
}

int GSH_Config(const GSHConfig *cfg)
{
    return GSH_ConfigCascade(0, cfg);
}

int GSH_SetTriangles(const GSHTriangle *triangles, uint32_t count)
{
    uint32_t i;
    if (!g_inited) return GSH_ERR_STATE;
    if (count > GSH_MAX_TRIANGLES) return GSH_ERR_FULL;
    if (count > 0 && !triangles) return GSH_ERR_INVALID;
    if (count > 0) memcpy(g_triangles, triangles, count * sizeof *triangles);
    g_count = count;
    for (i = 0; i < g_cascadeCount; i++) {
        g_ctx[i].stats.trianglesRegistered = count;
        g_ctx[i].built = 0;
    }
    return GSH_OK;
}

static int build_cascade(uint32_t index)
{
    GSHContext *ctx = &g_ctx[index];
    GSHConfig *cfg = &ctx->cfg;
    GSHStats *stats = &ctx->stats;
    uint32_t i;
    size_t bytes;
    bytes = (size_t)cfg->size * cfg->size * sizeof ctx->map[0];
    memset(ctx->map, 0xFF, bytes);
    stats->trianglesBuilt = 0;
    stats->clipped = 0;
    stats->degenerate = 0;
    stats->pixelsTested = 0;
    stats->pixelsWritten = 0;
    stats->builds++;
    for (i = 0; i < g_count; i++) {
        GSHVec3 p[3];
        float sx[3];
        float sy[3];
        float depth[3];
        float denom;
        float minx;
        float maxx;
        float miny;
        float maxy;
        int x0;
        int x1;
        int y0;
        int y1;
        int x;
        int y;
        int k;
        int clipped = 0;
        for (k = 0; k < 3; k++) {
            p[k] = light_coords(ctx, g_triangles[i].v[k]);
            if (p[k].z < cfg->near || p[k].z > cfg->far) clipped = 1;
        }
        if (clipped) {
            stats->clipped++;
            continue;
        }
        for (k = 0; k < 3; k++) {
            sx[k] = screen_x(ctx, p[k].x);
            sy[k] = screen_y(ctx, p[k].y);
            depth[k] = (p[k].z - cfg->near) * ctx->invDepth;
        }
        denom = (sy[1] - sy[2]) * (sx[0] - sx[2]) +
                (sx[2] - sx[1]) * (sy[0] - sy[2]);
        if (fabsf(denom) < 1e-8f) {
            stats->degenerate++;
            continue;
        }
        stats->trianglesBuilt++;
        minx = sx[0];
        maxx = sx[0];
        miny = sy[0];
        maxy = sy[0];
        for (k = 1; k < 3; k++) {
            if (sx[k] < minx) minx = sx[k];
            if (sx[k] > maxx) maxx = sx[k];
            if (sy[k] < miny) miny = sy[k];
            if (sy[k] > maxy) maxy = sy[k];
        }
        x0 = (int)floorf(minx);
        x1 = (int)ceilf(maxx);
        y0 = (int)floorf(miny);
        y1 = (int)ceilf(maxy);
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 >= (int)cfg->size) x1 = (int)cfg->size - 1;
        if (y1 >= (int)cfg->size) y1 = (int)cfg->size - 1;
        for (y = y0; y <= y1; y++) {
            for (x = x0; x <= x1; x++) {
                float l0 = ((sy[1] - sy[2]) * ((float)x - sx[2]) +
                            (sx[2] - sx[1]) * ((float)y - sy[2])) / denom;
                float l1 = ((sy[2] - sy[0]) * ((float)x - sx[2]) +
                            (sx[0] - sx[2]) * ((float)y - sy[2])) / denom;
                float l2 = 1.0f - l0 - l1;
                if (l0 >= -1e-6f && l1 >= -1e-6f && l2 >= -1e-6f) {
                    float d = l0 * depth[0] + l1 * depth[1] + l2 * depth[2];
                    uint32_t q = depth_q(d);
                    size_t idx = (size_t)y * cfg->size + (size_t)x;
                    stats->pixelsTested++;
                    if (q < ctx->map[idx]) {
                        ctx->map[idx] = q;
                        stats->pixelsWritten++;
                    }
                }
            }
        }
    }
    ctx->built = 1;
    return GSH_OK;
}

int GSH_BuildCascade(uint32_t index)
{
    if (!g_inited) return GSH_ERR_STATE;
    if (index >= g_cascadeCount) return GSH_ERR_INVALID;
    return build_cascade(index);
}

int GSH_Build(void)
{
    return GSH_BuildCascade(0);
}

int GSH_BuildAll(void)
{
    uint32_t i;
    if (!g_inited) return GSH_ERR_STATE;
    for (i = 0; i < g_cascadeCount; i++) {
        int rc = build_cascade(i);
        if (rc != GSH_OK) return rc;
    }
    return GSH_OK;
}

static int test_context(GSHContext *ctx, float x, float y, float z)
{
    GSHVec3 p;
    GSHVec3 world;
    float sx;
    float sy;
    uint32_t ix;
    uint32_t iy;
    uint32_t d;
    uint32_t current;
    world.x = x;
    world.y = y;
    world.z = z;
    if (!ctx->built) return -1;
    p = light_coords(ctx, world);
    if (p.x < ctx->cfg.left || p.x > ctx->cfg.right ||
        p.y < ctx->cfg.bottom || p.y > ctx->cfg.top ||
        p.z < ctx->cfg.near || p.z > ctx->cfg.far) {
        return -1;
    }
    sx = screen_x(ctx, p.x);
    sy = screen_y(ctx, p.y);
    ix = (uint32_t)(sx + 0.5f);
    iy = (uint32_t)(sy + 0.5f);
    if (ix >= ctx->cfg.size) ix = ctx->cfg.size - 1;
    if (iy >= ctx->cfg.size) iy = ctx->cfg.size - 1;
    d = depth_q((p.z - ctx->cfg.near) * ctx->invDepth);
    current = ctx->map[(size_t)iy * ctx->cfg.size + ix];
    if (current != 0xFFFFFFFFu && d > current && (d - current) > ctx->biasQ) return 0;
    return 1;
}

int GSH_TestCascade(uint32_t index, float x, float y, float z)
{
    if (!g_inited || index >= g_cascadeCount) return -1;
    return test_context(&g_ctx[index], x, y, z);
}

int GSH_Test(float x, float y, float z)
{
    if (!g_inited) return -1;
    return test_context(&g_ctx[0], x, y, z);
}

float GSH_DepthAtCascade(uint32_t index, uint32_t x, uint32_t y)
{
    GSHContext *ctx;
    if (!g_inited || index >= g_cascadeCount) return -1.0f;
    ctx = &g_ctx[index];
    if (!ctx->built || x >= ctx->cfg.size || y >= ctx->cfg.size) return -1.0f;
    return depth_float(ctx->map[(size_t)y * ctx->cfg.size + x]);
}

float GSH_DepthAt(uint32_t x, uint32_t y)
{
    return GSH_DepthAtCascade(0, x, y);
}

int GSH_DumpCascade(uint32_t index, char *buf, int cap)
{
    GSHContext *ctx;
    size_t used = 0;
    uint32_t x;
    uint32_t y;
    if (!g_inited || index >= g_cascadeCount) return 0;
    ctx = &g_ctx[index];
    if (!ctx->built || !buf || cap <= 0) return 0;
    buf[0] = '\0';
    for (y = 0; y < ctx->cfg.size; y++) {
        for (x = 0; x < ctx->cfg.size; x++) {
            char line[64];
            int n = snprintf(line, sizeof line, "%u,%u,%08X\n",
                             (unsigned)x, (unsigned)y,
                             (unsigned)ctx->map[(size_t)y * ctx->cfg.size + x]);
            if (n < 0 || (size_t)n >= sizeof line) break;
            if (used + (size_t)n >= (size_t)cap) {
                buf[used] = '\0';
                return (int)used;
            }
            memcpy(buf + used, line, (size_t)n + 1);
            used += (size_t)n;
        }
    }
    buf[used] = '\0';
    return (int)used;
}

int GSH_Dump(char *buf, int cap)
{
    return GSH_DumpCascade(0, buf, cap);
}

const GSHStats *GSH_StatsCascade(uint32_t index)
{
    if (!g_inited || index >= g_cascadeCount) return NULL;
    return &g_ctx[index].stats;
}

const GSHStats *GSH_Stats(void)
{
    return GSH_StatsCascade(0);
}
