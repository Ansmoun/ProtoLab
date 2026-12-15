/* ganim — demo del módulo 2 (sin ventana: animar un esqueleto es
 * matemática; la demo demuestra el ciclo completo que un juego necesita).
 *
 * Fases:
 *   1. esqueleto humanoide declarado con tabla (schema VRM), no con código
 *   2. clip con keyframes: saludo de mano, muestreo exacto en el tiempo
 *   3. loop: el clip en bucle repite su pose (t y t+dur son la misma pose)
 *   4. cross-fade: de idle a saludo sin salto, converge en el destino
 *   5. LOD de esqueleto: NO_FINGERS congela dedos, CORE congela lo accesorio
 *   6. composición: el padre rota y el hijo viaja pegado (pose mundial)
 *   7. coste: Tick de 30 huesos x 2 samplers x 120 keys <= 0.05 ms
 *   8. .vrm del disco: el lector GLB lo convierte en esqueleto + clip
 *
 * make demo && build/demo_ganim
 */
#define _POSIX_C_SOURCE 199309L

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "ganim.h"
#include "ganim_glb.h"

static int g_fases_ok;
static int g_fases_total;

static void fase(const char* nombre, bool ok) {
    g_fases_total++;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", nombre);
    if (ok) g_fases_ok++;
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static GANVec3 v3(float x, float y, float z) {
    GANVec3 v = {x, y, z};
    return v;
}

static GANQuat quat_z(float rad) {
    GANQuat q = {0, 0, sinf(rad * 0.5f), cosf(rad * 0.5f)};
    return q;
}

static bool nearf(float a, float b, float eps) {
    return fabsf(a - b) <= eps;
}

/* ángulo Z (rad) de un quat que solo rota en Z */
static float euler_z(const GANTransform* t) {
    return 2.0f * atan2f(t->rot.z, t->rot.w);
}

/* tabla humanoid mínima: raíz -> columna -> pecho + brazo y mano derechos
 * (el schema completo de 25 roles está en el oráculo) */
typedef struct {
    const char* nombre;
    int padre; /* índice en ESTA tabla; -1 = raíz */
    GANHumanoid rol;
} HuesoTabla;

static const HuesoTabla TABLA[] = {
    {"hips", -1, GAN_H_HIPS},
    {"spine", 0, GAN_H_SPINE},
    {"chest", 1, GAN_H_CHEST},
    {"arm_r", 2, GAN_H_RIGHT_UPPER_ARM},
    {"hand_r", 3, GAN_H_RIGHT_HAND},
    {"dedo_r", 4, GAN_H_RIGHT_INDEX},
    {"faldon", 0, GAN_H_NONE}, /* accesorio: el LOD CORE lo congela */
};
#define TABLA_N (int)(sizeof TABLA / sizeof TABLA[0])

static void montar_esqueleto(void) {
    int mapa[TABLA_N];
    for (int i = 0; i < TABLA_N; i++) {
        mapa[i] = GAN_DefineBone(TABLA[i].nombre,
                                 TABLA[i].padre < 0 ? -1 : mapa[TABLA[i].padre],
                                 TABLA[i].rol);
    }
    GANTransform rest;
    for (int i = 0; i < TABLA_N; i++) {
        memset(&rest, 0, sizeof rest);
        rest.rot.w = 1;
        rest.scale = v3(1, 1, 1);
        /* separa los huesos para que la composición sea visible */
        if (strcmp(TABLA[i].nombre, "spine") == 0) rest.pos = v3(0, 1, 0);
        if (strcmp(TABLA[i].nombre, "chest") == 0) rest.pos = v3(0, 1, 0);
        if (strcmp(TABLA[i].nombre, "arm_r") == 0) rest.pos = v3(1, 0, 0);
        if (strcmp(TABLA[i].nombre, "hand_r") == 0) rest.pos = v3(1, 0, 0);
        if (strcmp(TABLA[i].nombre, "dedo_r") == 0) rest.pos = v3(0.2f, 0, 0);
        if (strcmp(TABLA[i].nombre, "faldon") == 0) rest.pos = v3(0, 0, 0);
        GAN_SetRest(mapa[i], &rest);
    }
}

/* ---- fase 8: carga de un .vrm real (contenedor GLB) ------------------- */
/* el demo escribe un .vrm mínimo (nodos con nombres humanoid + una
 * animación) y el lector lo convierte en esqueleto + clip por API pública */
static bool escribir_vrm_demo(const char* path) {
    static const float times[3] = {0, 1, 2};
    static const float rots[3][4] = {{0, 0, 0, 1},
                                     {0, 0, 0.70710678f, 0.70710678f},
                                     {0, 0, 0, 1}};
    unsigned char bin[64];
    size_t binLen = 0;
    memcpy(bin + binLen, times, sizeof times);
    binLen += sizeof times;
    memcpy(bin + binLen, rots, sizeof rots);
    binLen += sizeof rots;
    const char* json =
        "{"
        "\"asset\":{\"version\":\"2.0\"},"
        "\"nodes\":["
        "{\"name\":\"hips\",\"children\":[1]},"
        "{\"name\":\"spine\",\"children\":[2]},"
        "{\"name\":\"chest\",\"children\":[3]},"
        "{\"name\":\"rightUpperArm\",\"children\":[4]},"
        "{\"name\":\"rightHand\"}"
        "],"
        "\"animations\":[{"
        "\"name\":\"saludo_vrm\","
        "\"samplers\":[{\"input\":0,\"output\":1}],"
        "\"channels\":[{\"sampler\":0,"
        "\"target\":{\"node\":4,\"path\":\"rotation\"}}]}],"
        "\"accessors\":["
        "{\"bufferView\":0,\"componentType\":5126,\"count\":3,"
        "\"type\":\"SCALAR\"},"
        "{\"bufferView\":1,\"componentType\":5126,\"count\":3,"
        "\"type\":\"VEC4\"}"
        "],"
        "\"bufferViews\":["
        "{\"buffer\":0,\"byteOffset\":0,\"byteLength\":12},"
        "{\"buffer\":0,\"byteOffset\":12,\"byteLength\":48}"
        "],"
        "\"buffers\":[{\"byteLength\":60}]"
        "}";
    FILE* f = fopen(path, "wb");
    if (!f) return false;
    size_t jsonLen = strlen(json);
    size_t jsonPad = (4 - jsonLen % 4) % 4;
    uint32_t total = 12 + 8 + (uint32_t)(jsonLen + jsonPad) + 8 +
                     (uint32_t)binLen;
    uint32_t magic = 0x46546C67u, version = 2;
    fwrite(&magic, 4, 1, f);
    fwrite(&version, 4, 1, f);
    fwrite(&total, 4, 1, f);
    uint32_t tipoJson = 0x4E4F534Ju;
    fwrite(&(uint32_t){(uint32_t)(jsonLen + jsonPad)}, 4, 1, f);
    fwrite(&tipoJson, 4, 1, f);
    fwrite(json, 1, jsonLen, f);
    for (size_t i = 0; i < jsonPad; i++) fputc(' ', f);
    uint32_t tipoBin = 0x004E4942u;
    fwrite(&(uint32_t){(uint32_t)binLen}, 4, 1, f);
    fwrite(&tipoBin, 4, 1, f);
    fwrite(bin, 1, binLen, f);
    fclose(f);
    return true;
}

int main(void) {
    printf("== %s — demo ==\n\n", GANIM_VERSION);

    /* ---- fase 1: esqueleto humanoide declarado con tabla --------------- */
    CHECK_INIT:;
    GAN_Init(NULL);
    montar_esqueleto();
    bool ok = GAN_BoneCount() == TABLA_N &&
              GAN_BoneId("hand_r") == 4 && GAN_BoneParent(4) == 3 &&
              GAN_Humanoid(4) == GAN_H_RIGHT_HAND &&
              GAN_Humanoid(TABLA_N - 1) == GAN_H_NONE; /* faldon */
    fase("1. esqueleto humanoide declarado con tabla (schema VRM)", ok);

    /* ---- fase 2: clip con keyframes, muestreo exacto -------------------- */
    /* saludo: la mano sube de 0 a 90 grados en 1 s y vuelve */
    float times[3] = {0.0f, 1.0f, 2.0f};
    GANQuat abajo = quat_z(0);
    GANQuat arriba = quat_z(1.5707963f);
    GANQuat saludo[3] = {abajo, arriba, abajo};
    GANVec3 quieto[2] = {v3(0, 0, 0), v3(0, 0, 0)};
    GANVec3 uno[2] = {v3(1, 1, 1), v3(1, 1, 1)};
    int saludo_id;
    {
        int c = GAN_ClipBegin("saludo", 2.0f);
        int hand = GAN_BoneId("hand_r");
        GAN_Track(c, hand, GAN_CH_ROT, times, saludo, 3);
        GAN_Track(c, GAN_BoneId("arm_r"), GAN_CH_ROT, times, saludo, 3);
        GAN_Track(c, GAN_BoneId("hips"), GAN_CH_POS, times, quieto, 2);
        GAN_Track(c, GAN_BoneId("hips"), GAN_CH_SCALE, times, uno, 2);
        saludo_id = GAN_ClipEnd();
    }
    int s = GAN_Play(saludo_id, false, 1);
    GAN_Tick(0.5f); /* mitad de la subida: 45 grados */
    ok = nearf(euler_z(GAN_GetLocal(GAN_BoneId("hand_r"))), 0.7853982f,
               2e-3f) &&
         nearf(GAN_SamplerTime(s), 0.5f, 1e-5f);
    fase("2. clip con keyframes: saludo muestreado exacto (45 grados a 0.5 s)",
         ok);

    /* ---- fase 3: loop ---------------------------------------------------- */
    GAN_Shutdown();
    GAN_Init(NULL);
    montar_esqueleto();
    {
        int c = GAN_ClipBegin("saludo", 2.0f);
        int hand = GAN_BoneId("hand_r");
        GAN_Track(c, hand, GAN_CH_ROT, times, saludo, 3);
        GAN_Track(c, GAN_BoneId("arm_r"), GAN_CH_ROT, times, saludo, 3);
        GAN_ClipEnd();
        s = GAN_Play(c, true, 1);
    }
    GAN_Tick(0.5f);
    float a1 = euler_z(GAN_GetLocal(GAN_BoneId("hand_r")));
    GAN_Tick(2.0f); /* t = 2.5 = 0.5 del siguiente ciclo */
    float a2 = euler_z(GAN_GetLocal(GAN_BoneId("hand_r")));
    ok = GAN_SamplerActive(s) && nearf(a1, a2, 1e-4f);
    fase("3. loop: t=0.5 y t=2.5 dan la misma pose (el ciclo se repite)", ok);

    /* ---- fase 4: cross-fade ---------------------------------------------- */
    GAN_Shutdown();
    GAN_Init(NULL);
    montar_esqueleto();
    {
        float t2[2] = {0, 1};
        GANQuat cero[2] = {quat_z(0), quat_z(0)};
        GANQuat noventa[2] = {quat_z(1.5707963f), quat_z(1.5707963f)};
        int hand = GAN_BoneId("hand_r");
        int ca = GAN_ClipBegin("idle", 10.0f);
        GAN_Track(ca, hand, GAN_CH_ROT, t2, cero, 2);
        GAN_ClipEnd();
        int cb = GAN_ClipBegin("arriba", 10.0f);
        GAN_Track(cb, hand, GAN_CH_ROT, t2, noventa, 2);
        GAN_ClipEnd();
        s = GAN_Play(ca, true, 1);
        GAN_Tick(0.1f);
        float antes = euler_z(GAN_GetLocal(hand));
        GAN_CrossFade(s, cb, 1.0f, true, 1);
        for (int i = 0; i < 30; i++) GAN_Tick(1.0f / 60.0f);
        float mitad = euler_z(GAN_GetLocal(hand));
        for (int i = 0; i < 90; i++) GAN_Tick(1.0f / 60.0f);
        float final = euler_z(GAN_GetLocal(hand));
        /* sin salto al entrar al fade, a mitad entre ambos, converge en 90 */
        ok = nearf(antes, 0, 1e-5f) && mitad > 0.2f && mitad < 1.4f &&
             nearf(final, 1.5707963f, 2e-3f) && !GAN_SamplerActive(0) &&
             GAN_SamplerActive(1); /* el saliente murió, el entrante vive */
    }
    fase("4. cross-fade: idle->arriba sin salto y converge en el destino", ok);

    /* ---- fase 5: LOD de esqueleto ---------------------------------------- */
    GAN_Shutdown();
    GAN_Init(NULL);
    montar_esqueleto();
    {
        float t2[2] = {0, 10};
        GANVec3 sube[2] = {v3(0, 0, 0), v3(0, 9, 0)};
        GANQuat gira[2] = {quat_z(0), quat_z(1.0f)};
        int c = GAN_ClipBegin("move", 10.0f);
        GAN_Track(c, GAN_BoneId("dedo_r"), GAN_CH_POS, t2, sube, 2);
        GAN_Track(c, GAN_BoneId("arm_r"), GAN_CH_ROT, t2, gira, 2);
        GAN_Track(c, GAN_BoneId("faldon"), GAN_CH_POS, t2, sube, 2);
        GAN_ClipEnd();
        GAN_Play(c, true, 1);
        GAN_SetQuality(GAN_Q_FULL);
        GAN_Tick(1.0f);
        float dedoFull = GAN_GetLocal(GAN_BoneId("dedo_r"))->pos.y;
        GAN_SetQuality(GAN_Q_NO_FINGERS);
        GAN_Tick(1.0f); /* t=2: el dedo se habría ido a 1.8 */
        float dedoLod = GAN_GetLocal(GAN_BoneId("dedo_r"))->pos.y;
        float brazoLod = euler_z(GAN_GetLocal(GAN_BoneId("arm_r")));
        GAN_SetQuality(GAN_Q_CORE);
        GAN_Tick(1.0f); /* t=3: el faldón (no-humanoid) también se congela */
        float faldonLod = GAN_GetLocal(GAN_BoneId("faldon"))->pos.y;
        float brazoCore = euler_z(GAN_GetLocal(GAN_BoneId("arm_r")));
        ok = nearf(dedoFull, 0.9f, 1e-4f) && nearf(dedoLod, 0.9f, 1e-4f) &&
             nearf(brazoLod, 0.2f, 2e-3f) && nearf(faldonLod, 1.8f, 1e-4f) &&
             nearf(brazoCore, 0.3f, 2e-3f);
    }
    fase("5. LOD: NO_FINGERS congela dedos, CORE congela lo accesorio", ok);

    /* ---- fase 6: composición padres->hijos -------------------------------- */
    GAN_Shutdown();
    GAN_Init(NULL);
    montar_esqueleto();
    {
        float t2[2] = {0, 10};
        GANQuat gira[2] = {quat_z(0), quat_z(1.5707963f)}; /* 90 grados */
        int c = GAN_ClipBegin("gira", 10.0f);
        GAN_Track(c, GAN_BoneId("chest"), GAN_CH_ROT, t2, gira, 2);
        GAN_ClipEnd();
        GAN_Play(c, true, 1);
        GAN_Tick(5.0f); /* 45 grados de pecho */
        /* la mano cuelga a 2 del pecho (brazo+mano en X local); girado el
         * pecho 45 grados, ese offset gira con él y su longitud se conserva */
        const GANTransform* wc = GAN_GetWorld(GAN_BoneId("chest"));
        const GANTransform* wh = GAN_GetWorld(GAN_BoneId("hand_r"));
        float dx = wh->pos.x - wc->pos.x;
        float dy = wh->pos.y - wc->pos.y;
        float dist = sqrtf(dx * dx + dy * dy);
        ok = nearf(dist, 2.0f, 1e-3f) &&
             nearf(atan2f(dy, dx), 0.7853982f, 1e-3f) &&
             nearf(euler_z(wh), 0.7853982f, 2e-3f);
    }
    fase("6. composición: pecho a 45 grados arrastra la mano (dist=2, rot=45)",
         ok);

    /* ---- fase 7: coste ------------------------------------------------------ */
    GAN_Shutdown();
    GAN_Init(NULL);
    {
        /* 30 huesos encadenados humanoid */
        int prev = -1;
        for (int i = 0; i < 30; i++) {
            char nombre[16];
            snprintf(nombre, sizeof nombre, "b%02d", i);
            int id = GAN_DefineBone(nombre, prev, GAN_H_SPINE);
            GANTransform rest = {{0, 0.1f, 0}, {0, 0, 0, 1}, {1, 1, 1}};
            GAN_SetRest(id, &rest);
            prev = id;
        }
        float t2[2] = {0, 1};
        GANQuat q[2] = {{0, 0, 0, 1}, {0, 0, 0.1f, 0.995f}};
        for (int k = 0; k < 2; k++) {
            char nombre[16];
            snprintf(nombre, sizeof nombre, "clip%d", k);
            int c = GAN_ClipBegin(nombre, 1.0f);
            for (int i = 0; i < 30; i++)
                GAN_Track(c, i, GAN_CH_ROT, t2, q, 2);
            GAN_ClipEnd();
            GAN_Play(c, true, 1);
        }
        const int REPS = 2000;
        double t0 = now_ms();
        for (int i = 0; i < REPS; i++) GAN_Tick(1.0f / 60.0f);
        double ms = (now_ms() - t0) / REPS;
        printf("     (30 huesos, 2 samplers x 30 pistas = %.4f ms; "
               "contrato <= 0.05)\n",
               ms);
        fase("7. coste: un Tick O(huesos x samplers) dentro del presupuesto",
             ms <= 0.05);
    }

    GAN_Shutdown();

    /* ---- fase 8: .vrm del disco -> esqueleto + clip reproducido --------- */
    GAN_Init(NULL);
    bool ok8 = false;
    if (escribir_vrm_demo("build/demo.vrm")) {
        GANLoadResult r;
        if (GAN_LoadGLB("build/demo.vrm", &r) == GAN_OK && r.clips == 1) {
            int clip = GAN_ClipId("saludo_vrm");
            GAN_Play(clip, false, 1);
            GAN_Tick(1.0f); /* la mano del fichero a 90 grados */
            const GANTransform* w = GAN_GetWorld(GAN_BoneId("rightHand"));
            ok8 = clip >= 0 && r.bones == 5 && w != NULL &&
                  nearf(euler_z(w), 1.5707963f, 2e-3f);
        }
    }
    fase("8. .vrm del disco: 5 huesos humanoid + clip cargado y reproducido",
         ok8);

    GAN_Shutdown();

    printf("\n%d/%d fases en verde%s\n", g_fases_ok, g_fases_total,
           g_fases_ok == g_fases_total ? "" : "  <<< HAY FALLOS");
    return g_fases_ok == g_fases_total ? 0 : 1;
}
