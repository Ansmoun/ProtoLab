#include "ganim.h"

#include <stdio.h>
#include <string.h>

static int g_pass, g_fail;

#define CHECK(cond) do { \
    if (cond) g_pass++; \
    else { g_fail++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
} while (0)

static GANTransform tr(float x, float y, float z) {
    GANTransform t;
    t.pos = (GANVec3){ x, y, z };
    t.rot = (GANQuat){ 0, 0, 0, 1 };
    t.scale = (GANVec3){ 1, 1, 1 };
    return t;
}

int main(void) {
    GANConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.maxBones = 4;
    CHECK(GAN_Init(&cfg) == GAN_OK);
    int root = GAN_DefineBone("root", -1, GAN_H_HIPS);
    int child = GAN_DefineBone("child", root, GAN_H_SPINE);
    int leaf = GAN_DefineBone("leaf", child, GAN_H_CHEST);
    int tip = GAN_DefineBone("tip", leaf, GAN_H_NECK);
    CHECK(root == 0 && child == 1 && leaf == 2 && tip == 3);
    GANTransform r0 = tr(1, 0, 0), r1 = tr(0, 1, 0);
    GANTransform r2 = tr(0, 0, 1), r3 = tr(1, 1, 1);
    CHECK(GAN_SetRest(root, &r0) == GAN_OK);
    CHECK(GAN_SetRest(child, &r1) == GAN_OK);
    CHECK(GAN_SetRest(leaf, &r2) == GAN_OK);
    CHECK(GAN_SetRest(tip, &r3) == GAN_OK);
    GAN_Tick(0.0f);

    GANTransform local[4], world[4];
    CHECK(GAN_PoseCapture(local, world, 4) == 4);
    for (int i = 0; i < 4; i++) {
        CHECK(memcmp(&local[i], GAN_GetLocal(i), sizeof(GANTransform)) == 0);
        CHECK(memcmp(&world[i], GAN_GetWorld(i), sizeof(GANTransform)) == 0);
    }
    CHECK(GAN_PoseCapture(NULL, NULL, 4) == 0);
    CHECK(GAN_PoseCapture(local, NULL, 2) == 2);

    GANTransform mod[4];
    memcpy(mod, local, sizeof mod);
    mod[0].pos.x = 5.0f;
    mod[1].pos.x = 2.0f;
    CHECK(GAN_PoseRestore(mod, 4) == GAN_OK);
    CHECK(GAN_GetLocal(0)->pos.x == 5.0f);
    CHECK(GAN_GetLocal(1)->pos.x == 2.0f);
    CHECK(GAN_GetWorld(1)->pos.x == 7.0f);

    CHECK(GAN_PoseRestore(local, 4) == GAN_OK);
    for (int i = 0; i < 4; i++)
        CHECK(memcmp(&world[i], GAN_GetWorld(i), sizeof(GANTransform)) == 0);
    CHECK(GAN_PoseRestore(NULL, 4) == GAN_ERR_ARG);
    CHECK(GAN_PoseRestore(local, 3) == GAN_ERR_ARG);

    GAN_Shutdown();
    printf("ganim-pose: %d checks, %d fallos\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
