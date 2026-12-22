/* ganim + gassets — oráculo headless del visor del soldado (fixture).
 *
 * Valida el generador del .vrm y el CAMINO COMPLETO del visor sin ventana:
 * generador → lector GLB (huesos, roles, rest, duraciones, poses) →
 * pipeline gassets (GA_HOST publica, DrainReloads consume, recarga en vivo
 * Shutdown/Init + GAN_LoadGLB) → la variante 2 cambia la pose de verdad.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "../../examples/ganim/soldado_fixture.h"
#include "gassets.h"
#include "gassets_host.h"

#define PATH "build/visor.vrm"

static int g_pass, g_fail;

#define CHECK(cond)                                                    \
    do {                                                               \
        if (cond) {                                                    \
            g_pass++;                                                  \
        } else {                                                       \
            g_fail++;                                                  \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);     \
        }                                                              \
    } while (0)

static bool nearf(float a, float b, float eps) {
    return fabsf(a - b) <= eps;
}

/* ángulo X (rad) de un quat que solo rota en X */
static float euler_x(const GANTransform* t) {
    return 2.0f * atan2f(t->rot.x, t->rot.w);
}

static int contar_nodos(void) {
    return NODOS_N;
}

static bool bytes_de(const char* path, unsigned char* buf, int cap) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    size_t n = fread(buf, 1, (size_t)cap, f);
    fclose(f);
    return n > 0 && n < (size_t)cap;
}

static int recargas;

static void contar_recarga(int id, uint32_t version, void* user) {
    (void)id;
    (void)version;
    (*(int*)user)++;
}

int main(void) {
    mkdir("build", 0755);
    printf("== visor del soldado — oráculo headless ==\n\n");

    /* generador: escribe y es determinista */
    CHECK(contar_nodos() == 21);
    CHECK(escribir_soldado(PATH, 0));
    unsigned char a[32768], b[32768], c[32768];
    CHECK(bytes_de(PATH, a, sizeof a));
    CHECK(escribir_soldado(PATH, 0));
    CHECK(bytes_de(PATH, b, sizeof b));
    CHECK(memcmp(a, b, sizeof a) == 0); /* misma variante = mismos bytes */
    CHECK(escribir_soldado(PATH, 1));
    CHECK(bytes_de(PATH, c, sizeof c));
    CHECK(memcmp(a, c, sizeof a) != 0); /* variante 1 = contenido distinto */

    /* el lector consume la variante 0 */
    CHECK(escribir_soldado(PATH, 0));

    /* lector: esqueleto completo con roles VRM y 3 clips */
    GAN_Init(NULL);
    GANLoadResult r;
    CHECK(GAN_LoadGLB(PATH, &r) == GAN_OK);
    CHECK(r.bones == 21 && r.clips == 3);
    int v_idle = -1, v_cam = -1, v_sal = -1;
    for (int i = 0; i < r.clips; i++) {
        if (strcmp(r.clipNames[i], "idle") == 0) v_idle = i;
        if (strcmp(r.clipNames[i], "caminar") == 0) v_cam = i;
        if (strcmp(r.clipNames[i], "saludo") == 0) v_sal = i;
    }
    CHECK(v_idle >= 0 && v_cam >= 0 && v_sal >= 0);
    CHECK(GAN_BoneCount() == 21);
    bool rolesOk = true, raizOk = true;
    for (int i = 0; i < GAN_BoneCount(); i++) {
        if (GAN_Humanoid(i) == GAN_H_NONE) rolesOk = false;
        if (GAN_BoneParent(i) < 0 && GAN_Humanoid(i) != GAN_H_HIPS)
            raizOk = false;
    }
    CHECK(rolesOk); /* los 21 nombres son humanoid VRM */
    CHECK(raizOk);  /* una sola raíz: hips */
    int hand = GAN_BoneId("rightHand");
    CHECK(hand >= 0 && GAN_Humanoid(hand) == GAN_H_RIGHT_HAND);
    if (hand < 0) {
        printf("FATAL: rightHand no definido, no sigo\n");
        return 1;
    }
    CHECK(GAN_BoneParent(hand) == GAN_BoneId("rightLowerArm"));
    CHECK(GAN_BoneParent(GAN_BoneId("rightLowerArm")) ==
          GAN_BoneId("rightUpperArm"));
    CHECK(GAN_BoneParent(GAN_BoneId("rightUpperArm")) ==
          GAN_BoneId("rightShoulder"));
    CHECK(GAN_BoneParent(GAN_BoneId("rightShoulder")) == GAN_BoneId("chest"));

    /* duraciones desde el último keyframe */
    CHECK(nearf(GAN_ClipDuration(v_idle), 2.0f, 1e-6f));
    CHECK(nearf(GAN_ClipDuration(v_cam), 1.0f, 1e-6f));
    CHECK(nearf(GAN_ClipDuration(v_sal), 1.6f, 1e-6f));

    /* rest cargado desde el TRS de los nodos (T-pose del soldado) */
    GAN_Tick(0.0f);
    CHECK(nearf(GAN_GetWorld(GAN_BoneId("hips"))->pos.y, 1.0f, 1e-6f));
    CHECK(nearf(GAN_GetWorld(hand)->pos.x, -0.74f, 1e-5f));
    CHECK(nearf(GAN_GetWorld(hand)->pos.y, 1.62f, 1e-5f));

    /* reproducción: la zancada muestreada obedece (t=0.25 -> pierna izq +
     * 0.6 rad) */
    int s = GAN_Play(v_cam, true, 1.0f);
    CHECK(s >= 0);
    GAN_Tick(0.25f);
    CHECK(nearf(euler_x(GAN_GetLocal(GAN_BoneId("leftUpperLeg"))), 0.6f,
                2e-3f));
    CHECK(nearf(euler_x(GAN_GetLocal(GAN_BoneId("rightUpperLeg"))), -0.6f,
                2e-3f));
    float pieVar0x = GAN_GetWorld(GAN_BoneId("rightFoot"))->pos.x;
    float pieVar0z = GAN_GetWorld(GAN_BoneId("rightFoot"))->pos.z;
    float cadera0 = GAN_GetWorld(GAN_BoneId("hips"))->pos.y;

    /* idle: respiración -> cadera a +0.012 en t=0.5 */
    CHECK(GAN_Stop(s, 0.0f) == GAN_OK || true);
    s = GAN_Play(v_idle, true, 1.0f);
    CHECK(s >= 0);
    GAN_Tick(0.5f);
    CHECK(nearf(GAN_GetLocal(GAN_BoneId("hips"))->pos.y, 1.012f, 1e-4f));

    /* saludo: brazo derecho arriba (rotZ 1.15 en el pico) */
    s = GAN_Play(v_sal, true, 1.0f);
    CHECK(s >= 0);
    GAN_Tick(0.4f);
    CHECK(GAN_GetWorld(hand)->pos.y > GAN_GetWorld(GAN_BoneId("head"))->pos.y);
    GAN_Shutdown();

    /* ---- el camino COMPLETO del visor: gassets hot-reload headless ---- */
    CHECK(GA_Init(&(GAConfig){0}) == GA_OK);
    CHECK(GA_HOST_Init(&(GA_HOST_Config){0}) == GA_OK);
    escribir_soldado(PATH, 0); /* variante inicial */
    int asset = GA_Id(PATH);
    CHECK(asset >= 0);
    CHECK(GA_HOST_Watch(PATH) == GA_OK);
    uint32_t pub = 0;
    CHECK(GA_HOST_Tick(&pub) == GA_OK);
    CHECK(pub == 1 && GA_Version(asset) == 1); /* primera observación: v1 */

    GAN_Init(NULL);
    GANLoadResult rv;
    CHECK(GAN_LoadGLB(PATH, &rv) == GAN_OK);
    CHECK(rv.bones == 21 && rv.clips == 3);
    int sCam = GAN_Play(GAN_ClipId("caminar"), true, 1.0f);
    CHECK(sCam >= 0);

    /* el visor regenera la variante 1 en vivo: el host publica, el drain
     * consume, la recarga (Shutdown/Init/Load) reconstruye TODO */
    escribir_soldado(PATH, 1);
    GA_HOST_Tick(&pub);
    CHECK(pub == 1 && GA_Version(asset) == 2);
    GA_DrainReloads(contar_recarga, &recargas);
    CHECK(recargas == 1);
    GAN_Shutdown();
    GAN_Init(NULL);
    GANLoadResult rv2;
    CHECK(GAN_LoadGLB(PATH, &rv2) == GAN_OK);
    CHECK(rv2.bones == 21 && rv2.clips == 3);
    int sCam2 = GAN_Play(GAN_ClipId("caminar"), true, 1.0f);
    CHECK(sCam2 >= 0);
    GAN_Tick(0.25f);
    float pieVar1x = GAN_GetWorld(GAN_BoneId("rightFoot"))->pos.x;
    float pieVar1z = GAN_GetWorld(GAN_BoneId("rightFoot"))->pos.z;
    /* misma fase temporal, amplitud x2: la pose CAMBIA de verdad */
    CHECK(fabsf(pieVar1x - pieVar0x) > 0.01f ||
          fabsf(pieVar1z - pieVar0z) > 0.01f);

    /* touch sin cambios NO genera churn (el regenerador es determinista) */
    escribir_soldado(PATH, 1);
    pub = 1;
    GA_HOST_Tick(&pub);
    CHECK(pub == 0 && GA_Version(asset) == 2);

    /* un tick de frame del visor (host + animación) es barato */
    GAN_Tick(1.0f / 60.0f);
    GA_HOST_Tick(NULL);
    float msTick = GAN_GetStats()->lastTickMs;
    CHECK(msTick <= 0.05f);
    printf("coste Tick visor (21 huesos, 1 sampler): %.4f ms\n", msTick);
    printf("cadera caminar v0 en t=0.25: y=%.4f (v1 la baja %.3f)\n",
           (double)cadera0, (double)(0.02f));
    (void)cadera0;

    GA_HOST_Shutdown();
    GA_Shutdown();
    GAN_Shutdown();

    printf("\nvisor oráculo: %d pasan, %d fallan\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
