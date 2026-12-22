/* ganim + gassets — generador del .vrm del soldado (fixture compartido).
 *
 * Escribe un GLB mínimo (JSON a mano + chunk BIN, como el oráculo del
 * lector): esqueleto humanoid de 21 nodos con nombres VRM + 3 animaciones
 * (idle, caminar, saludo). Contenido fijado por variante (sin reloj ni
 * azar): el host de gassets solo publica cuando el contenido cambia.
 * Sin raylib: lo consume el visor Y el oráculo headless del fixture.
 */
#ifndef SOLDIER_FIXTURE_H
#define SOLDIER_FIXTURE_H

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "ganim_glb.h"

/* JSON a mano + chunk BIN, como el oráculo del lector. Contenido fijado por
 * variante (sin reloj ni azar): el host solo publica cuando cambia de verdad.
 * Los bufferViews/accessors se acumulan aparte y el JSON se ensambla al final.
 */

#define JCAP 32768

typedef struct {
    char nodes[JCAP / 2];
    size_t nn;
    char anims[JCAP / 2];
    size_t na;
    char accessors[16384];
    size_t nacc;
    char bufferViews[16384];
    size_t nbv;
    int nAcc, nBV;
    unsigned char bin[32768];
    size_t bn;
} Gen;

static void jput(char* buf, size_t cap, size_t* n, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int k = vsnprintf(buf + *n, cap - *n, fmt, ap);
    va_end(ap);
    if (k > 0 && *n + (size_t)k < cap) *n += (size_t)k;
}

static void balign4(Gen* g) {
    while (g->bn % 4 != 0) g->bin[g->bn++] = 0;
}

static void bput(Gen* g, const void* data, size_t n) {
    if (g->bn + n <= sizeof g->bin) {
        memcpy(g->bin + g->bn, data, n);
        g->bn += n;
    }
    balign4(g);
}

/* accessor nuevo con su bufferView propio; devuelve el índice del accessor */
static int gen_acc(Gen* g, const void* data, size_t bytes, int count,
                   const char* type) {
    balign4(g);
    size_t off = g->bn;
    bput(g, data, bytes);
    jput(g->bufferViews, sizeof g->bufferViews, &g->nbv,
         "{\"buffer\":0,\"byteOffset\":%d,\"byteLength\":%d},", (int)off,
         (int)bytes);
    jput(g->accessors, sizeof g->accessors, &g->nacc,
         "{\"bufferView\":%d,\"componentType\":5126,\"count\":%d,"
         "\"type\":\"%s\"},", g->nBV, count, type);
    g->nBV++;
    return g->nAcc++;
}

/* pista de un canal dentro de la animación en curso */
typedef struct {
    char samplers[16384];
    size_t ns;
    char channels[8192];
    size_t nc;
    int count;
} AnimBuf;

static void anim_reset(AnimBuf* a) {
    a->ns = 0;
    a->nc = 0;
    a->count = 0;
}

static void anim_track(Gen* g, AnimBuf* a, const float* times, int nT,
                       const void* values, int comps, int node,
                       const char* path) {
    int it = gen_acc(g, times, (size_t)nT * 4, nT, "SCALAR");
    const char* type = comps == 4 ? "VEC4" : "VEC3";
    int io = gen_acc(g, values, (size_t)nT * (size_t)comps * 4, nT, type);
    jput(a->samplers, sizeof a->samplers, &a->ns, "%s{\"input\":%d,"
         "\"output\":%d}", a->count ? "," : "", it, io);
    jput(a->channels, sizeof a->channels, &a->nc,
         "%s{\"sampler\":%d,\"target\":{\"node\":%d,\"path\":\"%s\"}}",
         a->count ? "," : "", a->count, node, path);
    a->count++;
}

static void quat_x(float rad, float* out) {
    out[0] = sinf(rad * 0.5f);
    out[1] = 0;
    out[2] = 0;
    out[3] = cosf(rad * 0.5f);
}

static void quat_y(float rad, float* out) {
    out[0] = 0;
    out[1] = sinf(rad * 0.5f);
    out[2] = 0;
    out[3] = cosf(rad * 0.5f);
}

static void quat_z(float rad, float* out) {
    out[0] = 0;
    out[1] = 0;
    out[2] = sinf(rad * 0.5f);
    out[3] = cosf(rad * 0.5f);
}

/* esqueleto del soldado: T-pose, brazos por X, piernas por -Y, cara a +Z */
typedef struct {
    const char* name;
    int parent;
    float t[3];
} Node;

static const Node NODES[] = {
    {"hips", -1, {0, 1.00f, 0}},
    {"spine", 0, {0, 0.24f, 0}},
    {"chest", 1, {0, 0.22f, 0}},
    {"neck", 2, {0, 0.22f, 0}},
    {"head", 3, {0, 0.14f, 0}},
    {"leftShoulder", 2, {0.13f, 0.16f, 0}},
    {"leftUpperArm", 5, {0.11f, 0, 0}},
    {"leftLowerArm", 6, {0.26f, 0, 0}},
    {"leftHand", 7, {0.24f, 0, 0}},
    {"rightShoulder", 2, {-0.13f, 0.16f, 0}},
    {"rightUpperArm", 9, {-0.11f, 0, 0}},
    {"rightLowerArm", 10, {-0.26f, 0, 0}},
    {"rightHand", 11, {-0.24f, 0, 0}},
    {"leftUpperLeg", 0, {0.10f, -0.04f, 0}},
    {"leftLowerLeg", 13, {0, -0.42f, 0}},
    {"leftFoot", 14, {0, -0.42f, 0}},
    {"leftToes", 15, {0, -0.05f, 0.11f}},
    {"rightUpperLeg", 0, {-0.10f, -0.04f, 0}},
    {"rightLowerLeg", 17, {0, -0.42f, 0}},
    {"rightFoot", 18, {0, -0.42f, 0}},
    {"rightToes", 19, {0, -0.05f, 0.11f}},
};
#define NODES_N (int)(sizeof NODES / sizeof NODES[0])

static int id_of(const char* name) {
    for (int i = 0; i < NODES_N; i++)
        if (strcmp(NODES[i].name, name) == 0) return i;
    return -1;
}

static bool write_soldier(const char* path, int variante) {
    float v = variante == 0 ? 1.0f : 2.0f; /* variante 1: amplitudes x2 */
    Gen g;
    memset(&g, 0, sizeof g);

    unsigned char margen[4] = {0x78, 0x56, 0x34, 0x12};
    bput(&g, margen, 4);

    jput(g.nodes, sizeof g.nodes, &g.nn, "");
    for (int i = 0; i < NODES_N; i++) {
        jput(g.nodes, sizeof g.nodes, &g.nn, "%s{\"name\":\"%s\"",
             i ? "," : "", NODES[i].name);
        int children[8], nh = 0;
        for (int c = 0; c < NODES_N && nh < 8; c++)
            if (NODES[c].parent == i) children[nh++] = c;
        if (nh > 0) {
            jput(g.nodes, sizeof g.nodes, &g.nn, ",\"children\":[");
            for (int c = 0; c < nh; c++)
                jput(g.nodes, sizeof g.nodes, &g.nn, "%s%d", c ? "," : "",
                     children[c]);
            jput(g.nodes, sizeof g.nodes, &g.nn, "]");
        }
        jput(g.nodes, sizeof g.nodes, &g.nn,
             ",\"translation\":[%.4g,%.4g,%.4g]}", (double)NODES[i].t[0],
             (double)NODES[i].t[1], (double)NODES[i].t[2]);
    }

    AnimBuf a;
    jput(g.anims, sizeof g.anims, &g.na, "");

    /* ---- idle: respiración de TODO el esqueleto (así los 21 huesos
     * quedan definidos: el lector toma animados + ancestros) + vaivén de
     * cadera ---- */
    anim_reset(&a);
    {
        static const float t5[5] = {0, 0.5f, 1.0f, 1.5f, 2.0f};
        static const float patr[5] = {0, 1, 0, -1, 0};
        static const float ax[5] = {0, 0.035f, 0, -0.035f, 0};
        static const float hy[5] = {1.0f, 1.012f, 1.0f, 0.988f, 1.0f};
        static const float hx[5] = {0, -0.02f, 0, 0.02f, 0};
        static const struct {
            const char* n;
            char axis; /* 'x' | 'y' | 'z' */
            float amp;
        } RESPIRA[] = {
            {"spine", 'x', 0.012f},
            {"neck", 'x', -0.015f},
            {"leftShoulder", 'z', 0.02f},
            {"rightShoulder", 'z', -0.02f},
            {"leftUpperArm", 'x', 0.025f},
            {"rightUpperArm", 'x', 0.025f},
            {"leftLowerArm", 'x', 0.02f},
            {"rightLowerArm", 'x', 0.02f},
            {"leftHand", 'z', 0.03f},
            {"rightHand", 'z', 0.03f},
            {"leftUpperLeg", 'x', -0.01f},
            {"rightUpperLeg", 'x', -0.01f},
            {"leftLowerLeg", 'x', 0.015f},
            {"rightLowerLeg", 'x', 0.015f},
            {"leftFoot", 'x', -0.012f},
            {"rightFoot", 'x', -0.012f},
            {"leftToes", 'x', 0.01f},
            {"rightToes", 'x', 0.01f},
        };
        float q[5][4], p[5][3];
        for (int k = 0; k < 5; k++) quat_x(ax[k], q[k]);
        anim_track(&g, &a, t5, 5, q, 4, id_of("chest"), "rotation");
        for (int k = 0; k < 5; k++) {
            p[k][0] = 0;
            p[k][1] = hy[k];
            p[k][2] = 0;
        }
        anim_track(&g, &a, t5, 5, p, 3, id_of("hips"), "translation");
        for (int k = 0; k < 5; k++) quat_x(hx[k], q[k]);
        anim_track(&g, &a, t5, 5, q, 4, id_of("head"), "rotation");
        for (size_t rb = 0; rb < sizeof RESPIRA / sizeof RESPIRA[0]; rb++) {
            for (int k = 0; k < 5; k++) {
                float ang = RESPIRA[rb].amp * patr[k];
                if (RESPIRA[rb].axis == 'x') quat_x(ang, q[k]);
                else if (RESPIRA[rb].axis == 'y') quat_y(ang, q[k]);
                else quat_z(ang, q[k]);
            }
            anim_track(&g, &a, t5, 5, q, 4, id_of(RESPIRA[rb].n), "rotation");
        }
    }
    jput(g.anims, sizeof g.anims, &g.na,
         "{\"name\":\"idle\",\"samplers\":[%.*s],\"channels\":[%.*s]},",
         (int)a.ns, a.samplers, (int)a.nc, a.channels);

    /* ---- caminar: zancada completa (piernas, brazos, cadera, torso) ---- */
    anim_reset(&a);
    {
        static const float t5[5] = {0, 0.25f, 0.5f, 0.75f, 1.0f};
        static const float piL[5] = {0, 0.6f, 0, -0.6f, 0};
        static const float piR[5] = {0, -0.6f, 0, 0.6f, 0};
        static const float rodL[5] = {0, 0.12f, 0.55f, 0.12f, 0};
        static const float rodR[5] = {0.12f, 0, 0.12f, 0, 0.55f};
        static const float braL[5] = {0, -0.45f, 0, 0.45f, 0};
        static const float braR[5] = {0, 0.45f, 0, -0.45f, 0};
        static const float sway[5] = {0, 0.06f, 0, -0.06f, 0};
        float q[5][4], p[5][3];
        for (int k = 0; k < 5; k++) quat_x(piL[k] * v, q[k]);
        anim_track(&g, &a, t5, 5, q, 4, id_of("leftUpperLeg"), "rotation");
        for (int k = 0; k < 5; k++) quat_x(piR[k] * v, q[k]);
        anim_track(&g, &a, t5, 5, q, 4, id_of("rightUpperLeg"), "rotation");
        for (int k = 0; k < 5; k++) quat_x(rodL[k] * v, q[k]);
        anim_track(&g, &a, t5, 5, q, 4, id_of("leftLowerLeg"), "rotation");
        for (int k = 0; k < 5; k++) quat_x(rodR[k] * v, q[k]);
        anim_track(&g, &a, t5, 5, q, 4, id_of("rightLowerLeg"), "rotation");
        for (int k = 0; k < 5; k++) quat_x(braL[k] * v, q[k]);
        anim_track(&g, &a, t5, 5, q, 4, id_of("leftUpperArm"), "rotation");
        for (int k = 0; k < 5; k++) quat_x(braR[k] * v, q[k]);
        anim_track(&g, &a, t5, 5, q, 4, id_of("rightUpperArm"), "rotation");
        for (int k = 0; k < 5; k++) {
            p[k][0] = 0;
            p[k][1] = 1.0f - 0.02f * v;
            p[k][2] = 0;
        }
        anim_track(&g, &a, t5, 5, p, 3, id_of("hips"), "translation");
        for (int k = 0; k < 5; k++) quat_z(sway[k] * v, q[k]);
        anim_track(&g, &a, t5, 5, q, 4, id_of("chest"), "rotation");
    }
    jput(g.anims, sizeof g.anims, &g.na,
         "{\"name\":\"caminar\",\"samplers\":[%.*s],\"channels\":[%.*s]},",
         (int)a.ns, a.samplers, (int)a.nc, a.channels);

    /* ---- saludo: brazo derecho arriba, antebrazo saludando ---- */
    anim_reset(&a);
    {
        static const float t9[9] = {0, 0.2f, 0.4f, 0.6f, 0.8f,
                                    1.0f, 1.2f, 1.4f, 1.6f};
        static const float t2[2] = {0, 1.6f};
        static const float sube[9] = {0, -1.1f, -1.15f, -1.15f, -1.15f,
                                      -1.15f, -1.15f, -1.15f, -1.15f};
        static const float ola[9] = {0, 0.45f, -0.45f, 0.45f, -0.45f,
                                     0.45f, -0.45f, 0.45f, 0.45f};
        static const float tilta[9] = {0, -0.07f, 0.07f, -0.07f, 0.07f,
                                       -0.07f, 0.07f, -0.07f, 0};
        static const float mira[2] = {0, 0.15f};
        float q[9][4], p[2][3];
        for (int k = 0; k < 9; k++) quat_z(sube[k], q[k]);
        anim_track(&g, &a, t9, 9, q, 4, id_of("rightUpperArm"), "rotation");
        for (int k = 0; k < 9; k++) quat_z(ola[k] * v, q[k]);
        anim_track(&g, &a, t9, 9, q, 4, id_of("rightLowerArm"), "rotation");
        for (int k = 0; k < 9; k++) quat_z(tilta[k], q[k]);
        anim_track(&g, &a, t9, 9, q, 4, id_of("head"), "rotation");
        for (int k = 0; k < 2; k++) quat_y(mira[k], q[k]);
        anim_track(&g, &a, t2, 2, q, 4, id_of("chest"), "rotation");
        for (int k = 0; k < 2; k++) {
            p[k][0] = 0;
            p[k][1] = 1.0f;
            p[k][2] = 0;
        }
        anim_track(&g, &a, t2, 2, p, 3, id_of("hips"), "translation");
    }
    jput(g.anims, sizeof g.anims, &g.na,
         "{\"name\":\"saludo\",\"samplers\":[%.*s],\"channels\":[%.*s]},",
         (int)a.ns, a.samplers, (int)a.nc, a.channels);

    if (g.na > 0 && g.anims[g.na - 1] == ',') g.na--;
    if (g.nacc > 0 && g.accessors[g.nacc - 1] == ',') g.nacc--;
    if (g.nbv > 0 && g.bufferViews[g.nbv - 1] == ',') g.nbv--;

    char json[JCAP];
    size_t jn = 0;
    jput(json, sizeof json, &jn,
         "{\"asset\":{\"version\":\"2.0\"},"
         "\"nodes\":[%.*s],"
         "\"animations\":[%.*s],"
         "\"accessors\":[%.*s],"
         "\"bufferViews\":[%.*s],"
         "\"buffers\":[{\"byteLength\":%d}]}",
         (int)g.nn, g.nodes, (int)g.na, g.anims, (int)g.nacc, g.accessors,
         (int)g.nbv, g.bufferViews, (int)g.bn);

    FILE* f = fopen(path, "wb");
    if (!f) return false;
    size_t jsonLen = jn;
    size_t jsonPad = (4 - jsonLen % 4) % 4;
    size_t binPad = (4 - g.bn % 4) % 4;
    unsigned int total =
        12 + 8 + (unsigned int)(jsonLen + jsonPad) + 8 +
        (unsigned int)(g.bn + binPad);
    unsigned int magic = 0x46546C67u, version = 2;
    unsigned int kindJson = 0x4E4F534Ju, kindBin = 0x004E4942u;
    fwrite(&magic, 4, 1, f);
    fwrite(&version, 4, 1, f);
    fwrite(&total, 4, 1, f);
    unsigned int jlen = (unsigned int)(jsonLen + jsonPad);
    fwrite(&jlen, 4, 1, f);
    fwrite(&kindJson, 4, 1, f);
    fwrite(json, 1, jsonLen, f);
    for (size_t i = 0; i < jsonPad; i++) fputc(' ', f);
    unsigned int blen = (unsigned int)(g.bn + binPad);
    fwrite(&blen, 4, 1, f);
    fwrite(&kindBin, 4, 1, f);
    fwrite(g.bin, 1, g.bn, f);
    for (size_t i = 0; i < binPad; i++) fputc(0, f);
    fclose(f);
    return true;
}

#endif /* SOLDADO_FIXTURE_H */
