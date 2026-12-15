/* ganim — lector GLB (VRM/VRMA). Diseño: docs/MOTOR.md §6.
 *
 * JSON mínimo propio (era limitada): un DOM diminuto construido con malloc
 * durante la carga y liberado al salir — cero asignaciones por frame, el
 * lector solo corre al cargar. BIN: se apunta directo al chunk, sin copiar
 * keyframes (los tracks se copian a la arena del núcleo una sola vez).
 */
#include "ganim_glb.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------- JSON mínimo ------------------------------------------- */

typedef enum { J_NULL, J_BOOL, J_NUM, J_STR, J_ARR, J_OBJ } JType;

typedef struct JVal {
    JType type;
    double num;
    char* str;
    struct JVal** items; /* ARR: valores; OBJ: valores */
    char** keys;         /* OBJ: claves */
    int n;
} JVal;

static void jfree(JVal* v) {
    if (!v) return;
    if (v->type == J_STR) free(v->str);
    for (int i = 0; i < v->n; i++) {
        jfree(v->items[i]);
        if (v->keys) free(v->keys[i]);
    }
    free(v->items);
    free(v->keys);
    free(v);
}

static const char* jskip(const char* p) {
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    return p;
}

static char* jparse_string_raw(const char** pp) {
    const char* p = jskip(*pp);
    if (*p != '"') return NULL;
    p++;
    const char* start = p;
    while (*p && *p != '"') {
        if (*p == '\\' && p[1]) p++;
        p++;
    }
    if (*p != '"') return NULL;
    size_t len = (size_t)(p - start);
    char* s = malloc(len + 1);
    if (!s) return NULL;
    /* sin escapes sofisticados: los nombres glTF no los llevan */
    memcpy(s, start, len);
    s[len] = 0;
    *pp = p + 1;
    return s;
}

static JVal* jnew(JType t) {
    JVal* v = calloc(1, sizeof(JVal));
    if (v) v->type = t;
    return v;
}

static JVal* jparse(const char** pp, int depth);

static JVal* jparse_container(const char** pp, int depth, char isObj) {
    JVal* v = jnew(isObj ? J_OBJ : J_ARR);
    if (!v) return NULL;
    const char* p = jskip(*pp + 1);
    if (*p == (isObj ? '}' : ']')) {
        *pp = p + 1;
        return v;
    }
    int cap = 8;
    v->items = malloc(cap * sizeof(JVal*));
    if (isObj) v->keys = malloc(cap * sizeof(char*));
    if (!v->items || (isObj && !v->keys)) {
        jfree(v);
        return NULL;
    }
    for (;;) {
        p = jskip(p);
        char* key = NULL;
        if (isObj) {
            key = jparse_string_raw(&p);
            if (!key) {
                jfree(v);
                return NULL;
            }
            p = jskip(p);
            if (*p != ':') {
                free(key);
                jfree(v);
                return NULL;
            }
            p++;
        }
        JVal* item = jparse(&p, depth + 1);
        if (!item) {
            free(key);
            jfree(v);
            return NULL;
        }
        if (v->n == cap) {
            cap *= 2;
            JVal** ni = realloc(v->items, cap * sizeof(JVal*));
            if (!ni) {
                free(key);
                jfree(item);
                jfree(v);
                return NULL;
            }
            v->items = ni;
            if (isObj) {
                char** nk = realloc(v->keys, cap * sizeof(char*));
                if (!nk) {
                    free(key);
                    jfree(item);
                    jfree(v);
                    return NULL;
                }
                v->keys = nk;
            }
        }
        if (isObj)
            v->keys[v->n] = key;
        else
            free(key);
        v->items[v->n++] = item;
        p = jskip(p);
        if (*p == ',') {
            p++;
            continue;
        }
        if (*p == (isObj ? '}' : ']')) {
            *pp = p + 1;
            return v;
        }
        jfree(v);
        return NULL;
    }
}

static JVal* jparse(const char** pp, int depth) {
    if (depth > 64) return NULL;
    const char* p = jskip(*pp);
    if (*p == '{') return jparse_container(pp, depth, 1);
    if (*p == '[') return jparse_container(pp, depth, 0);
    if (*p == '"') {
        JVal* v = jnew(J_STR);
        if (!v) return NULL;
        v->str = jparse_string_raw(&p);
        if (!v->str) {
            jfree(v);
            return NULL;
        }
        *pp = p;
        return v;
    }
    if (strncmp(p, "true", 4) == 0) {
        *pp = p + 4;
        JVal* v = jnew(J_BOOL);
        if (v) v->num = 1;
        return v;
    }
    if (strncmp(p, "false", 5) == 0) {
        *pp = p + 5;
        return jnew(J_BOOL);
    }
    if (strncmp(p, "null", 4) == 0) {
        *pp = p + 4;
        return jnew(J_NULL);
    }
    JVal* v = jnew(J_NUM);
    if (!v) return NULL;
    char* end;
    v->num = strtod(p, &end);
    if (end == p) {
        jfree(v);
        return NULL;
    }
    *pp = end;
    return v;
}

static JVal* jget(const JVal* obj, const char* key) {
    if (!obj || obj->type != J_OBJ) return NULL;
    for (int i = 0; i < obj->n; i++)
        if (strcmp(obj->keys[i], key) == 0) return obj->items[i];
    return NULL;
}

static JVal* jat(const JVal* arr, int i) {
    if (!arr || arr->type != J_ARR || i < 0 || i >= arr->n) return NULL;
    return arr->items[i];
}

/* ---------------- mapeo humanoid de VRM ---------------------------------- */

typedef struct {
    const char* nombre;
    GANHumanoid rol;
} RolMap;

static const RolMap ROLES[] = {
    {"hips", GAN_H_HIPS},
    {"spine", GAN_H_SPINE},
    {"chest", GAN_H_CHEST},
    {"upperChest", GAN_H_UPPER_CHEST},
    {"neck", GAN_H_NECK},
    {"head", GAN_H_HEAD},
    {"leftShoulder", GAN_H_LEFT_SHOULDER},
    {"leftUpperArm", GAN_H_LEFT_UPPER_ARM},
    {"leftLowerArm", GAN_H_LEFT_LOWER_ARM},
    {"leftHand", GAN_H_LEFT_HAND},
    {"rightShoulder", GAN_H_RIGHT_SHOULDER},
    {"rightUpperArm", GAN_H_RIGHT_UPPER_ARM},
    {"rightLowerArm", GAN_H_RIGHT_LOWER_ARM},
    {"rightHand", GAN_H_RIGHT_HAND},
    {"leftUpperLeg", GAN_H_LEFT_UPPER_LEG},
    {"leftLowerLeg", GAN_H_LEFT_LOWER_LEG},
    {"leftFoot", GAN_H_LEFT_FOOT},
    {"leftToes", GAN_H_LEFT_TOES},
    {"rightUpperLeg", GAN_H_RIGHT_UPPER_LEG},
    {"rightLowerLeg", GAN_H_RIGHT_LOWER_LEG},
    {"rightFoot", GAN_H_RIGHT_FOOT},
    {"rightToes", GAN_H_RIGHT_TOES},
    {"leftIndex", GAN_H_LEFT_INDEX},
    {"rightIndex", GAN_H_RIGHT_INDEX},
};

static GANHumanoid rol_de(const char* nombre) {
    if (!nombre) return GAN_H_NONE;
    for (size_t i = 0; i < sizeof ROLES / sizeof ROLES[0]; i++)
        if (strcmp(ROLES[i].nombre, nombre) == 0) return ROLES[i].rol;
    return GAN_H_NONE;
}

/* ---------------- lectura del fichero ------------------------------------ */

#define GLB_MAGIC 0x46546C67u   /* "glTF" */
#define CHUNK_JSON 0x4E4F534Ju  /* "JSON" */
#define CHUNK_BIN 0x004E4942u   /* "BIN\0" */

typedef struct {
    unsigned char* data;
    size_t size;
} FileBuf;

static bool leer_fichero(const char* path, FileBuf* fb) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    if (n <= 0 || (unsigned long)n > 512u * 1024u * 1024u) {
        fclose(f);
        return false;
    }
    fseek(f, 0, SEEK_SET);
    fb->data = malloc((size_t)n);
    if (!fb->data) {
        fclose(f);
        return false;
    }
    fb->size = fread(fb->data, 1, (size_t)n, f);
    fclose(f);
    return fb->size == (size_t)n;
}

static uint32_t rd32(const unsigned char* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

/* ---------------- acceso a accessors ------------------------------------- */

typedef struct {
    const unsigned char* bin;
    size_t binSize;
    JVal* root;
    JVal* accessors;
    JVal* bufferViews;
} Glb;

static int comp_size(uint32_t componentType) {
    switch (componentType) {
        case 5121: return 1; /* UBYTE */
        case 5123: return 2; /* USHORT */
        case 5125: return 4; /* UINT */
        case 5126: return 4; /* FLOAT */
        default: return 0;
    }
}

static int comp_count(const char* type) {
    if (!type) return 0;
    if (strcmp(type, "SCALAR") == 0) return 1;
    if (strcmp(type, "VEC3") == 0) return 3;
    if (strcmp(type, "VEC4") == 0) return 4;
    return 0;
}

/* lee el elemento 'i' del accessor como floats (0..nComp); normaliza los
 * enteros si el accessor lo pide. Devuelve false si algo no cuadra. */
static bool acc_leer(const Glb* g, int accIdx, int i, float* out, int nComp) {
    JVal* acc = jat(g->accessors, accIdx);
    if (!acc || acc->type != J_OBJ) return false;
    JVal* jbv = jget(acc, "bufferView");
    if (!jbv || jbv->type != J_NUM) return false;
    JVal* jct = jget(acc, "componentType");
    JVal* jty = jget(acc, "type");
    JVal* jcount = jget(acc, "count");
    if (!jct || jct->type != J_NUM || !jty || jty->type != J_STR || !jcount ||
        jcount->type != J_NUM)
        return false;
    int csize = comp_size((uint32_t)jct->num);
    int n = comp_count(jty->str);
    if (csize == 0 || n < nComp || i < 0 || i >= (int)jcount->num) return false;
    JVal* bv = jat(g->bufferViews, (int)jbv->num);
    if (!bv || bv->type != J_OBJ) return false;
    JVal* jbo = jget(bv, "byteOffset");
    JVal* jbl = jget(bv, "byteLength");
    JVal* jbs = jget(bv, "byteStride");
    size_t bvOff = jbo && jbo->type == J_NUM ? (size_t)jbo->num : 0;
    size_t bvLen = jbl && jbl->type == J_NUM ? (size_t)jbl->num : 0;
    size_t stride = jbs && jbs->type == J_NUM && jbs->num > 0
                        ? (size_t)jbs->num
                        : (size_t)(csize * n);
    JVal* jao = jget(acc, "byteOffset");
    size_t accOff = jao && jao->type == J_NUM ? (size_t)jao->num : 0;
    size_t off = bvOff + accOff + (size_t)i * stride;
    if (stride < (size_t)(csize * n)) return false;
    if (off + (size_t)(csize * n) > g->binSize) return false;
    if (bvLen && off + (size_t)(csize * n) > bvOff + bvLen) return false;
    bool norm = false;
    JVal* jnorm = jget(acc, "normalized");
    if (jnorm && jnorm->type == J_BOOL && jnorm->num == 1) norm = true;
    for (int c = 0; c < nComp; c++) {
        const unsigned char* p = g->bin + off + (size_t)c * csize;
        float v;
        switch ((uint32_t)jct->num) {
            case 5121: v = (float)p[0] / (norm ? 255.0f : 1.0f); break;
            case 5123: v = (float)(p[0] | (p[1] << 8)) / (norm ? 65535.0f : 1.0f); break;
            case 5125: v = (float)rd32(p); break;
            default: {
                float f;
                memcpy(&f, p, 4);
                v = f;
            }
        }
        out[c] = v;
    }
    return true;
}

/* ---------------- carga --------------------------------------------------- */

static void trs_de_nodo(JVal* node, GANTransform* rest) {
    memset(rest, 0, sizeof *rest);
    rest->rot.w = 1;
    rest->scale = (GANVec3){1, 1, 1};
    JVal* jt = jget(node, "translation");
    if (jt && jt->type == J_ARR && jt->n >= 3) {
        rest->pos = (GANVec3){(float)jat(jt, 0)->num, (float)jat(jt, 1)->num,
                              (float)jat(jt, 2)->num};
    }
    JVal* jr = jget(node, "rotation");
    if (jr && jr->type == J_ARR && jr->n >= 4) {
        rest->rot = (GANQuat){(float)jat(jr, 0)->num, (float)jat(jr, 1)->num,
                              (float)jat(jr, 2)->num, (float)jat(jr, 3)->num};
    }
    JVal* js = jget(node, "scale");
    if (js && js->type == J_ARR && js->n >= 3) {
        rest->scale = (GANVec3){(float)jat(js, 0)->num, (float)jat(js, 1)->num,
                                (float)jat(js, 2)->num};
    }
    /* nodo con matriz: descomposición estándar TRS (glTF column-major) */
    JVal* jm = jget(node, "matrix");
    if (jm && jm->type == J_ARR && jm->n >= 16) {
        float m[16];
        for (int i = 0; i < 16; i++) m[i] = (float)jat(jm, i)->num;
        rest->pos = (GANVec3){m[12], m[13], m[14]};
        float sx = sqrtf(m[0] * m[0] + m[1] * m[1] + m[2] * m[2]);
        float sy = sqrtf(m[4] * m[4] + m[5] * m[5] + m[6] * m[6]);
        float sz = sqrtf(m[8] * m[8] + m[9] * m[9] + m[10] * m[10]);
        rest->scale = (GANVec3){sx, sy, sz};
        float r00 = m[0] / sx, r10 = m[1] / sx, r20 = m[2] / sx;
        float r01 = m[4] / sy, r11 = m[5] / sy, r21 = m[6] / sy;
        float r02 = m[8] / sz, r12 = m[9] / sz, r22 = m[10] / sz;
        float trace = r00 + r11 + r22;
        if (trace > 0) {
            float s = sqrtf(trace + 1) * 2;
            rest->rot = (GANQuat){(r21 - r12) / s, (r02 - r20) / s,
                                  (r10 - r01) / s, 0.25f * s};
        } else if (r00 > r11 && r00 > r22) {
            float s = sqrtf(1 + r00 - r11 - r22) * 2;
            rest->rot = (GANQuat){0.25f * s, (r01 + r10) / s, (r02 + r20) / s,
                                  (r21 - r12) / s};
        } else if (r11 > r22) {
            float s = sqrtf(1 + r11 - r00 - r22) * 2;
            rest->rot = (GANQuat){(r01 + r10) / s, 0.25f * s, (r12 + r21) / s,
                                  (r02 - r20) / s};
        } else {
            float s = sqrtf(1 + r22 - r00 - r11) * 2;
            rest->rot = (GANQuat){(r02 + r20) / s, (r12 + r21) / s, 0.25f * s,
                                  (r10 - r01) / s};
        }
    }
}

GANResult GAN_LoadGLB(const char* path, GANLoadResult* out) {
    if (out) memset(out, 0, sizeof *out);
    if (!path) return GAN_ERR_ARG;
    FileBuf fb;
    if (!leer_fichero(path, &fb)) return GAN_ERR_NOT_FOUND;

    Glb g;
    memset(&g, 0, sizeof g);
    JVal* root = NULL;
    int* padre = NULL;
    int* id = NULL;
    unsigned char* querido = NULL;
    GANResult res = GAN_ERR_ARG;

    if (fb.size < 20 || rd32(fb.data) != GLB_MAGIC || rd32(fb.data + 4) != 2) {
        goto fin;
    }
    uint32_t jsonLen = rd32(fb.data + 12);
    if (12 + 8 + (uint64_t)jsonLen > fb.size) goto fin;
    const unsigned char* jsonBytes = fb.data + 20;
    char* json = malloc((size_t)jsonLen + 1);
    if (!json) goto fin;
    memcpy(json, jsonBytes, jsonLen);
    json[jsonLen] = 0;
    const char* p = json;
    root = jparse(&p, 0);
    free(json);
    if (!root || root->type != J_OBJ) goto fin;

    /* chunk BIN (opcional: un esqueleto estático no lo necesita) */
    size_t off = 20 + jsonLen;
    off = (off + 3) & ~(size_t)3;
    if (off + 8 <= fb.size) {
        uint32_t len2 = rd32(fb.data + off);
        uint32_t type2 = rd32(fb.data + off + 4);
        if (type2 == CHUNK_BIN && off + 8 + (uint64_t)len2 <= fb.size) {
            g.bin = fb.data + off + 8;
            g.binSize = len2;
        }
    }

    g.root = root;
    g.accessors = jget(root, "accessors");
    g.bufferViews = jget(root, "bufferViews");
    JVal* nodes = jget(root, "nodes");
    JVal* anims = jget(root, "animations");
    if (!nodes || nodes->type != J_ARR) goto fin;

    /* jerarquía: padre de cada nodo (glTF no garantiza orden padres primero) */
    int nNodes = nodes->n;
    padre = malloc((size_t)nNodes * sizeof(int));
    id = malloc((size_t)nNodes * sizeof(int));
    querido = calloc((size_t)nNodes, 1);
    if (!padre || !id || !querido) goto fin;
    for (int i = 0; i < nNodes; i++) {
        padre[i] = -1;
        id[i] = -1;
    }
    for (int i = 0; i < nNodes; i++) {
        JVal* ch = jget(jat(nodes, i), "children");
        if (!ch || ch->type != J_ARR) continue;
        for (int c = 0; c < ch->n; c++) {
            JVal* cj = jat(ch, c);
            if (cj && cj->type == J_NUM && cj->num >= 0 && cj->num < nNodes)
                padre[(int)cj->num] = i;
        }
    }

    /* huesos queridos: con animaciones, los nodos animados + sus ancestros
     * (un .VRM real tiene cientos de nodos de malla); sin animaciones, los
     * nodos nombrados (esqueleto estático puro) */
    if (anims && anims->type == J_ARR) {
        for (int a = 0; a < anims->n; a++) {
            JVal* chs = jget(jat(anims, a), "channels");
            if (!chs || chs->type != J_ARR) continue;
            for (int c = 0; c < chs->n; c++) {
                JVal* tgt = jget(jat(chs, c), "target");
                JVal* nd = jget(tgt, "node");
                if (nd && nd->type == J_NUM && nd->num >= 0 &&
                    nd->num < nNodes) {
                    int n = (int)nd->num;
                    while (n >= 0 && !querido[n]) {
                        querido[n] = 1;
                        n = padre[n];
                    }
                }
            }
        }
    } else {
        for (int i = 0; i < nNodes; i++) {
            JVal* jname = jget(jat(nodes, i), "name");
            if (jname && jname->type == J_STR) querido[i] = 1;
        }
    }

    /* definir huesos: recursivo desde raíces garantiza padres primero */
    for (int i = 0; i < nNodes; i++) {
        if (padre[i] != -1 || !querido[i]) continue;
        /* pila iterativa (sin recursión): nodo, definir, apilar hijos */
        int pila[256];
        int sp = 0;
        pila[sp++] = i;
        while (sp > 0) {
            int n = pila[--sp];
            if (id[n] != -1 || !querido[n]) continue;
            JVal* node = jat(nodes, n);
            JVal* jname = jget(node, "name");
            const char* nombre = jname && jname->type == J_STR
                                     ? jname->str
                                     : NULL;
            if (!nombre) continue; /* sin nombre no hay schema posible */
            int bid = GAN_DefineBone(nombre, padre[n] >= 0 ? id[padre[n]] : -1,
                                     rol_de(nombre));
            if (bid >= 0) {
                id[n] = bid;
                GANTransform rest;
                trs_de_nodo(node, &rest);
                GAN_SetRest(bid, &rest);
                out->bones++;
            }
            JVal* ch = jget(node, "children");
            if (ch && ch->type == J_ARR && sp < 250) {
                for (int c = 0; c < ch->n && sp < 250; c++) {
                    JVal* cj = jat(ch, c);
                    if (cj && cj->type == J_NUM && cj->num >= 0 &&
                        cj->num < nNodes)
                        pila[sp++] = (int)cj->num;
                }
            }
        }
    }

    /* animaciones -> clips (opcional: un .VRM estático no lleva) */
    if (!anims || anims->type != J_ARR) {
        res = GAN_OK;
        goto fin;
    }
    for (int a = 0; a < anims->n; a++) {
        JVal* anim = jat(anims, a);
        JVal* samplers = jget(anim, "samplers");
        JVal* chs = jget(anim, "channels");
        if (!samplers || samplers->type != J_ARR || !chs ||
            chs->type != J_ARR)
            continue;

        /* duración: último keyframe de los inputs */
        float dur = 0;
        for (int s = 0; s < samplers->n; s++) {
            JVal* inp = jget(jat(samplers, s), "input");
            if (!inp || inp->type != J_NUM) continue;
            int count = 0;
            JVal* acc = jat(g.accessors, (int)inp->num);
            JVal* jc = jget(acc, "count");
            if (jc && jc->type == J_NUM) count = (int)jc->num;
            for (int k = 0; k < count; k++) {
                float t;
                if (acc_leer(&g, (int)inp->num, k, &t, 1) && t > dur)
                    dur = t;
            }
        }
        if (dur <= 0) continue;

        JVal* jname = jget(anim, "name");
        char nombre[GAN_MAX_NAME + 1];
        if (jname && jname->type == J_STR && jname->str[0])
            snprintf(nombre, sizeof nombre, "%s", jname->str);
        else
            snprintf(nombre, sizeof nombre, "anim%d", a);
        if (GAN_ClipId(nombre) != -1) continue; /* duplicado honesto */
        int clip = GAN_ClipBegin(nombre, dur);
        if (clip < 0) continue;

        for (int c = 0; c < chs->n; c++) {
            JVal* ch = jat(chs, c);
            JVal* jsm = jget(ch, "sampler");
            JVal* tgt = jget(ch, "target");
            JVal* jpath = jget(tgt, "path");
            JVal* jnode = jget(tgt, "node");
            if (!jsm || jsm->type != J_NUM || !jpath || jpath->type != J_STR ||
                !jnode || jnode->type != J_NUM || jnode->num >= nNodes ||
                id[(int)jnode->num] < 0)
                continue;
            GANChannel canal;
            int nComp;
            if (strcmp(jpath->str, "rotation") == 0) {
                canal = GAN_CH_ROT;
                nComp = 4;
            } else if (strcmp(jpath->str, "translation") == 0) {
                canal = GAN_CH_POS;
                nComp = 3;
            } else if (strcmp(jpath->str, "scale") == 0) {
                canal = GAN_CH_SCALE;
                nComp = 3;
            } else {
                continue; /* weights y morph targets: fuera de alcance */
            }
            JVal* sm = jat(samplers, (int)jsm->num);
            JVal* jinp = jget(sm, "input");
            JVal* jout = jget(sm, "output");
            if (!jinp || jinp->type != J_NUM || !jout || jout->type != J_NUM)
                continue;
            JVal* accIn = jat(g.accessors, (int)jinp->num);
            JVal* jc = jget(accIn, "count");
            int count = jc && jc->type == J_NUM ? (int)jc->num : 0;
            if (count <= 0 || count > 65536) continue;
            float* tiempos = malloc((size_t)count * sizeof(float));
            /* empaquetado: nComp floats por keyframe, tal y como el
             * núcleo copia a la arena */
            float* valores = malloc((size_t)count * (size_t)nComp *
                                    sizeof(float));
            if (!tiempos || !valores) {
                free(tiempos);
                free(valores);
                continue;
            }
            bool okT = true, okV = true;
            for (int k = 0; k < count && okT; k++)
                okT = acc_leer(&g, (int)jinp->num, k, &tiempos[k], 1);
            for (int k = 0; k < count && okV; k++)
                okV = acc_leer(&g, (int)jout->num, k, &valores[k * nComp],
                               nComp);
            if (okT && okV) {
                if (GAN_Track(clip, id[(int)jnode->num], canal, tiempos,
                              valores, count) != GAN_OK) {
                    /* no cabe en la arena: pista descartada, el resto del
                     * clip sigue (degradación honesta) */
                }
            }
            free(tiempos);
            free(valores);
        }
        int idc = GAN_ClipEnd();
        if (idc >= 0 && out->clips < 16) {
            JVal* jn2 = jget(anim, "name");
            snprintf(out->clipNames[out->clips++], GAN_MAX_NAME + 1, "%s",
                     jn2 && jn2->type == J_STR && jn2->str[0] ? jn2->str
                                                              : nombre);
        }
    }

    res = GAN_OK;

fin:
    free(padre);
    free(id);
    free(querido);
    jfree(root);
    free(fb.data);
    return res;
}
