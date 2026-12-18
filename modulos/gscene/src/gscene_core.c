#include "gscene.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct GSCNode {
    char name[GSC_NAME_MAX];
    int parent;
    GSCTransform local;
} GSCNode;

static GSCNode g_nodes[GSC_MAX_NODES];
static uint32_t g_count;
static GSCStats g_stats;
static int g_inited;
static uint64_t g_dirty;

static int valid_id(int id)
{
    return id >= 0 && (uint32_t)id < g_count;
}

static int finite_vec3(GSCVec3 v)
{
    return isfinite(v.x) && isfinite(v.y) && isfinite(v.z);
}

static int sanitize_transform(GSCTransform *t)
{
    float len;
    if (!finite_vec3(t->position) || !finite_vec3(t->scale) ||
        !isfinite(t->rotation.x) || !isfinite(t->rotation.y) ||
        !isfinite(t->rotation.z) || !isfinite(t->rotation.w)) {
        return GSC_ERR_INVALID;
    }
    len = sqrtf(t->rotation.x * t->rotation.x +
                t->rotation.y * t->rotation.y +
                t->rotation.z * t->rotation.z +
                t->rotation.w * t->rotation.w);
    if (len < 1e-8f) {
        if (t->rotation.x != 0.0f || t->rotation.y != 0.0f ||
            t->rotation.z != 0.0f || t->rotation.w != 0.0f) {
            return GSC_ERR_INVALID;
        }
        t->rotation.x = 0.0f;
        t->rotation.y = 0.0f;
        t->rotation.z = 0.0f;
        t->rotation.w = 1.0f;
    } else {
        t->rotation.x /= len;
        t->rotation.y /= len;
        t->rotation.z /= len;
        t->rotation.w /= len;
    }
    return GSC_OK;
}

static void mat_identity(GSCMat4 *m)
{
    int i;
    for (i = 0; i < 16; i++) m->m[i] = 0.0f;
    m->m[0] = 1.0f;
    m->m[5] = 1.0f;
    m->m[10] = 1.0f;
    m->m[15] = 1.0f;
}

static void mat_from_transform(const GSCTransform *t, GSCMat4 *out)
{
    float x = t->rotation.x;
    float y = t->rotation.y;
    float z = t->rotation.z;
    float w = t->rotation.w;
    float xx = x * x;
    float yy = y * y;
    float zz = z * z;
    float xy = x * y;
    float xz = x * z;
    float yz = y * z;
    float wx = w * x;
    float wy = w * y;
    float wz = w * z;
    float sx = t->scale.x;
    float sy = t->scale.y;
    float sz = t->scale.z;
    mat_identity(out);
    out->m[0] = (1.0f - 2.0f * (yy + zz)) * sx;
    out->m[1] = 2.0f * (xy - wz) * sy;
    out->m[2] = 2.0f * (xz + wy) * sz;
    out->m[3] = t->position.x;
    out->m[4] = 2.0f * (xy + wz) * sx;
    out->m[5] = (1.0f - 2.0f * (xx + zz)) * sy;
    out->m[6] = 2.0f * (yz - wx) * sz;
    out->m[7] = t->position.y;
    out->m[8] = 2.0f * (xz - wy) * sx;
    out->m[9] = 2.0f * (yz + wx) * sy;
    out->m[10] = (1.0f - 2.0f * (xx + yy)) * sz;
    out->m[11] = t->position.z;
}

static void mat_multiply(const GSCMat4 *a, const GSCMat4 *b, GSCMat4 *out)
{
    GSCMat4 tmp;
    int r;
    int c;
    int k;
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            float v = 0.0f;
            for (k = 0; k < 4; k++) v += a->m[r * 4 + k] * b->m[k * 4 + c];
            tmp.m[r * 4 + c] = v;
        }
    }
    *out = tmp;
}

static int world_recursive(int id, GSCMat4 *out, uint64_t *visited)
{
    GSCMat4 local;
    if (!valid_id(id)) return GSC_ERR_INVALID;
    if ((*visited >> id) & 1u) return GSC_ERR_CYCLE;
    *visited |= 1ull << id;
    mat_from_transform(&g_nodes[id].local, &local);
    if (g_nodes[id].parent == -1) {
        *out = local;
        return GSC_OK;
    } else {
        GSCMat4 parentWorld;
        int rc = world_recursive(g_nodes[id].parent, &parentWorld, visited);
        if (rc != GSC_OK) return rc;
        mat_multiply(&parentWorld, &local, out);
        return GSC_OK;
    }
}

static void mark_dirty_subtree(int id, uint64_t *visited)
{
    uint32_t i;
    if (!valid_id(id) || ((*visited >> id) & 1u)) return;
    *visited |= 1ull << id;
    g_dirty |= 1ull << id;
    for (i = 0; i < g_count; i++) {
        if (g_nodes[i].parent == id) mark_dirty_subtree((int)i, visited);
    }
}

static int walk_recursive(int id, uint32_t depth, GSCWalkFn fn, void *user,
                          uint64_t *visited)
{
    uint32_t i;
    int rc;
    if (!valid_id(id)) return GSC_ERR_INVALID;
    if ((*visited >> id) & 1u) {
        g_stats.errors++;
        return GSC_ERR_CYCLE;
    }
    *visited |= 1ull << id;
    g_stats.nodesVisited++;
    rc = fn(id, depth, user);
    if (rc != 0) {
        g_stats.errors++;
        return rc;
    }
    for (i = 0; i < g_count; i++) {
        if (g_nodes[i].parent == id) {
            rc = walk_recursive((int)i, depth + 1, fn, user, visited);
            if (rc != 0) return rc;
        }
    }
    return GSC_OK;
}

int GSC_Init(void)
{
    memset(g_nodes, 0, sizeof g_nodes);
    memset(&g_stats, 0, sizeof g_stats);
    g_count = 0;
    g_dirty = 0;
    g_inited = 1;
    return GSC_OK;
}

void GSC_Shutdown(void)
{
    g_count = 0;
    g_dirty = 0;
    g_inited = 0;
    memset(&g_stats, 0, sizeof g_stats);
}

int GSC_AddNode(const GSCNodeDef *def)
{
    GSCNode *node;
    GSCTransform local;
    size_t n;
    if (!g_inited) return GSC_ERR_STATE;
    if (!def || !def->name || def->name[0] == '\0') return GSC_ERR_INVALID;
    if (def->parent != -1 && !valid_id(def->parent)) return GSC_ERR_INVALID;
    if (g_count >= GSC_MAX_NODES) return GSC_ERR_FULL;
    local = def->local;
    if (sanitize_transform(&local) != GSC_OK) return GSC_ERR_INVALID;
    node = &g_nodes[g_count];
    n = strlen(def->name);
    if (n >= GSC_NAME_MAX) n = GSC_NAME_MAX - 1;
    memcpy(node->name, def->name, n);
    node->name[n] = '\0';
    node->parent = def->parent;
    node->local = local;
    g_count++;
    g_stats.nodesRegistered = g_count;
    g_dirty |= 1ull << (g_count - 1);
    return (int)g_count - 1;
}

int GSC_SetParent(int id, int parent)
{
    int p;
    uint32_t guard = 0;
    if (!g_inited) return GSC_ERR_STATE;
    if (!valid_id(id) || (parent != -1 && !valid_id(parent))) return GSC_ERR_INVALID;
    if (parent == id) return GSC_ERR_CYCLE;
    p = parent;
    while (p != -1) {
        if (p == id || guard++ >= GSC_MAX_NODES) return GSC_ERR_CYCLE;
        if (!valid_id(p)) return GSC_ERR_INVALID;
        p = g_nodes[p].parent;
    }
    g_nodes[id].parent = parent;
    {
        uint64_t visited = 0;
        mark_dirty_subtree(id, &visited);
    }
    return GSC_OK;
}

int GSC_Attach(int id, int target)
{
    return GSC_SetParent(id, target);
}

int GSC_SetLocal(int id, GSCTransform local)
{
    if (!g_inited) return GSC_ERR_STATE;
    if (!valid_id(id)) return GSC_ERR_INVALID;
    if (sanitize_transform(&local) != GSC_OK) return GSC_ERR_INVALID;
    g_nodes[id].local = local;
    {
        uint64_t visited = 0;
        mark_dirty_subtree(id, &visited);
    }
    return GSC_OK;
}

int GSC_GetLocal(int id, GSCTransform *out)
{
    if (!g_inited) return GSC_ERR_STATE;
    if (!valid_id(id) || !out) return GSC_ERR_INVALID;
    *out = g_nodes[id].local;
    return GSC_OK;
}

int GSC_GetWorld(int id, GSCMat4 *out)
{
    uint64_t visited = 0;
    if (!g_inited) return GSC_ERR_STATE;
    if (!valid_id(id) || !out) return GSC_ERR_INVALID;
    return world_recursive(id, out, &visited);
}

int GSC_Walk(int root, GSCWalkFn fn, void *user)
{
    uint64_t visited = 0;
    int rc;
    if (!g_inited) return GSC_ERR_STATE;
    if (!valid_id(root) || !fn) return GSC_ERR_INVALID;
    g_stats.walks = 1;
    g_stats.nodesVisited = 0;
    g_stats.errors = 0;
    rc = walk_recursive(root, 0, fn, user, &visited);
    return rc;
}

int GSC_IsDirty(int id)
{
    if (!g_inited || !valid_id(id)) return -1;
    return (int)((g_dirty >> id) & 1u);
}

void GSC_ClearDirty(int id)
{
    if (!g_inited || !valid_id(id)) return;
    g_dirty &= ~(1ull << id);
}

void GSC_ClearAllDirty(void)
{
    g_dirty = 0;
}

int GSC_Count(void)
{
    return g_inited ? (int)g_count : 0;
}

const char *GSC_Name(int id)
{
    if (!g_inited || !valid_id(id)) return NULL;
    return g_nodes[id].name;
}

int GSC_Dump(char *buf, int cap)
{
    size_t used = 0;
    uint32_t i;
    if (!g_inited || !buf || cap <= 0) return 0;
    buf[0] = '\0';
    for (i = 0; i < g_count; i++) {
        const GSCNode *node = &g_nodes[i];
        const GSCTransform *t = &node->local;
        char line[256];
        int n = snprintf(line, sizeof line,
                         "%u,%s,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f\n",
                         (unsigned)i, node->name, node->parent,
                         (double)t->position.x, (double)t->position.y,
                         (double)t->position.z, (double)t->rotation.x,
                         (double)t->rotation.y, (double)t->rotation.z,
                         (double)t->rotation.w, (double)t->scale.x,
                         (double)t->scale.y, (double)t->scale.z);
        if (n < 0 || (size_t)n >= sizeof line) break;
        if (used + (size_t)n >= (size_t)cap) {
            buf[used] = '\0';
            return (int)used;
        }
        memcpy(buf + used, line, (size_t)n + 1);
        used += (size_t)n;
    }
    buf[used] = '\0';
    return (int)used;
}

const GSCStats *GSC_Stats(void)
{
    return g_inited ? &g_stats : NULL;
}
