/* ganim — oráculo del módulo 2. Sin ventana, sin dependencias.
 *
 * Cubre: esqueleto con tabla humanoide VRM (padres antes que hijos),
 * clips de keyframes por canal copiados a arena, muestreo con nlerp/lerp
 * y clamp a extremos, loop por fmod, cross-fade con pesos normalizados
 * (converge al clip entrante, el saliente muere), stop con fade, LOD de
 * esqueleto (calidad filtra dedos y no-humanoid), composición mundial
 * padres→hijos, presupuestos FULL, arena sin retroceso y coste
 * (Tick con 30 huesos + 2 samplers ≤ 0.05 ms).
 */
#define _POSIX_C_SOURCE 199309L

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "ganim.h"

static int g_pass;
static int g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) {                                                        \
            g_pass++;                                                      \
        } else {                                                           \
            g_fail++;                                                      \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);         \
        }                                                                  \
    } while (0)

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static bool nearf(float a, float b, float eps) {
    return fabsf(a - b) <= eps;
}

static GANVec3 v3(float x, float y, float z) {
    GANVec3 v = {x, y, z};
    return v;
}

static GANQuat quat_z(float rad) {
    return (GANQuat){0, 0, sinf(rad * 0.5f), cosf(rad * 0.5f)};
}

/* esqueleto humanoid mínimo: hips -> spine -> chest -> head + 2 brazos */
static void esqueleto(void) {
    CHECK(GAN_DefineBone("hips", -1, GAN_H_HIPS) == 0);
    CHECK(GAN_DefineBone("spine", 0, GAN_H_SPINE) == 1);
    CHECK(GAN_DefineBone("chest", 1, GAN_H_CHEST) == 2);
    CHECK(GAN_DefineBone("head", 2, GAN_H_HEAD) == 3);
    CHECK(GAN_DefineBone("arm_l", 2, GAN_H_LEFT_UPPER_ARM) == 4);
    CHECK(GAN_DefineBone("hand_l", 4, GAN_H_LEFT_HAND) == 5);
    CHECK(GAN_DefineBone("dedo_l", 5, GAN_H_LEFT_INDEX) == 6);
    CHECK(GAN_DefineBone("faldon", 0, GAN_H_NONE) == 7); /* no-humanoid */
}

static void test_esqueleto(void) {
    CHECK(GAN_Init(NULL) == GAN_OK);
    esqueleto();
    CHECK(GAN_BoneCount() == 8);
    CHECK(GAN_BoneId("chest") == 2 && GAN_BoneId("nada") == -1);
    CHECK(strcmp(GAN_BoneName(3), "head") == 0);
    CHECK(GAN_BoneParent(3) == 2 && GAN_BoneParent(0) == -1);
    CHECK(GAN_Humanoid(4) == GAN_H_LEFT_UPPER_ARM);
    CHECK(GAN_Humanoid(99) == GAN_H_NONE);

    /* schema: duplicado, padre no declarado, nombre inválido */
    CHECK(GAN_DefineBone("hips", -1, GAN_H_HIPS) == -1 &&
          GAN_GetError() == GAN_ERR_ARG);
    CHECK(GAN_DefineBone("x", 99, GAN_H_NONE) == -1);
    CHECK(GAN_DefineBone("", -1, GAN_H_NONE) == -1);

    /* reposo */
    GANTransform r;
    r.pos = v3(0, 1, 0);
    r.rot = quat_z(0.0f);
    r.scale = v3(1, 1, 1);
    CHECK(GAN_SetRest(1, &r) == GAN_OK);
    CHECK(GAN_SetRest(99, &r) == GAN_ERR_ARG);

    GAN_Shutdown();
}

static void test_clip_sample(void) {
    CHECK(GAN_Init(NULL) == GAN_OK);
    esqueleto();

    /* clip "saludo": el antebrazo-mano rota 90° en 1 s (2 keyframes) */
    int c = GAN_ClipBegin("saludo", 1.0f);
    CHECK(c == 0);
    float times[2] = {0.0f, 1.0f};
    GANQuat rots[2] = {quat_z(0.0f), quat_z(1.5707963f)};
    GANVec3 poss[2] = {v3(0, 0, 0), v3(0.5f, 0, 0)};
    CHECK(GAN_Track(c, GAN_BoneId("hand_l"), GAN_CH_ROT, times, rots, 2) ==
          GAN_OK);
    CHECK(GAN_Track(c, GAN_BoneId("hand_l"), GAN_CH_POS, times, poss, 2) ==
          GAN_OK);
    CHECK(GAN_Track(c, 99, GAN_CH_ROT, times, rots, 2) ==
          GAN_ERR_NOT_FOUND); /* hueso inexistente */
    int cid = GAN_ClipEnd();
    CHECK(cid == 0);
    CHECK(GAN_ClipDuration(cid) == 1.0f);
    CHECK(GAN_ClipId("saludo") == 0 && GAN_ClipId("nada") == -1);

    /* sin ClipEnd no es reproducible; Track tras End no permitido */
    CHECK(GAN_ClipBegin("roto", 1.0f) >= 0);
    CHECK(GAN_Play(GAN_ClipId("roto"), false, 1) == -1);
    int roto = GAN_ClipId("roto");
    CHECK(GAN_Track(roto, 0, GAN_CH_ROT, times, rots, 2) == GAN_ERR_ARG);
    CHECK(GAN_ClipEnd() == 1);

    /* reproducción: a mitad de clip, la rotación está a medio camino */
    int s = GAN_Play(cid, false, 1.0f);
    CHECK(s == 0);
    GAN_Tick(0.5f);
    CHECK(nearf(GAN_SamplerTime(s), 0.5f, 1e-5f));
    const GANTransform* wl = GAN_GetWorld(GAN_BoneId("hand_l"));
    /* hand_l rota 45° respecto de chest (padres sin rotación): euler Z 45° */
    float z = atan2f(2.0f * (wl->rot.w * wl->rot.z), 1 - 2 * wl->rot.z * wl->rot.z);
    CHECK(nearf(z, 0.7853982f, 1e-3f));
    /* clamp al extremo: al acabar el clip no-loop se detiene en 'to' */
    GAN_Tick(0.5f);
    CHECK(!GAN_SamplerActive(s));
    CHECK(nearf(wl->rot.z, sinf(0.7853982f), 1e-4f));

    /* loop: da vueltas con fmod */
    int sl = GAN_Play(cid, true, 2.0f); /* doble velocidad */
    GAN_Tick(0.75f); /* t = 1.5 -> fmod = 0.5 */
    CHECK(nearf(GAN_SamplerTime(sl), 0.5f, 1e-4f));
    CHECK(GAN_SetTime(sl, 0.25f) == GAN_OK);
    CHECK(nearf(GAN_SamplerTime(sl), 0.25f, 1e-5f));

    GAN_Shutdown();
}

static void test_crossfade(void) {
    CHECK(GAN_Init(NULL) == GAN_OK);
    esqueleto();

    /* clip A: mano abajo (rot 0); clip B: mano arriba (rot 90°) */
    float times[2] = {0.0f, 1.0f};
    GANQuat abajo[2] = {quat_z(0), quat_z(0)};
    GANQuat arriba[2] = {quat_z(1.5707963f), quat_z(1.5707963f)};
    int ca = GAN_ClipBegin("abajo", 10.0f);
    GAN_Track(ca, GAN_BoneId("hand_l"), GAN_CH_ROT, times, abajo, 2);
    GAN_ClipEnd();
    int cb = GAN_ClipBegin("arriba", 10.0f);
    GAN_Track(cb, GAN_BoneId("hand_l"), GAN_CH_ROT, times, arriba, 2);
    GAN_ClipEnd();

    int s = GAN_Play(ca, true, 1);
    GAN_Tick(0.1f);
    CHECK(GAN_SamplerActive(s));
    const GANTransform* w = GAN_GetWorld(GAN_BoneId("hand_l"));
    CHECK(nearf(w->rot.z, 0.0f, 1e-5f)); /* peso 1 en A */

    /* cross-fade de 1 s hacia B: a mitad, 45° */
    CHECK(GAN_CrossFade(s, cb, 1.0f, true, 1) == GAN_OK);
    int sb = 1; /* el nuevo sampler es el siguiente id */
    for (int i = 0; i < 30; i++) GAN_Tick(1.0f / 60.0f); /* ~0.5 s */
    w = GAN_GetWorld(GAN_BoneId("hand_l"));
    CHECK(w->rot.z > 0.3f && w->rot.z < 0.9f); /* entre 0 y 90° */

    /* convergencia: al acabar el fade, B manda (peso 1) */
    for (int i = 0; i < 90; i++) GAN_Tick(1.0f / 60.0f);
    w = GAN_GetWorld(GAN_BoneId("hand_l"));
    CHECK(nearf(w->rot.z, sinf(0.7853982f), 1e-3f));
    CHECK(!GAN_SamplerActive(s)); /* el saliente murió (lápida) */
    CHECK(GAN_SamplerActive(sb));

    /* stop con fade: la mano vuelve al reposo suavemente */
    CHECK(GAN_Stop(sb, 0.5f) == GAN_OK);
    for (int i = 0; i < 60; i++) GAN_Tick(1.0f / 60.0f);
    CHECK(!GAN_SamplerActive(sb));
    w = GAN_GetWorld(GAN_BoneId("hand_l"));
    CHECK(nearf(w->rot.z, 0.0f, 1e-3f)); /* reposo (clip muerto, resto 0) */

    GAN_Shutdown();
}

static void test_composicion(void) {
    CHECK(GAN_Init(NULL) == GAN_OK);
    esqueleto();

    /* la pose local del padre compone al hijo: hips sube 1, head hereda */
    GANTransform r;
    r.pos = v3(0, 1, 0);
    r.rot = quat_z(0);
    r.scale = v3(1, 1, 1);
    GAN_SetRest(0, &r); /* hips */
    r.pos = v3(0, 0.5f, 0);
    GAN_SetRest(2, &r); /* chest: mundo (0, 1.5, 0) */

    int c = GAN_ClipBegin("idle", 10.0f);
    CHECK(c >= 0);
    float times[2] = {0, 1};
    GANVec3 scales[2] = {v3(2, 2, 2), v3(2, 2, 2)};
    GAN_Track(c, GAN_BoneId("hips"), GAN_CH_SCALE, times, scales, 2);
    GAN_ClipEnd();
    GAN_Play(c, true, 1);
    GAN_Tick(0.016f);

    const GANTransform* wC = GAN_GetWorld(2);
    /* chest: pos = 1 (hips) + 0.5*2 (escala animada del padre) = 2.0 */
    CHECK(nearf(wC->pos.y, 2.0f, 1e-4f));
    CHECK(nearf(wC->scale.x, 2.0f, 1e-4f)); /* 2 (hips) * 1 (chest) */
    const GANTransform* wH = GAN_GetWorld(3);
    CHECK(nearf(wH->scale.x, 2.0f, 1e-4f)); /* hereda la cadena */

    GAN_Shutdown();
}

static void test_lod(void) {
    CHECK(GAN_Init(NULL) == GAN_OK);
    esqueleto();

    int c = GAN_ClipBegin("move", 10.0f);
    float times[2] = {0, 10};
    GANVec3 poss[2] = {v3(0, 0, 0), v3(0, 9, 0)};
    GANQuat rots[2] = {quat_z(0.0f), quat_z(1.0f)};
    /* mueve el dedo (pos), el brazo (rot) y el faldón (pos, no-humanoid) */
    GAN_Track(c, GAN_BoneId("dedo_l"), GAN_CH_POS, times, poss, 2);
    GAN_Track(c, GAN_BoneId("arm_l"), GAN_CH_ROT, times, rots, 2);
    GAN_Track(c, GAN_BoneId("faldon"), GAN_CH_POS, times, poss, 2);
    GAN_ClipEnd();
    GAN_Play(c, true, 1);

    /* calidad FULL: todo sigue su pista (local, sin padres que confundan) */
    GAN_SetQuality(GAN_Q_FULL);
    GAN_Tick(1.0f);
    CHECK(nearf(GAN_GetLocal(GAN_BoneId("dedo_l"))->pos.y, 0.9f, 1e-4f));
    CHECK(nearf(GAN_GetLocal(GAN_BoneId("faldon"))->pos.y, 0.9f, 1e-4f));
    float zArm1 = atan2f(2.0f * (GAN_GetLocal(4)->rot.w * GAN_GetLocal(4)->rot.z),
                         1 - 2 * GAN_GetLocal(4)->rot.z * GAN_GetLocal(4)->rot.z);
    CHECK(nearf(zArm1, 0.1f, 1e-4f)); /* 1 rad en 10 s */

    /* calidad NO_FINGERS: el dedo se CONGELA en su última pose */
    GAN_SetQuality(GAN_Q_NO_FINGERS);
    GAN_Tick(1.0f); /* t=2: el dedo habría ido a 1.8 si se actualizara */
    CHECK(nearf(GAN_GetLocal(GAN_BoneId("dedo_l"))->pos.y, 0.9f, 1e-4f));
    float zArm2 = atan2f(2.0f * (GAN_GetLocal(4)->rot.w * GAN_GetLocal(4)->rot.z),
                         1 - 2 * GAN_GetLocal(4)->rot.z * GAN_GetLocal(4)->rot.z);
    CHECK(nearf(zArm2, 0.2f, 1e-4f)); /* el brazo sí avanza */
    CHECK(nearf(GAN_GetLocal(GAN_BoneId("faldon"))->pos.y, 1.8f, 1e-4f));

    /* calidad CORE: los NO-humanoid se congelan, el humanoid avanza */
    GAN_SetQuality(GAN_Q_CORE);
    GAN_Tick(1.0f); /* t=3 */
    CHECK(nearf(GAN_GetLocal(GAN_BoneId("faldon"))->pos.y, 1.8f, 1e-4f));
    float zArm3 = atan2f(2.0f * (GAN_GetLocal(4)->rot.w * GAN_GetLocal(4)->rot.z),
                         1 - 2 * GAN_GetLocal(4)->rot.z * GAN_GetLocal(4)->rot.z);
    CHECK(nearf(zArm3, 0.3f, 1e-4f));

    GAN_SetQuality(GAN_Q_FULL);
    GAN_Shutdown();
}

static void test_matematica_y_stats(void) {
    /* matemática pública del núcleo + stats/quality (consultas) */
    CHECK(GAN_Init(NULL) == GAN_OK);
    esqueleto();

    GAN_SetQuality(GAN_Q_NO_FINGERS);
    CHECK(GAN_Quality() == GAN_Q_NO_FINGERS);
    GAN_SetQuality(GAN_Q_FULL);
    CHECK(GAN_Quality() == GAN_Q_FULL);

    /* mul de rotaciones Z = suma de ángulos: 0.5 + 0.25 = 0.75 rad */
    GANQuat m = GAN_QuatMul(quat_z(0.5f), quat_z(0.25f));
    GANVec3 v = GAN_QuatRotate(m, v3(1, 0, 0));
    CHECK(nearf(v.x, cosf(0.75f), 1e-4f));
    CHECK(nearf(v.y, sinf(0.75f), 1e-4f));

    /* nlerp entre Z de 0 y 1 rad al 50%: mismo eje, punto medio exacto */
    GANQuat n = GAN_QuatNlerp(quat_z(0.0f), quat_z(1.0f), 0.5f);
    v = GAN_QuatRotate(n, v3(1, 0, 0));
    CHECK(nearf(v.x, cosf(0.5f), 1e-4f));
    CHECK(nearf(v.y, sinf(0.5f), 1e-4f));

    const GANStats* st = GAN_GetStats();
    CHECK(st != NULL);
    CHECK(st->bones == (uint32_t)GAN_BoneCount());
    GAN_Shutdown();
}

static void test_presupuestos(void) {
    GANConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.maxBones = 3;
    cfg.maxClips = 2;
    cfg.maxSamplers = 2;
    cfg.clipArenaKB = 1; /* 1 KB: arena mínima */
    CHECK(GAN_Init(&cfg) == GAN_OK);

    CHECK(GAN_DefineBone("a", -1, GAN_H_HIPS) == 0);
    CHECK(GAN_DefineBone("b", 0, GAN_H_SPINE) == 1);
    CHECK(GAN_DefineBone("c", 1, GAN_H_CHEST) == 2);
    CHECK(GAN_DefineBone("d", 2, GAN_H_HEAD) == -1 &&
          GAN_GetError() == GAN_ERR_FULL);

    float times[2] = {0, 1};
    GANQuat rots[2] = {{0, 0, 0, 1}, {0, 0, 0, 1}};
    int c1 = GAN_ClipBegin("c1", 1.0f);
    CHECK(GAN_Track(c1, 0, GAN_CH_ROT, times, rots, 2) == GAN_OK);
    CHECK(GAN_ClipEnd() == 0);
    CHECK(GAN_ClipBegin("c2", 1.0f) == 1);

    /* arena sin retroceso: un track que no cabe falla limpio (1 KB) y
     * no consume arena (el siguiente track pequeño sí cabe) */
    static float muchos[4096];
    static GANQuat vals[4096];
    for (int i = 0; i < 4096; i++) {
        muchos[i] = (float)i / 4096.0f;
        vals[i] = (GANQuat){0, 0, 0, 1};
    }
    CHECK(GAN_Track(1, 1, GAN_CH_ROT, muchos, vals, 4096) == GAN_ERR_FULL);
    CHECK(GAN_Track(1, 1, GAN_CH_ROT, muchos, vals, 10) == GAN_OK);
    CHECK(GAN_ClipEnd() == 1);
    CHECK(GAN_ClipBegin("c3", 1.0f) == -1 && GAN_GetError() == GAN_ERR_FULL);

    CHECK(GAN_Play(0, true, 1) == 0);
    CHECK(GAN_Play(1, true, 1) == 1);
    CHECK(GAN_Play(0, true, 1) == -1 && GAN_GetError() == GAN_ERR_FULL);

    GAN_Shutdown();
}

static void test_coste(void) {
    GANConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    CHECK(GAN_Init(&cfg) == GAN_OK);

    char nombre[32];
    int prev = -1;
    for (int i = 0; i < 30; i++) {
        snprintf(nombre, sizeof nombre, "b%02d", i);
        GANHumanoid h = (i < 22) ? (GANHumanoid)i : GAN_H_NONE;
        prev = GAN_DefineBone(nombre, prev, h);
        CHECK(prev == i);
    }

    float* times = (float*)malloc(120 * sizeof(float));
    GANQuat* rots = (GANQuat*)malloc(120 * sizeof(GANQuat));
    for (int i = 0; i < 120; i++) {
        times[i] = i / 119.0f;
        rots[i] = quat_z((float)i / 119.0f);
    }
    for (int k = 0; k < 2; k++) {
        char cn[16];
        snprintf(cn, sizeof cn, "clip%d", k);
        int c = GAN_ClipBegin(cn, 1.0f);
        for (int i = 0; i < 30; i++)
            GAN_Track(c, i, GAN_CH_ROT, times, rots, 120);
        GAN_ClipEnd();
    }
    int s0 = GAN_Play(0, true, 1);
    CHECK(s0 == 0);
    CHECK(GAN_Play(1, true, 1) == 1);

    const int REPS = 1000;
    double t0 = now_ms();
    for (int i = 0; i < REPS; i++) GAN_Tick(1.0f / 60.0f);
    double ms = (now_ms() - t0) / REPS;
    printf("coste Tick (30 huesos, 2 samplers con 30 pistas de 120 keys) = "
           "%.4f ms\n",
           ms);
    CHECK(ms <= 0.05);

    free(times);
    free(rots);
    GAN_Shutdown();
}

static void test_reinit_limpio(void) {
    CHECK(GAN_Init(NULL) == GAN_OK);
    esqueleto();
    GAN_Init(NULL); /* re-init: sin estado viejo */
    CHECK(GAN_BoneCount() == 0);
    CHECK(GAN_BoneId("hips") == -1);
    GAN_Shutdown();
    CHECK(GAN_DefineBone("x", -1, GAN_H_NONE) == -1);
}

int main(void) {
    test_esqueleto();
    test_clip_sample();
    test_crossfade();
    test_composicion();
    test_lod();
    test_matematica_y_stats();
    test_presupuestos();
    test_coste();
    test_reinit_limpio();

    printf("\nganim oráculo: %d pasan, %d fallan\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
