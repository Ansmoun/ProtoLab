#include "gscene.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct MNode {
    int parent;
    GSCTransform local;
} MNode;

typedef struct MMat {
    double m[16];
} MMat;

typedef struct WalkRec {
    int ids[16];
    uint32_t depths[16];
    int n;
} WalkRec;

static float rand01(uint32_t x)
{
    return (float)(x & 0xFFFFu) / 65535.0f;
}

static void mat_identity_double(MMat *m)
{
    int i;
    for (i = 0; i < 16; i++) m->m[i] = 0.0;
    m->m[0] = 1.0;
    m->m[5] = 1.0;
    m->m[10] = 1.0;
    m->m[15] = 1.0;
}

static void mat_local_double(const GSCTransform *t, MMat *out)
{
    double x = t->rotation.x;
    double y = t->rotation.y;
    double z = t->rotation.z;
    double w = t->rotation.w;
    double len = sqrt(x * x + y * y + z * z + w * w);
    double xx;
    double yy;
    double zz;
    double xy;
    double xz;
    double yz;
    double wx;
    double wy;
    double wz;
    if (len < 1e-8) {
        x = 0.0;
        y = 0.0;
        z = 0.0;
        w = 1.0;
    } else {
        x /= len;
        y /= len;
        z /= len;
        w /= len;
    }
    xx = x * x;
    yy = y * y;
    zz = z * z;
    xy = x * y;
    xz = x * z;
    yz = y * z;
    wx = w * x;
    wy = w * y;
    wz = w * z;
    mat_identity_double(out);
    out->m[0] = (1.0 - 2.0 * (yy + zz)) * t->scale.x;
    out->m[1] = 2.0 * (xy - wz) * t->scale.y;
    out->m[2] = 2.0 * (xz + wy) * t->scale.z;
    out->m[3] = t->position.x;
    out->m[4] = 2.0 * (xy + wz) * t->scale.x;
    out->m[5] = (1.0 - 2.0 * (xx + zz)) * t->scale.y;
    out->m[6] = 2.0 * (yz - wx) * t->scale.z;
    out->m[7] = t->position.y;
    out->m[8] = 2.0 * (xz - wy) * t->scale.x;
    out->m[9] = 2.0 * (yz + wx) * t->scale.y;
    out->m[10] = (1.0 - 2.0 * (xx + yy)) * t->scale.z;
    out->m[11] = t->position.z;
}

static void mat_mul_double(const MMat *a, const MMat *b, MMat *out)
{
    MMat tmp;
    int r;
    int c;
    int k;
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            double v = 0.0;
            for (k = 0; k < 4; k++) v += a->m[r * 4 + k] * b->m[k * 4 + c];
            tmp.m[r * 4 + c] = v;
        }
    }
    *out = tmp;
}

static void model_world(const MNode *nodes, uint32_t count, int id, MMat *out,
                        uint32_t *visited)
{
    MMat local;
    (void)count;
    if ((*visited >> id) & 1u) return;
    *visited |= 1u << id;
    mat_local_double(&nodes[id].local, &local);
    if (nodes[id].parent == -1) {
        *out = local;
    } else {
        MMat parentWorld;
        model_world(nodes, count, nodes[id].parent, &parentWorld, visited);
        mat_mul_double(&parentWorld, &local, out);
    }
}

static void model_walk(const MNode *nodes, uint32_t count, int id, uint32_t depth,
                       WalkRec *rec, uint32_t *visited)
{
    uint32_t i;
    if ((*visited >> id) & 1u) return;
    *visited |= 1u << id;
    if (rec->n < 16) {
        rec->ids[rec->n] = id;
        rec->depths[rec->n] = depth;
    }
    rec->n++;
    for (i = 0; i < count; i++) {
        if (nodes[i].parent == id) model_walk(nodes, count, (int)i, depth + 1, rec, visited);
    }
}

static int fuzz_walk_cb(int id, uint32_t depth, void *user)
{
    WalkRec *rec = (WalkRec *)user;
    if (rec->n < 16) {
        rec->ids[rec->n] = id;
        rec->depths[rec->n] = depth;
    }
    rec->n++;
    return 0;
}

static uint64_t run_case(uint32_t a, uint32_t b, int *error)
{
    MNode nodes[16];
    uint32_t count = 1 + a % 16;
    uint32_t i;
    uint32_t root;
    WalkRec actual;
    WalkRec expected;
    char dump[65536];
    int n;

    *error = 0;
    GSC_Shutdown();
    GSC_Init();
    memset(nodes, 0, sizeof nodes);
    for (i = 0; i < count; i++) {
        char name[16];
        GSCNodeDef def;
        uint32_t mix = a + i * 0x9E3779B9u;
        uint32_t parentChoice = (a + b + i) % (i + 1);
        float angle = rand01(mix) * 6.28318530717958647692f;
        def.name = name;
        def.parent = parentChoice == 0 ? -1 : (int)parentChoice - 1;
        def.local.position.x = rand01(mix ^ b) * 4.0f - 2.0f;
        def.local.position.y = rand01(mix ^ (b << 3)) * 4.0f - 2.0f;
        def.local.position.z = rand01(mix ^ (b << 7)) * 4.0f - 2.0f;
        def.local.rotation.x = 0.0f;
        def.local.rotation.y = 0.0f;
        def.local.rotation.z = sinf(angle * 0.5f);
        def.local.rotation.w = cosf(angle * 0.5f);
        def.local.scale.x = 0.5f + rand01(mix ^ (b << 11)) * 1.5f;
        def.local.scale.y = 0.5f + rand01(mix ^ (b << 13)) * 1.5f;
        def.local.scale.z = 0.5f + rand01(mix ^ (b << 17)) * 1.5f;
        snprintf(name, sizeof name, "n%u", (unsigned)i);
        if (GSC_AddNode(&def) != (int)i) {
            *error = 1;
            return 0;
        }
        nodes[i].parent = def.parent;
        nodes[i].local = def.local;
    }
    for (i = 0; i < count; i++) {
        GSCMat4 actualWorld;
        MMat expectedWorld;
        uint32_t visited = 0;
        int k;
        model_world(nodes, count, (int)i, &expectedWorld, &visited);
        if (GSC_GetWorld((int)i, &actualWorld) != GSC_OK) {
            *error = 2;
            return 0;
        }
        for (k = 0; k < 16; k++) {
            if (fabs((double)actualWorld.m[k] - expectedWorld.m[k]) > 0.002) {
                *error = 3;
            }
        }
    }
    root = a % count;
    memset(&actual, 0, sizeof actual);
    memset(&expected, 0, sizeof expected);
    {
        uint32_t visited = 0;
        model_walk(nodes, count, (int)root, 0, &expected, &visited);
    }
    if (GSC_Walk((int)root, fuzz_walk_cb, &actual) != GSC_OK) {
        *error = 4;
        return 0;
    }
    if (actual.n != expected.n) {
        *error = 5;
    } else {
        int k;
        for (k = 0; k < actual.n; k++) {
            if (actual.ids[k] != expected.ids[k] || actual.depths[k] != expected.depths[k]) {
                *error = 6;
            }
        }
    }
    if (GSC_Stats()->nodesVisited != (uint32_t)expected.n ||
        GSC_Stats()->walks != 1 || GSC_Stats()->errors != 0) {
        *error = 7;
    }
    GSC_ClearAllDirty();
    for (i = 0; i < count; i++) {
        if (GSC_IsDirty((int)i) != 0) *error = 9;
    }
    n = GSC_Dump(dump, sizeof dump);
    if (n <= 0) *error = 8;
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
    if (h1 != h2) return 9;
    return 0;
}

int main(void)
{
    GTTester *t = GT_New("gscene fuzz");
    GT_Fuzz(t, "fuzz 12k", 0x67736E75u, 12000, fz_iter, NULL);
    GT_Summary(t);
    {
        int rc = GT_ExitCode(t);
        GT_Free(t);
        return rc;
    }
}
