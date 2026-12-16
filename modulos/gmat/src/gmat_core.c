/* gmat — núcleo C99. Ver gmat.h y docs/MOTOR.md. */
#include "gmat.h"

#include <string.h>

#define GMAT_MAX_NAME 31
#define GMAT_KEY_CLASS_SHIFT 56
#define GMAT_KEY_DEPTH_SHIFT 32

static size_t strncpy_name(char* dst, const char* src) {
    size_t i = 0;
    for (; src[i] != '\0' && i < GMAT_MAX_NAME; i++) dst[i] = src[i];
    dst[i] = '\0';
    return i;
}

GMatResult GMAT_Init(GMatSystem* s, GMatDef* mat_storage, int max_mats,
                     char* name_storage, size_t name_cap, int* next_storage) {
    if (!s || !mat_storage || max_mats < 1 || !name_storage || !next_storage) {
        return GMAT_ERR_ARG;
    }
    if (name_cap < (size_t)max_mats * (GMAT_MAX_NAME + 1)) {
        return GMAT_ERR_ARG;
    }
    memset(s, 0, sizeof *s);
    s->mats = mat_storage;
    s->names = name_storage;
    s->next = next_storage;
    s->max_mats = max_mats;
    for (int i = 0; i < max_mats; i++) s->next[i] = -1;

    /* material por defecto, id 0 (T2/G2) */
    GMatDef def;
    memset(&def, 0, sizeof def);
    def.name = "default";
    def.cls = GMAT_CL_OPAQUE;
    def.state.depth_write = true;
    def.state.cull_back = true;

    strncpy_name(s->names, def.name);
    s->mats[0] = def;
    s->mats[0].name = s->names;
    s->count = 1;

    return GMAT_OK;
}

GMatResult GMAT_Register(GMatSystem* s, const GMatDef* def, int* out_id) {
    if (!s || !def || !def->name || def->name[0] == '\0') return GMAT_ERR_ARG;
    if (def->sort_off < -8 || def->sort_off > 7) return GMAT_ERR_ARG;
    if (def->cls >= GMAT_CL_COUNT) return GMAT_ERR_ARG;
    if (s->count >= s->max_mats) return GMAT_ERR_FULL;

    for (int i = 0; i < s->count; i++) {
        if (strcmp(s->names + (size_t)i * (GMAT_MAX_NAME + 1),
                   def->name) == 0) {
            return GMAT_ERR_DUP;
        }
    }

    int id = s->count;
    char* slot = s->names + (size_t)id * (GMAT_MAX_NAME + 1);
    strncpy_name(slot, def->name);

    GMatDef copy = *def;
    copy.name = slot;
    s->mats[id] = copy;
    s->next[id] = -1;
    s->count++;
    if (out_id) *out_id = id;
    return GMAT_OK;
}

int GMAT_Find(const GMatSystem* s, const char* name) {
    if (!s || !name) return -1;
    for (int i = 0; i < s->count; i++) {
        if (strcmp(s->names + (size_t)i * (GMAT_MAX_NAME + 1), name) == 0) {
            return i;
        }
    }
    return -1;
}

int GMAT_DefaultId(const GMatSystem* s) { return s ? 0 : -1; }

const GMatDef* GMAT_Get(const GMatSystem* s, int id) {
    if (!s || id < 0 || id >= s->count) return NULL;
    return &s->mats[id];
}

uint32_t GMAT_StateHash(const GMatState* st) {
    if (!st) return 0;
    uint32_t h = 2166136261u; /* FNV-1a de la era, 4 campos planos */
    unsigned char b[4];
    b[0] = st->blend ? 1 : 0;
    b[1] = st->depth_write ? 1 : 0;
    b[2] = st->cull_back ? 1 : 0;
    b[3] = (unsigned char)(st->alpha_ref > 0.0f ? 1 : 0);
    for (int i = 0; i < 4; i++) {
        h ^= b[i];
        h *= 16777619u;
    }
    return h;
}

static int class_of(const GMatDef* d) {
    if (d->state.blend) return GMAT_CL_ALPHA; /* mezcla → cola transparente */
    return d->cls; /* opaco y perforado quedan en su clase (pase opaco) */
}

GMatResult GMAT_QueueInit(GMatSystem* s, uint64_t* key_storage,
                          uint16_t* idx_storage, uint64_t* tmp_key,
                          uint16_t* tmp_idx, int max_items) {
    if (!s || !key_storage || !idx_storage || !tmp_key || !tmp_idx ||
        max_items < 1 || max_items > 65535) {
        return GMAT_ERR_ARG;
    }
    s->keys = key_storage;
    s->idx = idx_storage;
    s->tmp_keys = tmp_key;
    s->tmp_idx = tmp_idx;
    s->max_items = max_items;
    s->items = 0;
    s->last_state = 0;
    return GMAT_OK;
}

GMatResult GMAT_Submit(GMatSystem* s, int mat_id, float depth,
                       GMatKeyMode mode, uint32_t seq) {
    if (!s || mat_id < 0 || mat_id >= s->count) return GMAT_ERR_ARG;
    if (depth < 0.0f) depth = 0.0f;
    if (depth > 1.0f) depth = 1.0f;
    if (s->items >= s->max_items) {
        s->stats.ooms++;
        return GMAT_ERR_FULL;
    }

    const GMatDef* d = &s->mats[mat_id];
    int cls = class_of(d);
    int clamped = cls + d->sort_off;
    if (clamped < 0) clamped = 0;
    if (clamped > 255) clamped = 255;

    uint32_t d24 = (uint32_t)(depth * 16777215.0f);
    if (mode == GMAT_SORT_DEPTH) d24 = 16777215u - d24; /* lejos primero */

    uint64_t key = ((uint64_t)(uint8_t)clamped << GMAT_KEY_CLASS_SHIFT) |
                   ((uint64_t)d24 << GMAT_KEY_DEPTH_SHIFT) |
                   (uint64_t)(uint32_t)seq;

    s->keys[s->items] = key;
    s->idx[s->items] = (uint16_t)mat_id;
    s->items++;
    s->stats.submits++;
    return GMAT_OK;
}

void GMAT_Sort(GMatSystem* s) {
    if (!s || s->items < 2) {
        if (s) s->stats.sorted++;
        return;
    }
    /* LSD radix estable: 4 pasadas de 16 bits, counts de 65536 */
    static uint16_t count[65536];
    for (int pass = 0; pass < 4; pass++) {
        int shift = pass * 16;
        memset(count, 0, sizeof count);
        for (int i = 0; i < s->items; i++) {
            count[(uint16_t)(s->keys[i] >> shift)]++;
        }
        uint32_t sum = 0;
        for (uint32_t b = 0; b < 65536; b++) {
            uint16_t c = count[b];
            count[b] = (uint16_t)sum;
            sum += c;
        }
        for (int i = 0; i < s->items; i++) {
            uint16_t b = (uint16_t)(s->keys[i] >> shift);
            int pos = count[b]++;
            s->tmp_keys[pos] = s->keys[i];
            s->tmp_idx[pos] = s->idx[i];
        }
        memcpy(s->keys, s->tmp_keys, sizeof(uint64_t) * (size_t)s->items);
        memcpy(s->idx, s->tmp_idx, sizeof(uint16_t) * (size_t)s->items);
    }
    s->stats.sorted++;
}

int GMAT_QueueCount(const GMatSystem* s) { return s ? s->items : 0; }

/* dibuja UN material y toda su cadena next_pass (misma clave: no ocupa
 * hueco de cola); cada eslabón aplica su estado a la cache. */
GMatResult GMAT_SetNextPass(GMatSystem* s, int id, int next_id) {
    if (!s) return GMAT_ERR_ARG;
    if (id < 0 || id >= s->count) return GMAT_ERR_ARG;
    if (next_id == -1) { s->next[id] = -1; return GMAT_OK; }
    if (next_id < 0 || next_id >= s->count) return GMAT_ERR_ARG;
    if (next_id == id) return GMAT_ERR_ARG;      /* auto-ciclo */
    /* la cadena resultante no debe cerrar ciclo (check O(prof)) */
    int cur = s->next[next_id];
    int steps = 0;
    while (cur >= 0 && steps++ <= s->count) {
        if (cur == id) return GMAT_ERR_ARG;      /* cerraría ciclo */
        cur = s->next[cur];
    }
    s->next[id] = next_id;
    return GMAT_OK;
}

int GMAT_NextPass(const GMatSystem* s, int id) {
    if (!s || id < 0 || id >= s->count) return -1;
    return s->next[id];
}

static int walk_one(GMatSystem* s, int mat_id, int first) {
    int draws = 0;
    int id = mat_id;
    int steps = 0;
    while (id >= 0 && steps++ <= s->count) {
        const GMatDef* d = &s->mats[id];
        uint64_t st = GMAT_StateHash(&d->state);
        if (first || st != s->last_state) s->stats.state_changes++;
        s->last_state = st;
        first = 0;
        draws++;
        if (draws > 0 && id != mat_id) s->stats.chain_draws++;
        id = s->next[id];
    }
    return draws;
}

int GMAT_Walk(GMatSystem* s) {
    if (!s) return 0;
    int draws = 0;
    for (int i = 0; i < s->items; i++) {
        draws += walk_one(s, s->idx[i], i == 0);
    }
    return draws;
}

uint64_t GMAT_QueueKey(const GMatSystem* s, int i) {
    if (!s || i < 0 || i >= s->items) return 0;
    return s->keys[i];
}

int GMAT_QueueMat(const GMatSystem* s, int i) {
    if (!s || i < 0 || i >= s->items) return -1;
    return s->idx[i];
}

const GMatStats* GMAT_Stats(const GMatSystem* s) {
    return s ? &s->stats : NULL;
}
