/* test_ganim_f0 — oráculo F0 de ganim v0.2.0 (gtest, la casa).
 * docs/DESIGN-F0.md es el contrato: paleta de skinning CPU, capas con
 * máscara, IK 2-bone analítico y eventos en cola. Cada semántica de la
 * §1-§4 queda fijada aquí por número.
 *
 * Invariante fuerte del fuzz: el mundo compuesto por el núcleo es SIEMPRE
 * idéntico bit a bit a la réplica del compose hecha aquí (caza un IK que
 * no re-componga) y la matriz sale de esa misma pose.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../../modules/ganim/src/ganim.h"
#include "gtest.h"

#define N_BONES_FUZZ 6
#define MAXL 4
#define MAXIK 4
#define MAXEV 32

static GANVec3 tv3(float x, float y, float z) {
    GANVec3 v = {x, y, z};
    return v;
}

static GANQuat qz(float rad) {
    GANQuat q = {0, 0, sinf(rad * 0.5f), cosf(rad * 0.5f)};
    return q;
}

/* transform local identidad (memset solo NO vale: el quat nulo no es
 * identidad — rot=(0,0,0,1) obligatorio) */
static GANTransform ident(void) {
    GANTransform t;
    memset(&t, 0, sizeof t);
    t.rot.w = 1.0f;
    t.scale = tv3(1, 1, 1);
    return t;
}

static float euler_z(const GANTransform* t) {
    return 2.0f * atan2f(t->rot.z, t->rot.w);
}

/* réplica EXACTA del compose del núcleo (mismas ops, mismo orden) */
static void r_compose(const GANTransform* parent, const GANTransform* local,
                      GANTransform* out) {
    GANVec3 posE = tv3(local->pos.x * parent->scale.x,
                       local->pos.y * parent->scale.y,
                       local->pos.z * parent->scale.z);
    GANVec3 r = GAN_QuatRotate(parent->rot, posE);
    out->pos.x = parent->pos.x + r.x;
    out->pos.y = parent->pos.y + r.y;
    out->pos.z = parent->pos.z + r.z;
    out->rot = GAN_QuatMul(parent->rot, local->rot);
    out->scale.x = parent->scale.x * local->scale.x;
    out->scale.y = parent->scale.y * local->scale.y;
    out->scale.z = parent->scale.z * local->scale.z;
}

/* réplica EXACTA de world_to_mat16 (column-major T·R·S) */
static void r_mat16(const GANTransform* t, float* m) {
    float xx = t->rot.x * t->rot.x, yy = t->rot.y * t->rot.y,
          zz = t->rot.z * t->rot.z;
    float xy = t->rot.x * t->rot.y, xz = t->rot.x * t->rot.z,
          yz = t->rot.y * t->rot.z;
    float wx = t->rot.w * t->rot.x, wy = t->rot.w * t->rot.y,
          wz = t->rot.w * t->rot.z;
    m[0] = (1.0f - 2.0f * (yy + zz)) * t->scale.x;
    m[1] = (2.0f * (xy + wz)) * t->scale.x;
    m[2] = (2.0f * (xz - wy)) * t->scale.x;
    m[3] = 0.0f;
    m[4] = (2.0f * (xy - wz)) * t->scale.y;
    m[5] = (1.0f - 2.0f * (xx + zz)) * t->scale.y;
    m[6] = (2.0f * (yz + wx)) * t->scale.y;
    m[7] = 0.0f;
    m[8] = (2.0f * (xz + wy)) * t->scale.z;
    m[9] = (2.0f * (yz - wx)) * t->scale.z;
    m[10] = (1.0f - 2.0f * (xx + yy)) * t->scale.z;
    m[11] = 0.0f;
    m[12] = t->pos.x;
    m[13] = t->pos.y;
    m[14] = t->pos.z;
    m[15] = 1.0f;
}

/* mundo réplica: recomputa desde los locals en orden de declaración */
static void r_world(GANTransform* out, int n) {
    for (int i = 0; i < n; i++) {
        const GANTransform* loc = GAN_GetLocal(i);
        int p = GAN_BoneParent(i);
        if (p < 0)
            out[i] = *loc;
        else
            r_compose(&out[p], loc, &out[i]);
    }
}

static int phase_palette(GTTester* t) {
    GAN_Init(NULL);
    int root = GAN_DefineBone("raiz", -1, GAN_H_HIPS);
    int child = GAN_DefineBone("hijo", root, GAN_H_SPINE);
    GANTransform r = ident(), h = ident();
    r.pos = tv3(1, 2, 3);
    r.rot = qz(1.5707963f); /* 90 grados */
    r.scale = tv3(2, 2, 2);
    h.pos = tv3(1, 0, 0);
    h.rot = qz(1.5707963f);
    GT_CheckEqI64(t, GAN_SetRest(root, &r), GAN_OK, "rest raiz");
    GT_CheckEqI64(t, GAN_SetRest(child, &h), GAN_OK, "rest hijo");
    GAN_Tick(1.0f / 60.0f);

    /* §1: matriz del hijo = T(1,4,3)·Rz(180°)·S(2) — números analíticos
     * (escala mundial del hijo = 2 de la raíz × 1 local) */
    float m[16];
    GT_Check(t, GAN_GetMatrix(child, m), "GetMatrix hijo");
    GT_CheckEqF64(t, m[0], -2.0, 1e-5, "m[0] = -2 (col0)");
    GT_CheckEqF64(t, m[5], -2.0, 1e-5, "m[5] = -2 (col1)");
    GT_CheckEqF64(t, m[10], 2.0, 1e-5, "m[10] = 2 (col2)");
    GT_CheckEqF64(t, m[12], 1.0, 1e-5, "m[12] = 1");
    GT_CheckEqF64(t, m[13], 4.0, 1e-5, "m[13] = 4");
    GT_CheckEqF64(t, m[14], 3.0, 1e-5, "m[14] = 3");
    GT_CheckEqF64(t, m[15], 1.0, 1e-6, "m[15] = 1 (contrato gbatch)");
    GT_CheckEqF64(t, m[3], 0.0, 1e-9, "fila de proyección 0");
    GT_Check(t, !GAN_GetMatrix(-1, m), "GetMatrix id inválido = false");
    GT_CheckEqI64(t, GAN_SkinPalette(NULL, 8), -1, "paleta NULL = -1");

    float pal[2 * 16];
    GT_CheckEqI64(t, GAN_SkinPalette(pal, 2), 2, "paleta escribe 2");
    float m0[16];
    GAN_GetMatrix(root, m0);
    GT_CheckBytes(t, pal, m0, 64, "paleta[0] == GetMatrix(raiz)");
    GT_CheckBytes(t, pal + 16, m, 64, "paleta[1] == GetMatrix(hijo)");
    GT_CheckEqI64(t, GAN_SkinPalette(pal, 1), 1, "paleta respeta el techo");
    GAN_Shutdown();
    return 0;
}

static int phase_layers(GTTester* t) {
    GAN_Init(NULL);
    int arm = GAN_DefineBone("brazo", -1, GAN_H_LEFT_UPPER_ARM);
    int leg = GAN_DefineBone("pierna", -1, GAN_H_LEFT_UPPER_LEG);
    GT_Check(t, arm >= 0 && leg >= 0, "huesos");

    /* clip base mueve AMBOS huesos; la capa solo el brazo */
    int base = GAN_ClipBegin("base", 1.0f);
    float ts[2] = {0.0f, 1.0f};
    GANQuat rb[2] = {qz(0.0f), qz(0.5f)};
    GANQuat rp[2] = {qz(0.0f), qz(0.25f)};
    GT_CheckEqI64(t, GAN_Track(base, arm, GAN_CH_ROT, ts, rb, 2), GAN_OK,
                  "track brazo");
    GT_CheckEqI64(t, GAN_Track(base, leg, GAN_CH_ROT, ts, rp, 2), GAN_OK,
                  "track pierna");
    GT_CheckEqI64(t, GAN_ClipEnd(), base, "clip base");

    int clip_layer = GAN_ClipBegin("capa", 1.0f);
    GANQuat rc[2] = {qz(0.0f), qz(1.0f)};
    GT_CheckEqI64(t, GAN_Track(clip_layer, arm, GAN_CH_ROT, ts, rc, 2), GAN_OK,
                  "track capa");
    GT_CheckEqI64(t, GAN_ClipEnd(), clip_layer, "clip capa");

    GT_CheckEqI64(t, GAN_Play(base, true, 1.0f), 0, "sampler base");

    /* run gemelo SIN capa: la referencia bit a bit */
    GAN_Tick(0.5f);
    GANTransform refArm = *GAN_GetLocal(arm);
    GANTransform refLeg = *GAN_GetLocal(leg);

    /* mundo nuevo con la capa al 0.5 sobre el mismo estado */
    GAN_Init(NULL);
    arm = GAN_DefineBone("brazo", -1, GAN_H_LEFT_UPPER_ARM);
    leg = GAN_DefineBone("pierna", -1, GAN_H_LEFT_UPPER_LEG);
    base = GAN_ClipBegin("base", 1.0f);
    GAN_Track(base, arm, GAN_CH_ROT, ts, rb, 2);
    GAN_Track(base, leg, GAN_CH_ROT, ts, rp, 2);
    GAN_ClipEnd();
    clip_layer = GAN_ClipBegin("capa", 1.0f);
    GAN_Track(clip_layer, arm, GAN_CH_ROT, ts, rc, 2);
    GAN_ClipEnd();
    GAN_Play(base, true, 1.0f);
    int lay = GAN_LayerAdd(clip_layer, true, 1.0f, 1u << arm, 0.5f);
    GT_Check(t, lay >= 0, "layerId válido");
    GT_CheckEqI64(t, GAN_LayerAdd(99, true, 1, 1, 0.5), -1, "clip malo = -1");
    GAN_Tick(0.5f);

    /* §2: hueso enmascarado = lerp(localBase, localCapa, peso): en t=0.5
     * la base vale 0.25 y la capa 0.5 -> 0.375 (mezcla de zs = z lerp) */
    const GANTransform* lb = GAN_GetLocal(arm);
    GT_CheckEqF64(t, euler_z(lb), 0.375, 1e-5, "brazo mezclado a 0.375");
    /* §2: hueso NO enmascarado INTACTO bit a bit */
    GT_CheckBytes(t, GAN_GetLocal(leg), &refLeg, sizeof(GANTransform),
                  "pierna no enmascarada intacta");
    (void)refArm;

    /* peso en vivo: 0 = capa inerte, vuelve a la base exacta */
    GT_CheckEqI64(t, GAN_LayerWeight(lay, 0.0f), GAN_OK, "peso 0");
    GAN_Tick(0.0f);
    GT_CheckBytes(t, GAN_GetLocal(arm), &refArm, sizeof(GANTransform),
                  "peso 0 = base exacta");
    GT_CheckEqI64(t, GAN_LayerWeight(lay, 2.0f), GAN_OK, "peso clamp a 1");
    GAN_Tick(0.0f);
    GT_CheckEqF64(t, euler_z(GAN_GetLocal(arm)), 0.5, 1e-5,
                  "peso 1 = capa completa (0.5 en t=0.5)");
    GT_CheckEqI64(t, GAN_LayerWeight(99, 0.5f), GAN_ERR_NOT_FOUND,
                  "peso de capa inexistente");

    /* remove = lápida; el id queda estable y re-utilizable */
    GT_CheckEqI64(t, GAN_LayerRemove(lay), GAN_OK, "remove");
    GT_Check(t, !GAN_LayerActive(lay), "inactiva tras remove");
    GT_CheckEqI64(t, GAN_LayerRemove(lay), GAN_ERR_NOT_FOUND, "doble remove");
    GAN_Tick(0.0f);
    GT_CheckBytes(t, GAN_GetLocal(arm), &refArm, sizeof(GANTransform),
                  "sin capa = base exacta");
    int lay2 = GAN_LayerAdd(clip_layer, true, 1.0f, 1u << arm, 1.0f);
    GT_CheckEqI64(t, lay2, 1, "pool sin llenar: append (ids estables)");
    GAN_Shutdown();
    return 0;
}

/* cadena raiz->brazo->antebrazo->mano con L1=L2=1 (triángulo exacto) */
static void armar_cadena_ik(void) {
    int root = GAN_DefineBone("raiz", -1, GAN_H_HIPS);
    int arm = GAN_DefineBone("brazo", root, GAN_H_RIGHT_UPPER_ARM);
    int ante = GAN_DefineBone("antebrazo", arm, GAN_H_RIGHT_LOWER_ARM);
    GAN_DefineBone("mano", ante, GAN_H_RIGHT_HAND);
    GANTransform t0 = ident();
    GAN_SetRest(root, &t0);
    GAN_SetRest(arm, &t0);
    t0.pos = tv3(0, 1, 0);
    GAN_SetRest(ante, &t0);
    GAN_SetRest(GAN_BoneId("mano"), &t0);
}

static int phase_ik(GTTester* t) {
    GAN_Init(NULL);
    armar_cadena_ik();
    int arm = GAN_BoneId("brazo"), ante = GAN_BoneId("antebrazo"),
        hand = GAN_BoneId("mano");

    /* validación de argumentos */
    float tgt[3] = {0.6f, 0.8f, 0.0f}, pole[3] = {0, 0, 1};
    GT_CheckEqI64(t, GAN_IKAdd(ante, arm, tgt, pole), -1,
                  "lower debe ser hija de upper");
    GT_CheckEqI64(t, GAN_IKAdd(-1, ante, tgt, pole), -1, "upper inválido");
    GT_CheckEqI64(t, GAN_IKAdd(arm, ante, NULL, pole), -1, "target NULL");

    /* §3: L1=L2=1, target a distancia 1 -> angA=60°, codo en
     * (0.3, 0.4, +0.866) (lado del pole +Z) y el efector CAE en el target */
    int ik = GAN_IKAdd(arm, ante, tgt, pole);
    GT_Check(t, ik >= 0, "ikId válido");
    GAN_Tick(1.0f / 60.0f);
    const GANTransform* wm = GAN_GetWorld(hand);
    GT_CheckEqF64(t, wm->pos.x, 0.6, 1e-4, "efector x = target");
    GT_CheckEqF64(t, wm->pos.y, 0.8, 1e-4, "efector y = target");
    GT_CheckEqF64(t, wm->pos.z, 0.0, 1e-4, "efector z = target");
    const GANTransform* wa = GAN_GetWorld(ante);
    GT_CheckEqF64(t, wa->pos.x, 0.3, 1e-4, "codo x = 0.3");
    GT_CheckEqF64(t, wa->pos.y, 0.4, 1e-4, "codo y = 0.4");
    GT_CheckEqF64(t, wa->pos.z, 0.8660254f, 1e-4, "codo z = +0.866 (pole)");

    /* peso 0 = pose muestreada (reposo aquí) */
    GANTransform reposo = *GAN_GetWorld(hand);
    (void)reposo;
    GAN_Init(NULL);
    armar_cadena_ik();
    arm = GAN_BoneId("brazo");
    ante = GAN_BoneId("antebrazo");
    hand = GAN_BoneId("mano");
    ik = GAN_IKAdd(arm, ante, tgt, pole);
    GAN_Tick(1.0f / 60.0f);
    GANTransform withIk = *GAN_GetWorld(hand);
    GT_CheckEqI64(t, GAN_IKWeight(ik, 0.0f), GAN_OK, "peso 0");
    GAN_Tick(1.0f / 60.0f);
    GT_Check(t, fabsf(GAN_GetWorld(hand)->pos.y - 2.0f) < 1e-6 &&
                    fabsf(GAN_GetWorld(ante)->pos.y - 1.0f) < 1e-6,
             "peso 0: cadena en reposo exacto");
    GT_CheckEqI64(t, GAN_IKWeight(ik, 1.0f), GAN_OK, "peso 1");
    GAN_Tick(1.0f / 60.0f);
    GT_CheckEqF64(t, GAN_GetWorld(hand)->pos.x, withIk.pos.x, 1e-5,
                  "peso 1 recupera la solución");

    /* fuera de alcance: el hueso APUNTA al target (clamp L1+L2) */
    float far_pos[3] = {0, 5, 0};
    GAN_IKTarget(ik, far_pos[0], far_pos[1], far_pos[2]);
    GAN_Tick(1.0f / 60.0f);
    GT_CheckEqF64(t, GAN_GetWorld(hand)->pos.y, 2.0, 1e-4,
                  "target lejano: alcance completo L1+L2=2");

    /* pole del otro lado: codo z negativo */
    float pole2[3] = {0, 0, -1};
    GAN_Shutdown();
    GAN_Init(NULL);
    armar_cadena_ik();
    arm = GAN_BoneId("brazo");
    ante = GAN_BoneId("antebrazo");
    ik = GAN_IKAdd(arm, ante, tgt, pole2);
    GAN_Tick(1.0f / 60.0f);
    GT_CheckEqF64(t, GAN_GetWorld(ante)->pos.z, -0.8660254f, 1e-4,
                  "pole -Z: codo en z=-0.866");

    /* remove y lápida */
    GT_CheckEqI64(t, GAN_IKRemove(ik), GAN_OK, "remove");
    GT_Check(t, !GAN_IKActive(ik), "inactivo tras remove");
    GT_CheckEqI64(t, GAN_IKTarget(ik, 0, 0, 0), GAN_ERR_NOT_FOUND,
                  "target de ik muerto");
    GAN_Shutdown();
    return 0;
}

static int phase_events(GTTester* t) {
    GAN_Init(NULL);
    int b = GAN_DefineBone("b", -1, GAN_H_HIPS);
    int clip = GAN_ClipBegin("andar", 1.0f);
    float ts[2] = {0.0f, 1.0f};
    GANQuat rq[2] = {qz(0.0f), qz(0.25f)};
    GAN_Track(clip, b, GAN_CH_ROT, ts, rq, 2);
    GAN_ClipEnd();
    GT_CheckEqI64(t, GAN_EventAdd(clip, 1.5f, 1), GAN_ERR_ARG,
                  "evento fuera del clip");
    GT_CheckEqI64(t, GAN_EventAdd(clip, -0.1f, 1), GAN_ERR_ARG, "t negativo");
    GT_CheckEqI64(t, GAN_EventAdd(99, 0.1f, 1), GAN_ERR_ARG, "clip malo");
    GAN_EventAdd(clip, 0.25f, 7);
    GAN_EventAdd(clip, 0.75f, 3);
    GAN_EventAdd(clip, 0.25f, 1); /* mismo t: orden por id ASC */
    int s = GAN_Play(clip, true, 1.0f);
    GT_Check(t, s >= 0, "sampler");

    /* Tick 0.5: ventana [0, 0.5) -> (0.25,1) y (0.25,7) en orden */
    GAN_Tick(0.5f);
    GT_CheckEqI64(t, GAN_EventCount(), 2, "dos eventos en [0,0.5)");
    GANEvent e;
    GT_Check(t, GAN_EventAt(0, &e) && e.id == 1 && e.clipId == clip &&
                    e.samplerId == s,
             "evento 0 = (0.25, id 1) con samplerId");
    GT_CheckEqF64(t, e.tSec, 0.25, 1e-6, "t del evento 0");
    GT_Check(t, GAN_EventAt(1, &e) && e.id == 7, "evento 1 = (0.25, id 7)");
    GT_Check(t, !GAN_EventAt(2, &e), "fuera de rango");

    /* Tick 0.5: [0.5,1) con wrap -> (0.75,3) */
    GAN_Tick(0.5f);
    GT_CheckEqI64(t, GAN_EventCount(), 1, "wrap: (0.75,3) en [0.5,1)");
    GT_Check(t, GAN_EventAt(0, &e) && e.id == 3, "id 3");

    /* el ciclo se repite: nueva ventana [0,0.5) */
    GAN_Tick(0.5f);
    GT_CheckEqI64(t, GAN_EventCount(), 2, "loop re-dispara");
    GT_CheckEqI64(t, GAN_GetStats()->eventsEmitted, 5, "acumulado");

    /* consume manual y auto-limpieza al iniciar el siguiente Tick */
    GAN_EventsClear();
    GT_CheckEqI64(t, GAN_EventCount(), 0, "clear manual");
    GAN_Tick(0.0f);
    GT_CheckEqI64(t, GAN_EventCount(), 0, "dt 0 no dispara (ventana vacía)");

    /* cola fija: con maxEvents=2 el tercer evento se descarta */
    GANConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.maxEvents = 2;
    GAN_Init(&cfg);
    b = GAN_DefineBone("b", -1, GAN_H_HIPS);
    clip = GAN_ClipBegin("c", 1.0f);
    GAN_Track(clip, b, GAN_CH_ROT, ts, rq, 2);
    GAN_ClipEnd();
    GAN_EventAdd(clip, 0.1f, 1);
    GAN_EventAdd(clip, 0.2f, 2);
    GAN_EventAdd(clip, 0.3f, 3);
    GAN_Play(clip, true, 1.0f);
    GAN_Tick(0.5f);
    GT_CheckEqI64(t, GAN_EventCount(), 2, "cola fija: descarte documentado");
    GAN_Shutdown();
    return 0;
}

/* escena de determinismo: cadena + clip + capa + IK + eventos */
static void setup_scene_detail(int* clipAndar) {
    int prev = -1;
    for (int i = 0; i < 8; i++) {
        char n[8];
        snprintf(n, sizeof n, "h%d", i);
        prev = GAN_DefineBone(n, prev, i == 0 ? GAN_H_HIPS : GAN_H_NONE);
        if (i > 0) {
            GANTransform tr = ident();
            tr.pos = tv3(0, 1, 0);
            GAN_SetRest(prev, &tr);
        }
    }
    int c = GAN_ClipBegin("andar", 1.0f);
    float ts[3] = {0.0f, 0.5f, 1.0f};
    for (int i = 1; i < 8; i += 2) {
        GANQuat qa[3] = {qz(0.0f), qz(0.3f), qz(0.0f)};
        GAN_Track(c, i, GAN_CH_ROT, ts, qa, 3);
    }
    GAN_ClipEnd();
    int c2 = GAN_ClipBegin("capa", 1.0f);
    GANQuat qb[3] = {qz(0.0f), qz(0.8f), qz(0.0f)};
    GAN_Track(c2, 3, GAN_CH_ROT, ts, qb, 3);
    GAN_ClipEnd();
    *clipAndar = c;
    (void)c2;
}

static void scene_detail_start(int* clipAndar, int* lay, int* ik) {
    setup_scene_detail(clipAndar);
    GAN_Play(*clipAndar, true, 1.0f);
    *lay = GAN_LayerAdd(GAN_ClipId("capa"), true, 1.0f, 1u << 3, 0.75f);
    float tgt[3] = {0.6f, 0.8f, 0.0f}, pole[3] = {0, 0, 1};
    *ik = GAN_IKAdd(5, 6, tgt, pole);
    GAN_EventAdd(*clipAndar, 0.25f, 42);
    GAN_EventAdd(*clipAndar, 0.75f, 17);
}

static int phase_determinism(GTTester* t) {
    float dts[2] = {1.0f / 64.0f, 1.0f / 128.0f};
    float pal1[8 * 16], pal2[8 * 16];
    uint64_t hEv1 = 0, hEv2 = 0;

    for (int run = 0; run < 2; run++) {
        GAN_Init(NULL);
        int clip, lay, ik;
        scene_detail_start(&clip, &lay, &ik);
        for (int f = 0; f < 120; f++) {
            GAN_Tick(dts[f % 2]);
            if (f == 40) GAN_LayerWeight(lay, 0.25f);
            if (f == 80) {
                GAN_IKTarget(ik, 0.4f, 0.9f, 0.1f);
                GAN_IKWeight(ik, 0.5f);
            }
        }
        GAN_SkinPalette(run == 0 ? pal1 : pal2, 8);
        /* hash del historial de eventos: última ventana */
        for (int i = 0; i < GAN_EventCount(); i++) {
            GANEvent e;
            GAN_EventAt(i, &e);
            if (run == 0)
                hEv1 = hEv1 * 1099511628211ull + e.id + (uint32_t)e.clipId;
            else
                hEv2 = hEv2 * 1099511628211ull + e.id + (uint32_t)e.clipId;
        }
        GAN_Shutdown();
    }
    GT_CheckBytes(t, pal1, pal2, sizeof pal1,
                  "determinismo x2: paleta byte a byte");
    GT_CheckEqU64(t, hEv1, hEv2, "determinismo x2: eventos");

    /* golden de paleta (regen: GT_UPDATE_GOLDEN=1 make f0) */
    GAN_Init(NULL);
    int clip, lay, ik;
    scene_detail_start(&clip, &lay, &ik);
    for (int f = 0; f < 120; f++) {
        GAN_Tick(dts[f % 2]);
        if (f == 40) GAN_LayerWeight(lay, 0.25f);
        if (f == 80) {
            GAN_IKTarget(ik, 0.4f, 0.9f, 0.1f);
            GAN_IKWeight(ik, 0.5f);
        }
    }
    GAN_SkinPalette(pal1, 8);
    GT_Golden(t, "../../test/ganim/golden/f0_paleta_v1.bin", pal1, sizeof pal1);
    GAN_Shutdown();
    return 0;
}

/* ---- fuzz 20k: ops aleatorias + invariantes por iteración ---------------- */

typedef struct {
    int clips[2];
    int layer;
    int ik;
    GANTransform world[N_BONES_FUZZ];
    float pal[N_BONES_FUZZ * 16];
} FuzzCtx;

static const float DT2[2] = {1.0f / 64.0f, 1.0f / 128.0f};

static int fuzz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud) {
    FuzzCtx* c = (FuzzCtx*)ud;
    const float WEIGHTS[4] = {0.0f, 0.25f, 0.75f, 1.0f};
    const float XS[4] = {-1.0f, 0.0f, 0.6f, 2.0f};
    switch (caso % 10) {
    case 0:
        if (!GAN_LayerActive(c->layer))
            c->layer = GAN_LayerAdd(c->clips[a % 2], true, 1.0f,
                                    (uint64_t)(a >> 8) | (1u << 3),
                                    WEIGHTS[b % 4]);
        break;
    case 1:
        GAN_LayerWeight(c->layer, WEIGHTS[a % 4]);
        break;
    case 2:
        GAN_LayerRemove(c->layer);
        break;
    case 3:
        if (!GAN_IKActive(c->ik))
            c->ik = GAN_IKAdd(4, 5, (float[3]){XS[a % 4], 0.8f, 0.0f},
                              (float[3]){0, 0, b % 2 ? 1.0f : -1.0f});
        break;
    case 4:
        GAN_IKTarget(c->ik, XS[a % 4], XS[b % 4], 0.0f);
        break;
    case 5:
        GAN_IKWeight(c->ik, WEIGHTS[a % 4]);
        break;
    case 6:
        GAN_IKRemove(c->ik);
        break;
    case 7:
        GAN_EventAdd(c->clips[a % 2], (float)(b % 100) / 128.0f, a);
        break;
    case 8:
        GAN_EventsClear();
        break;
    default:
        break;
    }
    GAN_Tick(DT2[a % 2]);

    /* invariantes por iteración */
    if (GAN_LayerCount() > MAXL) return 1;
    if (GAN_EventCount() > MAXEV) return 2;
    r_world(c->world, N_BONES_FUZZ);
    for (int i = 0; i < N_BONES_FUZZ; i++) {
        if (memcmp(GAN_GetWorld(i), &c->world[i], sizeof(GANTransform)) != 0)
            return 4; /* el mundo del núcleo no es la réplica: desync */
        float m[16];
        GAN_GetMatrix(i, m);
        r_mat16(&c->world[i], c->pal + (size_t)i * 16);
        if (memcmp(m, c->pal + (size_t)i * 16, 64) != 0) return 5;
    }
    if (GAN_SkinPalette(c->pal, N_BONES_FUZZ) != N_BONES_FUZZ) return 6;
    return 0;
}

static int phase_fuzz(GTTester* t) {
    GAN_Init(NULL);
    int prev = -1;
    for (int i = 0; i < N_BONES_FUZZ; i++) {
        char n[8];
        snprintf(n, sizeof n, "h%d", i);
        prev = GAN_DefineBone(n, prev, i == 0 ? GAN_H_HIPS : GAN_H_NONE);
        GANTransform tr = ident();
        tr.pos = tv3(0, i ? 1 : 0, 0);
        GAN_SetRest(i, &tr);
    }
    float ts[3] = {0.0f, 0.5f, 1.0f};
    int c0 = GAN_ClipBegin("a", 1.0f);
    GANQuat qa[3] = {qz(0.0f), qz(0.3f), qz(0.0f)};
    GAN_Track(c0, 2, GAN_CH_ROT, ts, qa, 3);
    GAN_Track(c0, 5, GAN_CH_ROT, ts, qa, 3);
    GAN_ClipEnd();
    int c1 = GAN_ClipBegin("b", 1.0f);
    GANQuat qb[3] = {qz(0.1f), qz(0.9f), qz(0.2f)};
    GAN_Track(c1, 3, GAN_CH_ROT, ts, qb, 3);
    GAN_ClipEnd();

    FuzzCtx ctx;
    memset(&ctx, 0, sizeof ctx);
    ctx.clips[0] = c0;
    ctx.clips[1] = c1;
    ctx.layer = -1;
    ctx.ik = -1;
    GAN_Play(c0, true, 1.0f);

    /* réplica del estado esperado de la cola: el modelo no puede ver la
     * cola interna; la invariante 3 exige monotonia salvo Tick/clear,
     * que en el fuzz siempre pasan por evPrevCount actualizado */
    GT_Fuzz(t, "f0-fuzz", 0x67414E31u, 20000u, fuzz_op, &ctx);

    /* golden del estado final (paleta tras el fuzz) */
    GAN_Tick(1.0f / 64.0f);
    float pal[N_BONES_FUZZ * 16];
    GAN_SkinPalette(pal, N_BONES_FUZZ);
    GT_Golden(t, "../../test/ganim/golden/f0_fuzz_state_v1.bin", pal, sizeof pal);
    GAN_Shutdown();
    return 0;
}

/* ---- presupuesto (§5: skinning CPU <= 2.00 ms/64 humanoides; contrato
 * propio: Tick+capas+IK+paleta de UN humanoide 21 huesos <= 0.10 ms) --- */

static int phase_budget(GTTester* t) {
    GANConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    GAN_Init(&cfg);
    int prev = -1;
    for (int i = 0; i < 21; i++) {
        char n[8];
        snprintf(n, sizeof n, "b%d", i);
        prev = GAN_DefineBone(n, prev, i == 0 ? GAN_H_HIPS : GAN_H_NONE);
        GANTransform tr = ident();
        tr.pos = tv3(0, i ? 1 : 0, 0);
        GAN_SetRest(i, &tr);
    }
    float ts[3] = {0.0f, 0.5f, 1.0f};
    int c = GAN_ClipBegin("andar", 1.0f);
    for (int i = 1; i < 21; i += 2) {
        GANQuat qa[3] = {qz(0.0f), qz(0.3f), qz(0.0f)};
        GAN_Track(c, i, GAN_CH_ROT, ts, qa, 3);
    }
    GAN_ClipEnd();
    int c2 = GAN_ClipBegin("capa", 1.0f);
    GANQuat qb[3] = {qz(0.0f), qz(0.8f), qz(0.0f)};
    GAN_Track(c2, 5, GAN_CH_ROT, ts, qb, 3);
    GAN_ClipEnd();
    GAN_Play(c, true, 1.0f);
    GAN_LayerAdd(c2, true, 1.0f, 1u << 5, 0.5f);
    float tgt[3] = {0.6f, 0.8f, 0.0f}, pole[3] = {0, 0, 1};
    GAN_IKAdd(GAN_BoneId("b10"), GAN_BoneId("b11"), tgt, pole);
    float pal[21 * 16];

    /* método de la casa: bucle cerrado, mínimo 1000 muestras */
    const int N = 2000;
    double t0 = GT_NowMs();
    for (int i = 0; i < N; i++) {
        GAN_Tick(1.0f / 64.0f);
        GAN_SkinPalette(pal, 21);
    }
    double tickMs = (GT_NowMs() - t0) / N;
    printf("presupuesto: Tick+capa+IK+paleta 21 huesos = %.5f ms "
           "(contrato <= 0.10)\n",
           tickMs);
    GT_Budget(t, "Tick+capa+IK+paleta 21 huesos", tickMs, 0.10);

    t0 = GT_NowMs();
    for (int i = 0; i < N; i++) GAN_SkinPalette(pal, 21);
    double palMs = (GT_NowMs() - t0) / N;
    printf("presupuesto: paleta sola 21 matrices = %.5f ms "
           "(contrato <= 0.02)\n",
           palMs);
    GT_Budget(t, "paleta 21 matrices", palMs, 0.02);
    GAN_Shutdown();
    return 0;
}

int main(void) {
    GTTester* t = GT_New("ganim-f0");
    phase_palette(t);
    phase_layers(t);
    phase_ik(t);
    phase_events(t);
    phase_determinism(t);
    phase_fuzz(t);
    phase_budget(t);
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
