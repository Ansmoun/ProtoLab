#include "gscene.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct WalkRec {
    int ids[64];
    uint32_t depths[64];
    int n;
    int failAt;
} WalkRec;

static void budget_check(GTTester *t, const char *name, double measured, double limit)
{
#ifdef __SANITIZE_ADDRESS__
    (void)t;
    printf("GT_ASAN report: %s %.6f ms (limite %.6f)\n", name, measured, limit);
#else
    GT_Budget(t, name, measured, limit);
#endif
}

static GSCTransform identity_transform(void)
{
    GSCTransform t;
    t.position.x = 0.0f;
    t.position.y = 0.0f;
    t.position.z = 0.0f;
    t.rotation.x = 0.0f;
    t.rotation.y = 0.0f;
    t.rotation.z = 0.0f;
    t.rotation.w = 1.0f;
    t.scale.x = 1.0f;
    t.scale.y = 1.0f;
    t.scale.z = 1.0f;
    return t;
}

static int add_node(const char *name, int parent, GSCTransform local)
{
    GSCNodeDef def;
    def.name = name;
    def.parent = parent;
    def.local = local;
    return GSC_AddNode(&def);
}

static int walk_cb(int id, uint32_t depth, void *user)
{
    WalkRec *rec = (WalkRec *)user;
    if (rec->n < 64) {
        rec->ids[rec->n] = id;
        rec->depths[rec->n] = depth;
    }
    rec->n++;
    if (id == rec->failAt) return 7;
    return 0;
}

static int noop_cb(int id, uint32_t depth, void *user)
{
    (void)id;
    (void)depth;
    (void)user;
    return 0;
}

int main(void)
{
    GTTester *t = GT_New("gscene oraculo");
    GSCTransform local;
    GSCMat4 world;
    char buf[65536];
    char buf2[65536];

    GT_CheckEqI64(t, GSC_Init(), GSC_OK, "init");
    GT_CheckEqI64(t, GSC_Count(), 0, "count inicial");
    local = identity_transform();
    GT_CheckEqI64(t, add_node("huerfano", 7, local), GSC_ERR_INVALID,
                  "parent inexistente");
    GT_CheckEqI64(t, add_node("", -1, local), GSC_ERR_INVALID, "nombre vacio");

    local.position.x = 1.0f;
    local.position.y = 2.0f;
    local.position.z = 3.0f;
    GT_CheckEqI64(t, add_node("root", -1, local), 0, "add root");
    local = identity_transform();
    local.position.x = 1.0f;
    local.rotation.z = (float)sin(3.14159265358979323846 / 4.0);
    local.rotation.w = (float)cos(3.14159265358979323846 / 4.0);
    local.scale.x = 2.0f;
    local.scale.y = 2.0f;
    local.scale.z = 2.0f;
    GT_CheckEqI64(t, add_node("child", 0, local), 1, "add child");
    local = identity_transform();
    local.position.x = 1.0f;
    GT_CheckEqI64(t, add_node("grand", 1, local), 2, "add grand");

    GT_CheckEqI64(t, GSC_GetWorld(0, &world), GSC_OK, "world root");
    GT_CheckEqF64(t, world.m[3], 1.0, 0.0001, "root x");
    GT_CheckEqF64(t, world.m[7], 2.0, 0.0001, "root y");
    GT_CheckEqF64(t, world.m[11], 3.0, 0.0001, "root z");
    GT_CheckEqI64(t, GSC_GetWorld(1, &world), GSC_OK, "world child");
    GT_CheckEqF64(t, world.m[3], 2.0, 0.0001, "child x");
    GT_CheckEqF64(t, world.m[7], 2.0, 0.0001, "child y");
    GT_CheckEqF64(t, world.m[11], 3.0, 0.0001, "child z");
    GT_CheckEqI64(t, GSC_GetWorld(2, &world), GSC_OK, "world grand");
    GT_CheckEqF64(t, world.m[3], 2.0, 0.0001, "grand x");
    GT_CheckEqF64(t, world.m[7], 4.0, 0.0001, "grand y rotado+escalado");
    GT_CheckEqF64(t, world.m[11], 3.0, 0.0001, "grand z");
    GT_CheckEqF64(t, world.m[1], -2.0, 0.0001, "grand matriz rotada");
    GT_CheckEqF64(t, world.m[4], 2.0, 0.0001, "grand matriz rotada 2");

    local = identity_transform();
    local.position.y = -1.0f;
    GT_CheckEqI64(t, add_node("weapon", 1, local), 3, "add weapon");
    GT_CheckEqI64(t, GSC_Attach(3, 1), GSC_OK, "attach weapon al hueso");
    GT_CheckEqI64(t, GSC_GetWorld(3, &world), GSC_OK, "world weapon");
    GT_CheckEqF64(t, world.m[3], 4.0, 0.0001, "weapon x.attach");
    GT_CheckEqF64(t, world.m[7], 2.0, 0.0001, "weapon y.attach");
    local = identity_transform();
    local.position.z = 1.0f;
    GT_CheckEqI64(t, add_node("camera", 2, local), 4, "add camera");
    GT_CheckEqI64(t, GSC_Attach(4, 2), GSC_OK, "attach camera al hueso");
    GT_CheckEqI64(t, GSC_GetWorld(4, &world), GSC_OK, "world camera");
    GT_CheckEqF64(t, world.m[3], 2.0, 0.0001, "camera x");
    GT_CheckEqF64(t, world.m[7], 4.0, 0.0001, "camera y");
    GT_CheckEqF64(t, world.m[11], 5.0, 0.0001, "camera z escalada");

    GT_CheckEqI64(t, GSC_SetParent(0, 1), GSC_ERR_CYCLE, "ciclo padre-hijo");
    GT_CheckEqI64(t, GSC_SetParent(0, 0), GSC_ERR_CYCLE, "auto-parent");
    GT_CheckEqI64(t, GSC_SetParent(0, -1), GSC_OK, "root con parent -1");
    GT_CheckEqI64(t, GSC_SetParent(1, 0), GSC_OK, "restaurar child");
    GT_CheckEqI64(t, GSC_SetParent(99, 0), GSC_ERR_INVALID, "id invalido");
    GT_CheckEqI64(t, GSC_Attach(1, 99), GSC_ERR_INVALID, "attach parent invalido");

    {
        WalkRec rec;
        int expectedIds[5] = {0, 1, 2, 4, 3};
        uint32_t expectedDepths[5] = {0, 1, 2, 3, 2};
        int i;
        memset(&rec, 0, sizeof rec);
        rec.failAt = -1;
        GT_CheckEqI64(t, GSC_Walk(0, walk_cb, &rec), GSC_OK, "walk completo");
        GT_CheckEqI64(t, rec.n, 5, "walk visitados=5");
        for (i = 0; i < 5; i++) {
            GT_Check(t, rec.ids[i] == expectedIds[i] &&
                      rec.depths[i] == expectedDepths[i], "walk preorder id/depth");
        }
        GT_CheckEqU64(t, GSC_Stats()->nodesVisited, 5, "stats nodesVisited=5");
        GT_CheckEqU64(t, GSC_Stats()->walks, 1, "stats walks=1");
        GT_CheckEqU64(t, GSC_Stats()->errors, 0, "stats errors=0");
        memset(&rec, 0, sizeof rec);
        rec.failAt = 2;
        GT_CheckEqI64(t, GSC_Walk(0, walk_cb, &rec), 7, "callback error propaga");
        GT_CheckEqU64(t, GSC_Stats()->errors, 1, "callback error contado");
    }

    {
        int n = GSC_Dump(buf, sizeof buf);
        GT_Check(t, n > 0 && (size_t)n == strlen(buf), "dump devuelve strlen");
        GT_GoldenText(t, "tests/golden/nodos_v1.txt", buf);
        GT_Check(t, GSC_Dump(buf2, sizeof buf2) == n &&
                  strcmp(buf, buf2) == 0, "dump H2 identico");
        {
            char small[256];
            size_t firstLen = strcspn(buf, "\n") + 1;
            int m = GSC_Dump(small, (int)firstLen + 1);
            GT_Check(t, m == (int)firstLen && strncmp(small, buf, firstLen) == 0 &&
                      small[firstLen] == '\0', "dump cap corta limpio");
            memset(small, 0, sizeof small);
            m = GSC_Dump(small, (int)firstLen);
            GT_Check(t, m == 0 && small[0] == '\0', "dump cap exacto no parcial");
        }
        GT_CheckEqI64(t, GSC_Dump(NULL, 10), 0, "dump NULL = 0");
    }

    {
        int i;
        GSC_ClearAllDirty();
        for (i = 0; i < 5; i++) {
            GT_CheckEqI64(t, GSC_IsDirty(i), 0, "dirty limpio tras ClearAll");
        }
        GT_CheckEqI64(t, GSC_IsDirty(99), -1, "dirty id invalido");
        GT_CheckEqI64(t, GSC_SetLocal(1, identity_transform()), GSC_OK,
                      "SetLocal marca dirty");
        GT_CheckEqI64(t, GSC_IsDirty(0), 0, "dirty root no marcado");
        for (i = 1; i < 5; i++) {
            GT_CheckEqI64(t, GSC_IsDirty(i), 1, "dirty subarbol marcado");
        }
        GSC_ClearDirty(1);
        GT_CheckEqI64(t, GSC_IsDirty(1), 0, "ClearDirty nodo individual");
        GT_CheckEqI64(t, GSC_IsDirty(2), 1, "descendiente sigue dirty");
        GSC_ClearAllDirty();
        for (i = 0; i < 5; i++) {
            GT_CheckEqI64(t, GSC_IsDirty(i), 0, "ClearAll dirty final");
        }
    }

    GSC_Shutdown();
    GSC_Init();
    local = identity_transform();
    local.rotation.w = 0.0f;
    GT_CheckEqI64(t, add_node("zero_quat", -1, local), 0, "quaternion nulo");
    GT_CheckEqI64(t, GSC_GetLocal(0, &local), GSC_OK, "get local zero quat");
    GT_CheckEqF64(t, local.rotation.w, 1.0, 0.0001, "quaternion nulo = identidad");
    local.rotation.z = 2.0f;
    local.rotation.w = 0.0f;
    GT_CheckEqI64(t, GSC_SetLocal(0, local), GSC_OK, "quaternion no normalizado");
    GT_CheckEqI64(t, GSC_GetLocal(0, &local), GSC_OK, "get local normalizado");
    GT_CheckEqF64(t, local.rotation.z, 1.0, 0.0001, "quaternion normalizado z");
    local.position.x = (float)NAN;
    GT_CheckEqI64(t, GSC_SetLocal(0, local), GSC_ERR_INVALID, "position NaN");
    local = identity_transform();
    local.rotation.x = 1e-12f;
    local.rotation.w = 0.0f;
    GT_CheckEqI64(t, GSC_SetLocal(0, local), GSC_ERR_INVALID, "quaternion Tiny nonzero");

    GSC_Shutdown();
    GSC_Init();
    {
        int i;
        for (i = 0; i < GSC_MAX_NODES; i++) {
            char name[16];
            snprintf(name, sizeof name, "n%d", i);
            GT_CheckEqI64(t, add_node(name, i ? i - 1 : -1, identity_transform()), i,
                          "fill chain");
        }
        GT_CheckEqI64(t, add_node("overflow", 0, identity_transform()), GSC_ERR_FULL,
                      "65 nodos = full");
        {
            const int samples = 1000;
            double t0 = GT_NowMs();
            int j;
            for (j = 0; j < samples; j++) {
                GSC_Shutdown();
                GSC_Init();
                for (i = 0; i < GSC_MAX_NODES; i++) {
                    char name[16];
                    snprintf(name, sizeof name, "n%d", i);
                    add_node(name, i ? i - 1 : -1, identity_transform());
                }
            }
            budget_check(t, "64 AddNode", (GT_NowMs() - t0) / samples, 0.05);
        }
        {
            const int samples = 1000;
            double t0 = GT_NowMs();
            int j;
            for (j = 0; j < samples; j++) GSC_GetWorld(GSC_MAX_NODES - 1, &world);
            budget_check(t, "GetWorld cadena 64", (GT_NowMs() - t0) / samples, 0.02);
        }
        {
            const int samples = 1000;
            double t0 = GT_NowMs();
            int j;
            for (j = 0; j < samples; j++) GSC_Walk(0, noop_cb, NULL);
            budget_check(t, "Walk cadena 64", (GT_NowMs() - t0) / samples, 0.05);
        }
    }

    GT_Summary(t);
    {
        int rc = GT_ExitCode(t);
        GT_Free(t);
        return rc;
    }
}
