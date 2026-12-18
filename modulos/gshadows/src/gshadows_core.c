#include "gshadows.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static uint32_t g_map[GSH_MAX_MAP * GSH_MAX_MAP];
static GSHTriangle g_triangles[GSH_MAX_TRIANGLES];
static uint32_t g_count;
static GSHConfig g_cfg;
static GSHVec3 g_right;
static GSHVec3 g_up;
static GSHVec3 g_forward;
static GSHStats g_stats;
static int g_inited;
static int g_built;
static float g_scaleX;
static float g_scaleY;
static float g_invDepth;
static uint32_t g_biasQ;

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

static void compute_basis(void)
{
    GSHVec3 helper;
    g_forward = vec_norm(g_cfg.direction);
    if (fabsf(g_forward.y) < 0.99f) {
        helper.x = 0.0f;
        helper.y = 1.0f;
        helper.z = 0.0f;
    } else {
        helper.x = 1.0f;
        helper.y = 0.0f;
        helper.z = 0.0f;
    }
    g_right = vec_norm(vec_cross(helper, g_forward));
    g_up = vec_cross(g_forward, g_right);
}

static GSHVec3 light_coords(GSHVec3 v)
{
    GSHVec3 out;
    out.x = vec_dot(v, g_right);
    out.y = vec_dot(v, g_up);
    out.z = vec_dot(v, g_forward);
    return out;
}

static float screen_x(float x)
{
    return (x - g_cfg.left) * g_scaleX;
}

static float screen_y(float y)
{
    return (y - g_cfg.bottom) * g_scaleY;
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

int GSH_Init(void)
{
    memset(g_triangles, 0, sizeof g_triangles);
    memset(&g_stats, 0, sizeof g_stats);
    g_count = 0;
    g_built = 0;
    g_cfg.size = GSH_MAX_MAP;
    g_cfg.direction.x = 0.0f;
    g_cfg.direction.y = 0.0f;
    g_cfg.direction.z = 1.0f;
    g_cfg.left = -1.0f;
    g_cfg.right = 1.0f;
    g_cfg.bottom = -1.0f;
    g_cfg.top = 1.0f;
    g_cfg.near = 0.0f;
    g_cfg.far = 10.0f;
    g_cfg.bias = 0.001f;
    compute_basis();
    g_scaleX = (float)(g_cfg.size - 1) / (g_cfg.right - g_cfg.left);
    g_scaleY = (float)(g_cfg.size - 1) / (g_cfg.top - g_cfg.bottom);
    g_invDepth = 1.0f / (g_cfg.far - g_cfg.near);
    g_biasQ = depth_q(g_cfg.bias);
    g_inited = 1;
    return GSH_OK;
}

void GSH_Shutdown(void)
{
    g_count = 0;
    g_built = 0;
    g_inited = 0;
    memset(&g_stats, 0, sizeof g_stats);
}

int GSH_Config(const GSHConfig *cfg)
{
    GSHVec3 forward;
    if (!g_inited) return GSH_ERR_STATE;
    if (!cfg) return GSH_ERR_INVALID;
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
    g_cfg = *cfg;
    compute_basis();
    g_scaleX = (float)(g_cfg.size - 1) / (g_cfg.right - g_cfg.left);
    g_scaleY = (float)(g_cfg.size - 1) / (g_cfg.top - g_cfg.bottom);
    g_invDepth = 1.0f / (g_cfg.far - g_cfg.near);
    g_biasQ = depth_q(g_cfg.bias);
    g_built = 0;
    return GSH_OK;
}

int GSH_SetTriangles(const GSHTriangle *triangles, uint32_t count)
{
    if (!g_inited) return GSH_ERR_STATE;
    if (count > GSH_MAX_TRIANGLES) return GSH_ERR_FULL;
    if (count > 0 && !triangles) return GSH_ERR_INVALID;
    if (count > 0) memcpy(g_triangles, triangles, count * sizeof *triangles);
    g_count = count;
    g_stats.trianglesRegistered = count;
    g_built = 0;
    return GSH_OK;
}

int GSH_Build(void)
{
    uint32_t i;
    size_t bytes;
    if (!g_inited) return GSH_ERR_STATE;
    bytes = (size_t)g_cfg.size * g_cfg.size * sizeof g_map[0];
    memset(g_map, 0xFF, bytes);
    g_stats.trianglesBuilt = 0;
    g_stats.clipped = 0;
    g_stats.degenerate = 0;
    g_stats.pixelsTested = 0;
    g_stats.pixelsWritten = 0;
    g_stats.builds++;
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
            p[k] = light_coords(g_triangles[i].v[k]);
            if (p[k].z < g_cfg.near || p[k].z > g_cfg.far) clipped = 1;
        }
        if (clipped) {
            g_stats.clipped++;
            continue;
        }
        for (k = 0; k < 3; k++) {
            sx[k] = screen_x(p[k].x);
            sy[k] = screen_y(p[k].y);
            depth[k] = (p[k].z - g_cfg.near) * g_invDepth;
        }
        denom = (sy[1] - sy[2]) * (sx[0] - sx[2]) +
                (sx[2] - sx[1]) * (sy[0] - sy[2]);
        if (fabsf(denom) < 1e-8f) {
            g_stats.degenerate++;
            continue;
        }
        g_stats.trianglesBuilt++;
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
        if (x1 >= (int)g_cfg.size) x1 = (int)g_cfg.size - 1;
        if (y1 >= (int)g_cfg.size) y1 = (int)g_cfg.size - 1;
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
                    size_t idx = (size_t)y * g_cfg.size + (size_t)x;
                    g_stats.pixelsTested++;
                    if (q < g_map[idx]) {
                        g_map[idx] = q;
                        g_stats.pixelsWritten++;
                    }
                }
            }
        }
    }
    g_built = 1;
    return GSH_OK;
}

int GSH_Test(float x, float y, float z)
{
    GSHVec3 p;
    GSHVec3 world;
    float sx;
    float sy;
    uint32_t ix;
    uint32_t iy;
    uint32_t d;
    uint32_t current;
    uint32_t bias;
    world.x = x;
    world.y = y;
    world.z = z;
    if (!g_inited || !g_built) return -1;
    p = light_coords(world);
    if (p.x < g_cfg.left || p.x > g_cfg.right ||
        p.y < g_cfg.bottom || p.y > g_cfg.top ||
        p.z < g_cfg.near || p.z > g_cfg.far) {
        return -1;
    }
    sx = screen_x(p.x);
    sy = screen_y(p.y);
    ix = (uint32_t)(sx + 0.5f);
    iy = (uint32_t)(sy + 0.5f);
    if (ix >= g_cfg.size) ix = g_cfg.size - 1;
    if (iy >= g_cfg.size) iy = g_cfg.size - 1;
    d = depth_q((p.z - g_cfg.near) * g_invDepth);
    current = g_map[(size_t)iy * g_cfg.size + ix];
    bias = g_biasQ;
    if (current != 0xFFFFFFFFu && d > current && (d - current) > bias) return 0;
    return 1;
}

float GSH_DepthAt(uint32_t x, uint32_t y)
{
    if (!g_inited || !g_built || x >= g_cfg.size || y >= g_cfg.size) return -1.0f;
    return depth_float(g_map[(size_t)y * g_cfg.size + x]);
}

int GSH_Dump(char *buf, int cap)
{
    size_t used = 0;
    uint32_t x;
    uint32_t y;
    if (!g_inited || !g_built || !buf || cap <= 0) return 0;
    buf[0] = '\0';
    for (y = 0; y < g_cfg.size; y++) {
        for (x = 0; x < g_cfg.size; x++) {
            char line[64];
            int n = snprintf(line, sizeof line, "%u,%u,%08X\n",
                             (unsigned)x, (unsigned)y,
                             (unsigned)g_map[(size_t)y * g_cfg.size + x]);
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

const GSHStats *GSH_Stats(void)
{
    return g_inited ? &g_stats : NULL;
}
