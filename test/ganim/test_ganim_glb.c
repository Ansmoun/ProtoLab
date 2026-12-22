/* ganim — oráculo del lector .VRM/.VRMA.
 *
 * El generador escribe GLB mínimos en build/ (JSON a mano + chunk BIN) y el
 * lector los carga contra la API pública del núcleo: esqueleto, rest, clips,
 * reproducción verificada en el tiempo y errores honestos.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "ganim_glb.h"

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

static float euler_z(const GANTransform* t) {
    return 2.0f * atan2f(t->rot.z, t->rot.w);
}

/* ---------------- generador GLB mínimo ----------------------------------- */

typedef struct {
    unsigned char* bin;
    size_t binLen, binCap;
} Bin;

static void bin_put(Bin* b, const void* data, size_t n) {
    if (b->binLen + n > b->binCap) {
        b->binCap = (b->binLen + n) * 2 + 64;
        b->bin = realloc(b->bin, b->binCap);
    }
    memcpy(b->bin + b->binLen, data, n);
    b->binLen += n;
}

static void put32(Bin* b, uint32_t v) { bin_put(b, &v, 4); }

static bool escribir_glb(const char* path, const char* json, Bin* bin) {
    FILE* f = fopen(path, "wb");
    if (!f) return false;
    size_t jsonLen = strlen(json);
    size_t jsonPad = (4 - jsonLen % 4) % 4;
    size_t binPad = (4 - bin->binLen % 4) % 4;
    uint32_t total = 12 + 8 + (uint32_t)(jsonLen + jsonPad) + 8 +
                     (uint32_t)(bin->binLen + binPad);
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
    fwrite(&(uint32_t){(uint32_t)(bin->binLen + binPad)}, 4, 1, f);
    fwrite(&tipoBin, 4, 1, f);
    fwrite(bin->bin, 1, bin->binLen, f);
    for (size_t i = 0; i < binPad; i++) fputc(0, f);
    fclose(f);
    return true;
}

/* GLB de prueba: hips->spine->chest->rightUpperArm->rightHand + faldon,
 * animación "saludo" (rotación de la mano 0->90->0 y sube/baja de la
 * cadera) */
static bool escribir_vrm_prueba(const char* path) {
    static const float times[3] = {0, 1, 2};
    static const float rots[3][4] = {{0, 0, 0, 1},
                                     {0, 0, 0.70710678f, 0.70710678f},
                                     {0, 0, 0, 1}};
    static const float poss[3][3] = {{0, 0, 0}, {0, 2, 0}, {0, 0, 0}};
    Bin bin = {0};
    put32(&bin, 0x12345678); /* buffer 0: los datos empiezan en 4 */
    bin_put(&bin, times, sizeof times);
    bin_put(&bin, rots, sizeof rots);
    bin_put(&bin, poss, sizeof poss);

    const char* json =
        "{"
        "\"asset\":{\"version\":\"2.0\"},"
        "\"nodes\":["
        "{\"name\":\"hips\",\"children\":[1],\"translation\":[0,1,0]},"
        "{\"name\":\"spine\",\"children\":[2]},"
        "{\"name\":\"chest\",\"children\":[3]},"
        "{\"name\":\"rightUpperArm\",\"children\":[4],\"translation\":[1,0,0]},"
        "{\"name\":\"rightHand\",\"translation\":[1,0,0]},"
        "{\"name\":\"faldon\"}"
        "],"
        "\"animations\":[{"
        "\"name\":\"saludo\","
        "\"samplers\":[{\"input\":0,\"output\":1},{\"input\":0,\"output\":2}],"
        "\"channels\":["
        "{\"sampler\":0,\"target\":{\"node\":4,\"path\":\"rotation\"}},"
        "{\"sampler\":1,\"target\":{\"node\":0,\"path\":\"translation\"}}"
        "]}],"
        "\"accessors\":["
        "{\"bufferView\":0,\"componentType\":5126,\"count\":3,"
        "\"type\":\"SCALAR\"},"
        "{\"bufferView\":1,\"componentType\":5126,\"count\":3,"
        "\"type\":\"VEC4\"},"
        "{\"bufferView\":2,\"componentType\":5126,\"count\":3,"
        "\"type\":\"VEC3\"}"
        "],"
        "\"bufferViews\":["
        "{\"buffer\":0,\"byteOffset\":4,\"byteLength\":12},"
        "{\"buffer\":0,\"byteOffset\":16,\"byteLength\":48},"
        "{\"buffer\":0,\"byteOffset\":64,\"byteLength\":36}"
        "],"
        "\"buffers\":[{\"byteLength\":100}]"
        "}";
    bool ok = escribir_glb(path, json, &bin);
    free(bin.bin);
    return ok;
}

int main(void) {
    mkdir("build", 0755);
    printf("== ganim lector .VRM/.VRMA — oráculo ==\n\n");
    const char* path = "build/prueba.vrm";

    /* errores honestos antes de nada */
    CHECK(GAN_LoadGLB(NULL, NULL) == GAN_ERR_ARG);
    CHECK(GAN_LoadGLB("build/no_existe.vrm", NULL) == GAN_ERR_NOT_FOUND);
    FILE* f = fopen("build/basura.vrm", "wb");
    fwrite("NO ES GLB", 1, 9, f);
    fclose(f);
    GANLoadResult r0;
    CHECK(GAN_LoadGLB("build/basura.vrm", &r0) == GAN_ERR_ARG);

    /* carga completa: esqueleto + clip */
    CHECK(escribir_vrm_prueba(path));
    GAN_Init(NULL);
    GANLoadResult r;
    CHECK(GAN_LoadGLB(path, &r) == GAN_OK);
    CHECK(r.bones == 5 && r.clips == 1);
    CHECK(GAN_BoneId("faldon") == -1); /* con animaciones solo se definen
                                            * los huesos animados + ancestros */
    CHECK(strcmp(r.clipNames[0], "saludo") == 0);

    /* schema: nombres humanoid -> roles; rest desde el TRS del nodo */
    int hand = GAN_BoneId("rightHand");
    int hips = GAN_BoneId("hips");
    CHECK(hand >= 0 && hips >= 0);
    CHECK(GAN_Humanoid(hand) == GAN_H_RIGHT_HAND);
    CHECK(GAN_Humanoid(hips) == GAN_H_HIPS);
    CHECK(GAN_Humanoid(GAN_BoneId("faldon")) == GAN_H_NONE);
    CHECK(GAN_BoneParent(hand) == GAN_BoneId("rightUpperArm"));
    CHECK(GAN_BoneParent(GAN_BoneId("rightUpperArm")) == GAN_BoneId("chest"));

    /* duración desde el último keyframe */
    int clip = GAN_ClipId("saludo");
    CHECK(clip >= 0 && nearf(GAN_ClipDuration(clip), 2.0f, 1e-6f));

    /* el reposo cargado (TRS del nodo) queda visible en la pose local */
    GAN_Tick(0.0f);
    CHECK(nearf(GAN_GetLocal(hips)->pos.y, 1.0f, 1e-6f));
    CHECK(nearf(GAN_GetLocal(hand)->pos.x, 1.0f, 1e-6f));

    /* reproducción: la mano muestreada del fichero obedece */
    int s = GAN_Play(clip, false, 1);
    CHECK(s >= 0);
    GAN_Tick(0.0f); /* en t=0 la clave (0,0,0) sustituye al reposo */
    CHECK(nearf(GAN_GetLocal(hips)->pos.y, 0.0f, 1e-6f));
    GAN_Tick(0.5f);
    CHECK(nearf(euler_z(GAN_GetWorld(hand)), 0.7853982f, 2e-3f));
    CHECK(nearf(GAN_GetWorld(hips)->pos.y, 1.0f, 1e-4f)); /* clave a mitad */
    GAN_Tick(0.5f); /* t=1: 90 grados, cadera arriba */
    CHECK(nearf(euler_z(GAN_GetWorld(hand)), 1.5707963f, 2e-3f));
    CHECK(nearf(GAN_GetWorld(hips)->pos.y, 2.0f, 1e-4f));
    GAN_Tick(1.0f); /* t=2: pose final del no-loop */
    CHECK(nearf(euler_z(GAN_GetWorld(hand)), 0.0f, 1e-4f));
    CHECK(!GAN_SamplerActive(s)); /* murió DESPUÉS de dejar la pose final */

    /* fichero truncado (sin magic GLB): error honesto, nada definido */
    GAN_Shutdown();
    GAN_Init(NULL);
    FILE* g = fopen("build/sinnombre.vrm", "wb");
    fwrite("{", 1, 1, g);
    fclose(g);
    GANLoadResult r2;
    CHECK(GAN_LoadGLB("build/sinnombre.vrm", &r2) == GAN_ERR_ARG);
    GAN_Shutdown();

    printf("\nganim lector oráculo: %d pasan, %d fallan\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
