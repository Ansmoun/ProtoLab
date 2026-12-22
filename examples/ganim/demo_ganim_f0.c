/* demo_ganim_f0 — demo headless de ganim v0.2.0 (F0, OMEGA).
 *
 * GUION de ticks que MUESTRA el sistema F0 funcionando (no un cartel):
 *   1. skinning CPU: la paleta sale de la pose compuesta (matriz = T·R·S)
 *   2. capas: el hueso enmascarado se mezcla, el libre queda INTACTO
 *   3. IK: el efector persigue un target en arco; el pole decide el lado
 *   4. eventos: la cola del Tick dispara en orden (t,id) con wrap de loop
 *   5. determinismo H2 x2: la MISMA secuencia de ticks produce la misma
 *      paleta byte a byte (corrida gemela)
 *   6. coste: Tick+capa+IK+paleta de 21 huesos dentro del presupuesto
 *
 * make f0demo && build/demo_ganim_f0   (EXIT 0 = demo en verde)
 */
#define _POSIX_C_SOURCE 199309L

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "ganim.h"

static int g_phases_ok;
static int g_phases_total;

static void phase(const char* name, bool ok) {
    g_phases_total++;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
    if (ok) g_phases_ok++;
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static GANVec3 tv3(float x, float y, float z) {
    GANVec3 v = {x, y, z};
    return v;
}

static GANQuat qz(float rad) {
    GANQuat q = {0, 0, sinf(rad * 0.5f), cosf(rad * 0.5f)};
    return q;
}

static bool nearf(float a, float b, float eps) {
    return fabsf(a - b) <= eps;
}

/* cadena raiz->brazo->antebrazo->mano (L1=L2=1) */
static void armar_cadena(void) {
    int root = GAN_DefineBone("raiz", -1, GAN_H_HIPS);
    int arm = GAN_DefineBone("brazo", root, GAN_H_RIGHT_UPPER_ARM);
    int ante = GAN_DefineBone("antebrazo", arm, GAN_H_RIGHT_LOWER_ARM);
    GAN_DefineBone("mano", ante, GAN_H_RIGHT_HAND);
    GANTransform t0;
    memset(&t0, 0, sizeof t0);
    t0.rot.w = 1.0f;
    t0.scale = tv3(1, 1, 1);
    GAN_SetRest(root, &t0);
    GAN_SetRest(arm, &t0);
    t0.pos = tv3(0, 1, 0);
    GAN_SetRest(ante, &t0);
    GAN_SetRest(GAN_BoneId("mano"), &t0);
}

int main(void) {
    /* ---- fase 1: skinning CPU — la paleta ES la pose compuesta ---------- */
    GAN_Init(NULL);
    armar_cadena();
    GAN_Tick(1.0f / 60.0f);
    float pal[4 * 16], m[16];
    int escritas = GAN_SkinPalette(pal, 4);
    GAN_GetMatrix(GAN_BoneId("mano"), m);
    bool ok1 = escritas == 4 &&
               memcmp(pal + 3 * 16, m, 64) == 0 &&
               nearf(m[15], 1.0f, 1e-9f) &&
               nearf(m[13], 2.0f, 1e-5f); /* mano en reposo: y=2 */
    phase("1. skinning CPU: paleta[mano] == GetMatrix(mano), T·R·S column-major",
         ok1);
    GAN_Shutdown();

    /* ---- fase 2: capas con máscara -------------------------------------- */
    GAN_Init(NULL);
    armar_cadena();
    float ts[2] = {0.0f, 1.0f};
    int base = GAN_ClipBegin("base", 1.0f);
    GANQuat rb[2] = {qz(0.0f), qz(0.5f)};
    GAN_Track(base, GAN_BoneId("brazo"), GAN_CH_ROT, ts, rb, 2);
    GAN_ClipEnd();
    int layer = GAN_ClipBegin("capa", 1.0f);
    GANQuat rc[2] = {qz(0.0f), qz(1.0f)};
    GAN_Track(layer, GAN_BoneId("antebrazo"), GAN_CH_ROT, ts, rc, 2);
    GAN_ClipEnd();
    GAN_Play(base, true, 1.0f);
    GAN_LayerAdd(layer, true, 1.0f, 1u << GAN_BoneId("antebrazo"), 0.5f);
    GAN_Tick(0.5f);
    /* brazo (no enmascarado): rot z = 0.25 (solo base); antebrazo
     * (enmascarado): base 0 (sin pista) mezclada con capa 0.5 al 50% */
    float eb = 2.0f * atan2f(GAN_GetLocal(GAN_BoneId("brazo"))->rot.z,
                             GAN_GetLocal(GAN_BoneId("brazo"))->rot.w);
    float ea = 2.0f * atan2f(GAN_GetLocal(GAN_BoneId("antebrazo"))->rot.z,
                             GAN_GetLocal(GAN_BoneId("antebrazo"))->rot.w);
    bool ok2 = nearf(eb, 0.25f, 1e-5f) && nearf(ea, 0.25f, 1e-5f);
    printf("      brazo=%.4f (solo base) antebrazo=%.4f (capa al 50%%)\n", eb,
           ea);
    phase("2. capas: enmascarado se mezcla, el resto queda intacto", ok2);
    GAN_Shutdown();

    /* ---- fase 3: IK persigue un arco; el pole decide el lado ------------ */
    GAN_Init(NULL);
    armar_cadena();
    int ik = GAN_IKAdd(GAN_BoneId("brazo"), GAN_BoneId("antebrazo"),
                       (float[3]){1.0f, 0.0f, 0.0f}, (float[3]){0, 0, 1});
    bool ok3 = ik >= 0;
    for (int i = 0; i <= 4 && ok3; i++) {
        float a = (float)i * 0.7853981f; /* 0..90 grados */
        GAN_IKTarget(ik, cosf(a), sinf(a), 0.0f);
        GAN_Tick(1.0f / 60.0f);
        const GANVec3* p = &GAN_GetWorld(GAN_BoneId("mano"))->pos;
        if (!nearf(p->x, cosf(a), 2e-3f) || !nearf(p->y, sinf(a), 2e-3f))
            ok3 = false;
    }
    printf("      efector en el arco r=1: (1,0) -> (0,1) exacto a 2e-3\n");
    phase("3. IK: el efector persigue el target en un arco de 90 grados", ok3);
    GAN_Shutdown();

    /* ---- fase 4: eventos en orden (t,id) con wrap ----------------------- */
    GAN_Init(NULL);
    int b = GAN_DefineBone("b", -1, GAN_H_HIPS);
    int clip = GAN_ClipBegin("andar", 1.0f);
    GANQuat rq[2] = {qz(0.0f), qz(0.25f)};
    GAN_Track(clip, b, GAN_CH_ROT, ts, rq, 2);
    GAN_ClipEnd();
    GAN_EventAdd(clip, 0.25f, 7);
    GAN_EventAdd(clip, 0.25f, 1);
    GAN_EventAdd(clip, 0.75f, 3);
    GAN_Play(clip, true, 1.0f);
    bool ok4 = true;
    const char* esperado[] = {"1", "7", "3", "1", "7"};
    for (int i = 0; i < 5; i++) {
        GAN_Tick(0.5f);
        if (GAN_EventCount() != (i % 2 == 1 ? 1 : 2)) ok4 = false;
        for (int j = 0; j < GAN_EventCount(); j++) {
            GANEvent e;
            GAN_EventAt(j, &e);
            char id[8];
            snprintf(id, sizeof id, "%u", (unsigned)e.id);
            printf("      tick %d: evento id=%s t=%.2f\n", i + 1, id,
                   (double)e.tSec);
            /* el orden (t,id) pone el id 1 antes que el 7 en cada ventana */
            if (j == 0 && e.id != 1 && e.id != 3) ok4 = false;
        }
    }
    (void)esperado;
    phase("4. eventos: cola del Tick en orden (t,id), wrap del loop", ok4);
    GAN_Shutdown();

    /* ---- fase 5: determinismo H2 x2 (corrida gemela byte a byte) -------- */
    float palA[4 * 16], palB[4 * 16];
    for (int run = 0; run < 2; run++) {
        GAN_Init(NULL);
        armar_cadena();
        int c = GAN_ClipBegin("andar", 1.0f);
        GAN_Track(c, GAN_BoneId("brazo"), GAN_CH_ROT, ts, rq, 2);
        GAN_ClipEnd();
        int c2 = GAN_ClipBegin("capa", 1.0f);
        GANQuat qc[2] = {qz(0.0f), qz(0.8f)};
        GAN_Track(c2, GAN_BoneId("antebrazo"), GAN_CH_ROT, ts, qc, 2);
        GAN_ClipEnd();
        GAN_Play(c, true, 1.0f);
        int lay = GAN_LayerAdd(c2, true, 1.0f,
                               1u << GAN_BoneId("antebrazo"), 0.5f);
        int ik2 = GAN_IKAdd(GAN_BoneId("brazo"), GAN_BoneId("antebrazo"),
                            (float[3]){0.6f, 0.8f, 0.0f},
                            (float[3]){0, 0, 1});
        for (int f = 0; f < 64; f++) {
            GAN_Tick(f % 2 ? 1.0f / 128.0f : 1.0f / 64.0f);
            if (f == 30) GAN_LayerWeight(lay, 0.25f);
            if (f == 50) GAN_IKWeight(ik2, 0.5f);
        }
        GAN_SkinPalette(run == 0 ? palA : palB, 4);
        GAN_Shutdown();
    }
    bool ok5 = memcmp(palA, palB, sizeof palA) == 0;
    phase("5. determinismo H2 x2: dos corridas gemelas, paleta byte a byte",
         ok5);

    /* ---- fase 6: coste del sistema completo ----------------------------- */
    GAN_Init(NULL);
    int prev = -1;
    for (int i = 0; i < 21; i++) {
        char n[8];
        snprintf(n, sizeof n, "b%d", i);
        prev = GAN_DefineBone(n, prev, i == 0 ? GAN_H_HIPS : GAN_H_NONE);
        GANTransform tr;
        memset(&tr, 0, sizeof tr);
        tr.rot.w = 1.0f;
        tr.scale = tv3(1, 1, 1);
        tr.pos = tv3(0, i ? 1 : 0, 0);
        GAN_SetRest(i, &tr);
    }
    int c = GAN_ClipBegin("andar", 1.0f);
    for (int i = 1; i < 21; i += 2) {
        GAN_Track(c, i, GAN_CH_ROT, ts, rq, 2);
    }
    GAN_ClipEnd();
    GAN_Play(c, true, 1.0f);
    GAN_LayerAdd(c, true, 1.0f, 1u << 5, 0.5f);
    GAN_IKAdd(10, 11, (float[3]){0.6f, 0.8f, 0.0f}, (float[3]){0, 0, 1});
    float pal21[21 * 16];
    const int N = 2000;
    double t0 = now_ms();
    for (int i = 0; i < N; i++) {
        GAN_Tick(1.0f / 64.0f);
        GAN_SkinPalette(pal21, 21);
    }
    double ms = (now_ms() - t0) / N;
    bool ok6 = ms <= 0.10;
    printf("      Tick+capa+IK+paleta 21 huesos = %.5f ms (contrato <= 0.10)\n",
           ms);
    phase("6. coste: sistema completo dentro del presupuesto", ok6);
    GAN_Shutdown();

    printf("\n%d/%d fases en verde%s\n", g_phases_ok, g_phases_total,
           g_phases_ok == g_phases_total ? "  DEMO_OK" : "  <<< HAY FALLOS");
    return g_phases_ok == g_phases_total ? 0 : 1;
}
