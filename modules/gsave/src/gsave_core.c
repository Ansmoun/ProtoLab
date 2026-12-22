/* gsave — núcleo del módulo 13 (Guardado de datos). Diseño: docs/ENGINE.md. */
#define _POSIX_C_SOURCE 200809L

#include "gsave.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#define GSV_HAS_UNISTD 1
#endif

#define GSV_MAGIC "GSV1"
#define GSV_FMT_VERSION 2
#define GSV_FMT_V1 1
#define GSV_HDR 20
#define GSV_FLAG_CRC 1u
#define GSV_DEF_BLOCKS 64
#define GSV_DEF_BYTES (256u * 1024u)
#define GSV_MAX_MIGRATIONS 32

typedef struct {
    char name[GSV_MAX_NAME + 1];
    uint8_t kind;
    uint16_t version;
    uint32_t len;
    uint8_t* data;
} GsvEntry;

typedef struct {
    char name[GSV_MAX_NAME + 1];
    uint16_t from;
    GSvMigrator fn;
} GsvMigration;

/* GSvReader vive en gsave.h (los migradores pueden construirlo). */

struct GSvWriter {
    uint8_t* buf;
    uint32_t cap;
    uint32_t len;
    bool failed;
};

/* ---------------- estado global (singleton, como rlight) ------------- */

static GsvEntry* g_entries;
static uint32_t g_count;
static uint32_t g_maxBlocks;
static uint8_t* g_arena;
static uint32_t g_arenaCap;
static uint32_t g_arenaUsed;
static char* g_path;
static char* g_tmpPath;
static char* g_bakPath;
static GSvIntegrity g_integrity;
static uint32_t g_compress;
static uint32_t g_autosaveMs;
static uint32_t g_syncWrites;
static float g_autosaveElapsed;
static bool g_dirty;
static bool g_inited;
static GsvMigration g_migrations[GSV_MAX_MIGRATIONS];
static uint32_t g_migrationCount;
static GSvStats g_stats;

/* ---------------- CRC32 IEEE 0xEDB88320 ------------------------------ */

static uint32_t g_crcTable[256];
static bool g_crcReady;

static void crc_init(void) {
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t c = i;
        for (int k = 0; k < 8; k++)
            c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        g_crcTable[i] = c;
    }
    g_crcReady = true;
}

uint32_t GSv_Crc32(const void* data, uint32_t len) {
    if (!g_crcReady) crc_init();
    const uint8_t* p = (const uint8_t*)data;
    uint32_t c = 0xFFFFFFFFu;
    for (uint32_t i = 0; i < len; i++)
        c = g_crcTable[(c ^ p[i]) & 0xFFu] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

/* ---------------- serialización little-endian fija ------------------- */

static void put_u16(uint8_t* p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)(v >> 8);
}

static void put_u32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static void put_u64(uint8_t* p, uint64_t v) {
    put_u32(p, (uint32_t)(v & 0xFFFFFFFFu));
    put_u32(p + 4, (uint32_t)(v >> 32));
}

static void put_f64(uint8_t* p, double v) {
    uint64_t bits;
    memcpy(&bits, &v, 8);
    put_u64(p, bits);
}

static uint16_t get_u16(const uint8_t* p) {
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t get_u32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static uint64_t get_u64(const uint8_t* p) {
    return (uint64_t)get_u32(p) | ((uint64_t)get_u32(p + 4) << 32);
}

static double get_f64(const uint8_t* p) {
    uint64_t bits = get_u64(p);
    double v;
    memcpy(&v, &bits, 8);
    return v;
}


/* ---------------- RLE adaptativo (época: pares cuenta+valor) --------- */

static uint32_t rle_encode(const uint8_t* in, uint32_t n, uint8_t* out,
                           uint32_t cap) {
    uint32_t o = 0, i = 0;
    while (i < n) {
        uint8_t v = in[i];
        uint32_t run = 1;
        while (i + run < n && in[i + run] == v && run < 255u) run++;
        if (o + 2u > cap) return 0;
        out[o++] = (uint8_t)run;
        out[o++] = v;
        i += run;
    }
    return o;
}

static uint32_t rle_decode(const uint8_t* in, uint32_t n, uint8_t* out,
                           uint32_t rawLen) {
    uint32_t o = 0, i = 0;
    while (i + 2u <= n) {
        uint32_t cnt = in[i];
        if (cnt == 0 || o + cnt > rawLen) return 0;
        memset(out + o, in[i + 1], cnt);
        o += cnt;
        i += 2;
    }
    if (i != n || o != rawLen) return 0;
    return o;
}

/* ---------------- arena bump (presupuesto fijo, cero oculto) --------- */

static uint8_t* arena_alloc(uint32_t n) {
    if ((uint64_t)g_arenaUsed + (uint64_t)n > (uint64_t)g_arenaCap) return NULL;
    uint8_t* p = g_arena + g_arenaUsed;
    g_arenaUsed += n;
    return p;
}

/* ---------------- validación de nombres ------------------------------ */

static bool name_valid(const char* name) {
    if (!name || name[0] == '\0') return false;
    size_t n = strlen(name);
    return n <= GSV_MAX_NAME;
}

/* ---------------- estado del contenedor ------------------------------ */

static void clear_state(void) {
    g_count = 0;
    g_arenaUsed = 0;
}

static GsvEntry* find_entry(const char* name) {
    for (uint32_t i = 0; i < g_count; i++)
        if (strcmp(g_entries[i].name, name) == 0) return &g_entries[i];
    return NULL;
}

static GSvResult set_entry(const char* name, uint8_t kind, const void* data,
                           uint32_t len, uint16_t version) {
    if (!name_valid(name)) return GSV_ERR_ARG;
    if (!data && len > 0) return GSV_ERR_ARG;
    GsvEntry* e = find_entry(name);
    if (e) {
        if (e->kind == kind && len <= e->len) {
            if (len > 0) memcpy(e->data, data, len);
            e->len = len;
            if (kind == GSV_KIND_BLOCK) e->version = version;
            g_dirty = true;
            return GSV_OK;
        }
        uint8_t* nd = arena_alloc(len);
        if (!nd) return GSV_ERR_FULL;
        if (len > 0) memcpy(nd, data, len);
        e->kind = kind;
        e->version = (kind == GSV_KIND_BLOCK) ? version : 0;
        e->data = nd;
        e->len = len;
        g_stats.bytes = g_arenaUsed;
        g_dirty = true;
        return GSV_OK;
    }
    if (g_count >= g_maxBlocks) return GSV_ERR_FULL;
    uint8_t* nd = arena_alloc(len);
    if (!nd) return GSV_ERR_FULL;
    if (len > 0) memcpy(nd, data, len);
    e = &g_entries[g_count++];
    memset(e, 0, sizeof *e);
    strcpy(e->name, name);
    e->kind = kind;
    e->version = (kind == GSV_KIND_BLOCK) ? version : 0;
    e->data = nd;
    e->len = len;
    g_stats.blocks = g_count;
    g_stats.bytes = g_arenaUsed;
    g_dirty = true;
    return GSV_OK;
}

/* ---------------- ciclo de vida --------------------------------------- */

GSvResult GSv_Init(const GSvConfig* cfg) {
    if (g_inited) GSv_Shutdown();

    GSvConfig def;
    if (!cfg) {
        def.path = "gsave.bin";
        def.integrity = GSV_INTEGRITY_MIRROR;
        def.maxBlocks = 0;
        def.maxBytes = 0;
        def.autosaveMs = 0;
        def.syncWrites = 0;
        def.compress = 0;
        cfg = &def;
    }
    if (!cfg->path || cfg->path[0] == '\0') return GSV_ERR_ARG;

    g_maxBlocks = cfg->maxBlocks ? cfg->maxBlocks : GSV_DEF_BLOCKS;
    g_arenaCap = cfg->maxBytes ? cfg->maxBytes : GSV_DEF_BYTES;
    g_integrity = cfg->integrity;
    g_compress = cfg->compress;
    g_autosaveMs = cfg->autosaveMs;
    g_syncWrites = cfg->syncWrites;

    g_entries = (GsvEntry*)calloc(g_maxBlocks, sizeof(GsvEntry));
    g_arena = (uint8_t*)malloc(g_arenaCap);
    size_t plen = strlen(cfg->path);
    g_path = (char*)malloc(plen + 1);
    g_tmpPath = (char*)malloc(plen + 5);
    g_bakPath = (char*)malloc(plen + 5);
    if (!g_entries || !g_arena || !g_path || !g_tmpPath || !g_bakPath) {
        GSv_Shutdown();
        return GSV_ERR_IO;
    }
    memcpy(g_path, cfg->path, plen + 1);
    snprintf(g_tmpPath, plen + 5, "%s.tmp", cfg->path);
    snprintf(g_bakPath, plen + 5, "%s.bak", cfg->path);

    g_count = 0;
    g_arenaUsed = 0;
    g_dirty = true;
    g_autosaveElapsed = 0.0f;
    g_migrationCount = 0;
    memset(&g_stats, 0, sizeof g_stats);
    g_stats.arenaCap = g_arenaCap;
    if (!g_crcReady) crc_init();
    g_inited = true;
    return GSV_OK;
}

void GSv_Shutdown(void) {
    free(g_entries);
    free(g_arena);
    free(g_path);
    free(g_tmpPath);
    free(g_bakPath);
    g_entries = NULL;
    g_arena = NULL;
    g_path = NULL;
    g_tmpPath = NULL;
    g_bakPath = NULL;
    g_count = 0;
    g_arenaUsed = 0;
    g_arenaCap = 0;
    g_maxBlocks = 0;
    g_dirty = false;
    g_inited = false;
    g_migrationCount = 0;
    memset(&g_stats, 0, sizeof g_stats);
}

bool GSv_Tick(float deltaSeconds) {
    if (!g_inited || g_autosaveMs == 0) return false;
    if (!g_dirty) {
        g_autosaveElapsed = 0.0f;
        return false;
    }
    g_autosaveElapsed += deltaSeconds * 1000.0f;
    if (g_autosaveElapsed >= (float)g_autosaveMs) {
        g_autosaveElapsed = 0.0f;
        return GSv_Commit() == GSV_OK;
    }
    return false;
}

/* ---------------- clave-valor ----------------------------------------- */

GSvResult GSv_SetInt(const char* key, int64_t v) {
    uint8_t b[8];
    put_u64(b, (uint64_t)v);
    return set_entry(key, GSV_KIND_I64, b, 8, 0);
}

int64_t GSv_GetInt(const char* key, int64_t defecto) {
    GsvEntry* e = (g_inited && key) ? find_entry(key) : NULL;
    if (!e || e->kind != GSV_KIND_I64 || e->len != 8) return defecto;
    return (int64_t)get_u64(e->data);
}

GSvResult GSv_SetFloat(const char* key, double v) {
    uint8_t b[8];
    put_f64(b, v);
    return set_entry(key, GSV_KIND_F64, b, 8, 0);
}

double GSv_GetFloat(const char* key, double defecto) {
    GsvEntry* e = (g_inited && key) ? find_entry(key) : NULL;
    if (!e || e->kind != GSV_KIND_F64 || e->len != 8) return defecto;
    return get_f64(e->data);
}

GSvResult GSv_SetBool(const char* key, bool v) {
    uint8_t b = v ? 1u : 0u;
    return set_entry(key, GSV_KIND_BOOL, &b, 1, 0);
}

bool GSv_GetBool(const char* key, bool defecto) {
    GsvEntry* e = (g_inited && key) ? find_entry(key) : NULL;
    if (!e || e->kind != GSV_KIND_BOOL || e->len != 1) return defecto;
    return e->data[0] != 0;
}

GSvResult GSv_SetString(const char* key, const char* v) {
    if (!v) return GSV_ERR_ARG;
    uint32_t len = (uint32_t)strlen(v) + 1u;
    return set_entry(key, GSV_KIND_STR, v, len, 0);
}

const char* GSv_GetString(const char* key, const char* defecto) {
    GsvEntry* e = (g_inited && key) ? find_entry(key) : NULL;
    if (!e || e->kind != GSV_KIND_STR || e->len == 0) return defecto;
    e->data[e->len - 1u] = 0;
    return (const char*)e->data;
}

GSvResult GSv_SetBytes(const char* key, const void* data, uint32_t len) {
    return set_entry(key, GSV_KIND_BYTES, data, len, 0);
}

uint32_t GSv_GetBytes(const char* key, void* buf, uint32_t cap) {
    GsvEntry* e = (g_inited && key) ? find_entry(key) : NULL;
    if (!e || e->kind != GSV_KIND_BYTES || !buf || e->len > cap) return 0;
    if (e->len > 0) memcpy(buf, e->data, e->len);
    return e->len;
}

bool GSv_HasKey(const char* key) {
    return (g_inited && key && find_entry(key) != NULL);
}

GSvKind GSv_GetKind(const char* key) {
    GsvEntry* e = (g_inited && key) ? find_entry(key) : NULL;
    return e ? (GSvKind)e->kind : GSV_KIND_NONE;
}

void GSv_DeleteKey(const char* key) {
    if (!g_inited || !key) return;
    for (uint32_t i = 0; i < g_count; i++) {
        if (strcmp(g_entries[i].name, key) == 0) {
            if (i + 1 < g_count)
                memmove(&g_entries[i], &g_entries[i + 1],
                        (g_count - i - 1) * sizeof(GsvEntry));
            g_count--;
            g_stats.blocks = g_count;
            g_dirty = true;
            return;
        }
    }
}

int GSv_KeyCount(void) {
    return g_inited ? (int)g_count : 0;
}

const char* GSv_KeyAt(int index) {
    if (!g_inited || index < 0 || (uint32_t)index >= g_count) return NULL;
    return g_entries[index].name;
}

/* Defrag: la arena bump nunca devuelve bytes; sobreescrituras que cambian
 * de tamaño y borrados dejan huecos muertos. Compactación en sitio: las
 * entradas viven en orden de inserción y su destino acumulado nunca pasa
 * del final de la arena, así que un memmove por entrada (seguro con
 * solape) basta. Época: el mismo truco del "garbage collect" de la SRAM
 * de cartucho — recorrer y pegar hacia atrás. */
GSvResult GSv_Defrag(uint32_t* bytesReclamados) {
    if (!g_inited) return GSV_ERR_ARG;
    uint32_t before = g_arenaUsed;
    uint32_t destination = 0;
    for (uint32_t i = 0; i < g_count; i++) {
        GsvEntry* e = &g_entries[i];
        if (e->len == 0) continue;
        if (e->data != g_arena + destination)
            memmove(g_arena + destination, e->data, e->len);
        e->data = g_arena + destination;
        destination += e->len;
    }
    g_arenaUsed = destination;
    g_stats.bytes = destination;
    if (bytesReclamados) *bytesReclamados = before - destination;
    return GSV_OK;
}

/* ---------------- bloques --------------------------------------------- */

GSvResult GSv_PutBlock(const char* name, uint16_t version, const void* data,
                       uint32_t len) {
    return set_entry(name, GSV_KIND_BLOCK, data, len, version);
}

const void* GSv_GetBlock(const char* name, uint16_t* version, uint32_t* len) {
    GsvEntry* e = (g_inited && name) ? find_entry(name) : NULL;
    if (!e || e->kind != GSV_KIND_BLOCK) return NULL;
    if (version) *version = e->version;
    if (len) *len = e->len;
    return e->data;
}

/* ---------------- migradores ------------------------------------------ */

GSvResult GSv_RegisterMigration(const char* name, uint16_t desdeVersion,
                                GSvMigrator fn) {
    if (!name_valid(name) || !fn) return GSV_ERR_ARG;
    if (g_migrationCount >= GSV_MAX_MIGRATIONS) return GSV_ERR_FULL;
    GsvMigration* m = &g_migrations[g_migrationCount++];
    memset(m, 0, sizeof *m);
    strcpy(m->name, name);
    m->from = desdeVersion;
    m->fn = fn;
    return GSV_OK;
}

static GSvMigrator find_migration(const char* name, uint16_t version) {
    for (uint32_t i = 0; i < g_migrationCount; i++)
        if (g_migrations[i].from == version &&
            strcmp(g_migrations[i].name, name) == 0)
            return g_migrations[i].fn;
    return NULL;
}

static GSvResult migrate_entry(GsvEntry* e) {
    for (int guard = 0; guard < 64; guard++) {
        GSvMigrator fn = find_migration(e->name, e->version);
        if (!fn) return GSV_OK;
        GSvReader r;
        r.data = e->data;
        r.len = e->len;
        r.pos = 0;
        GSvWriter* w = GSv_WriterCreate();
        if (!w) return GSV_ERR_IO;
        GSvResult res = fn(&r, w);
        if (res != GSV_OK) {
            /* migrador falló: el bloque queda en su versión, no se pierde */
            GSv_WriterFree(w);
            return GSV_OK;
        }
        uint32_t nlen = 0;
        const uint8_t* nd = GSv_WriterData(w, &nlen);
        uint8_t* copy = arena_alloc(nlen ? nlen : 1u);
        if (!copy) {
            GSv_WriterFree(w);
            return GSV_ERR_FULL;
        }
        if (nlen > 0) memcpy(copy, nd, nlen);
        e->data = copy;
        e->len = nlen;
        e->version++;
        g_stats.migrations++;
        GSv_WriterFree(w);
    }
    return GSV_OK;
}

/* ---------------- lectura/escritura de migradores --------------------- */

GSvResult GSv_ReadU8(GSvReader* r, uint8_t* out) {
    if (!r || !out || r->pos + 1u > r->len) return GSV_ERR_RANGE;
    *out = r->data[r->pos++];
    return GSV_OK;
}

GSvResult GSv_ReadU16(GSvReader* r, uint16_t* out) {
    if (!r || !out || r->pos + 2u > r->len) return GSV_ERR_RANGE;
    *out = get_u16(r->data + r->pos);
    r->pos += 2;
    return GSV_OK;
}

GSvResult GSv_ReadU32(GSvReader* r, uint32_t* out) {
    if (!r || !out || r->pos + 4u > r->len) return GSV_ERR_RANGE;
    *out = get_u32(r->data + r->pos);
    r->pos += 4;
    return GSV_OK;
}

GSvResult GSv_ReadU64(GSvReader* r, uint64_t* out) {
    if (!r || !out || r->pos + 8u > r->len) return GSV_ERR_RANGE;
    *out = get_u64(r->data + r->pos);
    r->pos += 8;
    return GSV_OK;
}

GSvResult GSv_ReadF64(GSvReader* r, double* out) {
    if (!r || !out || r->pos + 8u > r->len) return GSV_ERR_RANGE;
    *out = get_f64(r->data + r->pos);
    r->pos += 8;
    return GSV_OK;
}

GSvResult GSv_ReadStr(GSvReader* r, char* buf, uint32_t cap) {
    if (!r || !buf || cap == 0) return GSV_ERR_ARG;
    uint32_t len = 0;
    GSvResult res = GSv_ReadU32(r, &len);
    if (res != GSV_OK) return res;
    if (r->pos + len > r->len) return GSV_ERR_RANGE;
    if (len + 1u > cap) return GSV_ERR_RANGE;
    memcpy(buf, r->data + r->pos, len);
    buf[len] = '\0';
    r->pos += len;
    return GSV_OK;
}

GSvResult GSv_ReadBytes(GSvReader* r, void* buf, uint32_t len) {
    if (!r || (!buf && len > 0)) return GSV_ERR_ARG;
    if (r->pos + len > r->len) return GSV_ERR_RANGE;
    if (len > 0) memcpy(buf, r->data + r->pos, len);
    r->pos += len;
    return GSV_OK;
}

GSvWriter* GSv_WriterCreate(void) {
    GSvWriter* w = (GSvWriter*)calloc(1, sizeof(GSvWriter));
    return w;
}

static bool wr_reserve(GSvWriter* w, uint32_t n) {
    if (!w || w->failed) return false;
    uint64_t need = (uint64_t)w->len + (uint64_t)n;
    if (need > (uint64_t)w->cap) {
        uint32_t ncap = w->cap ? w->cap : 64u;
        while ((uint64_t)ncap < need) {
            if (ncap > 0x80000000u) return false;
            ncap *= 2u;
        }
        uint8_t* nb = (uint8_t*)realloc(w->buf, ncap);
        if (!nb) {
            w->failed = true;
            return false;
        }
        w->buf = nb;
        w->cap = ncap;
    }
    return true;
}

GSvResult GSv_WriteU8(GSvWriter* w, uint8_t v) {
    if (!wr_reserve(w, 1)) return GSV_ERR_FULL;
    w->buf[w->len++] = v;
    return GSV_OK;
}

GSvResult GSv_WriteU16(GSvWriter* w, uint16_t v) {
    if (!wr_reserve(w, 2)) return GSV_ERR_FULL;
    put_u16(w->buf + w->len, v);
    w->len += 2;
    return GSV_OK;
}

GSvResult GSv_WriteU32(GSvWriter* w, uint32_t v) {
    if (!wr_reserve(w, 4)) return GSV_ERR_FULL;
    put_u32(w->buf + w->len, v);
    w->len += 4;
    return GSV_OK;
}

GSvResult GSv_WriteU64(GSvWriter* w, uint64_t v) {
    if (!wr_reserve(w, 8)) return GSV_ERR_FULL;
    put_u64(w->buf + w->len, v);
    w->len += 8;
    return GSV_OK;
}

GSvResult GSv_WriteF64(GSvWriter* w, double v) {
    if (!wr_reserve(w, 8)) return GSV_ERR_FULL;
    put_f64(w->buf + w->len, v);
    w->len += 8;
    return GSV_OK;
}

GSvResult GSv_WriteStr(GSvWriter* w, const char* s) {
    if (!s) return GSV_ERR_ARG;
    uint32_t len = (uint32_t)strlen(s);
    if (!wr_reserve(w, 4u + len)) return GSV_ERR_FULL;
    put_u32(w->buf + w->len, len);
    w->len += 4;
    if (len > 0) memcpy(w->buf + w->len, s, len);
    w->len += len;
    return GSV_OK;
}

GSvResult GSv_WriteBytes(GSvWriter* w, const void* data, uint32_t len) {
    if (!data && len > 0) return GSV_ERR_ARG;
    if (!wr_reserve(w, len)) return GSV_ERR_FULL;
    if (len > 0) memcpy(w->buf + w->len, data, len);
    w->len += len;
    return GSV_OK;
}

const uint8_t* GSv_WriterData(const GSvWriter* w, uint32_t* len) {
    if (!w) {
        if (len) *len = 0;
        return NULL;
    }
    if (len) *len = w->len;
    return w->buf;
}

void GSv_WriterFree(GSvWriter* w) {
    if (!w) return;
    free(w->buf);
    free(w);
}

/* ---------------- archivos -------------------------------------------- */

static uint8_t* read_file(const char* path, uint32_t* outLen) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    long sz = ftell(f);
    if (sz <= 0 || (unsigned long long)sz > 0xFFFFFFFFull) {
        fclose(f);
        return NULL;
    }
    rewind(f);
    uint8_t* buf = (uint8_t*)malloc((size_t)sz);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    size_t rd = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (rd != (size_t)sz) {
        free(buf);
        return NULL;
    }
    *outLen = (uint32_t)sz;
    return buf;
}

static bool file_exists(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    fclose(f);
    return true;
}

static bool copy_file(const char* src, const char* dst) {
    FILE* in = fopen(src, "rb");
    if (!in) return false;
    FILE* out = fopen(dst, "wb");
    if (!out) {
        fclose(in);
        return false;
    }
    uint8_t chunk[8192];
    size_t n;
    bool ok = true;
    while ((n = fread(chunk, 1, sizeof chunk, in)) > 0)
        if (fwrite(chunk, 1, n, out) != n) {
            ok = false;
            break;
        }
    fclose(in);
    if (fclose(out) != 0) ok = false;
    return ok;
}

static bool file_remove(const char* path) {
    return remove(path) == 0;
}

/* ---------------- serializar / parsear -------------------------------- */

static uint32_t entry_name_len(const GsvEntry* e) {
    return (uint32_t)strlen(e->name);
}

static GSvResult serialize_container(uint8_t** out, uint32_t* outLen) {
    /* pase 1: representación en disco de cada entrada (RLE solo si gana) */
    uint32_t total = GSV_HDR;
    uint8_t** stored = (uint8_t**)calloc(g_count ? g_count : 1, sizeof(uint8_t*));
    uint32_t* storedLen = (uint32_t*)calloc(g_count ? g_count : 1, sizeof(uint32_t));
    if (!stored || !storedLen) {
        free(stored);
        free(storedLen);
        return GSV_ERR_IO;
    }
    for (uint32_t i = 0; i < g_count; i++) {
        GsvEntry* e = &g_entries[i];
        uint32_t nlen = entry_name_len(e);
        uint32_t sLen = e->len;
        if (g_compress == GSV_COMPRESS_RLE && e->len >= 4u) {
            uint8_t* enc = (uint8_t*)malloc(e->len);
            if (enc) {
                uint32_t encLen = rle_encode(e->data, e->len, enc, e->len);
                if (encLen > 0 && encLen < e->len) {
                    stored[i] = enc;
                    storedLen[i] = encLen;
                    sLen = encLen;
                } else {
                    free(enc);
                }
            }
        }
        if (!stored[i]) storedLen[i] = e->len;
        total += 13u + nlen + sLen;
    }
    uint8_t* buf = (uint8_t*)malloc(total);
    if (!buf) {
        for (uint32_t i = 0; i < g_count; i++) free(stored[i]);
        free(stored);
        free(storedLen);
        return GSV_ERR_IO;
    }
    memcpy(buf, GSV_MAGIC, 4);
    put_u16(buf + 4, GSV_FMT_VERSION);
    uint16_t flags = (g_integrity >= GSV_INTEGRITY_CRC32) ? GSV_FLAG_CRC : 0u;
    put_u16(buf + 6, flags);
    put_u32(buf + 8, 0);
    put_u32(buf + 12, total - GSV_HDR);
    put_u32(buf + 16, g_count);
    uint32_t pos = GSV_HDR;
    for (uint32_t i = 0; i < g_count; i++) {
        GsvEntry* e = &g_entries[i];
        uint32_t nlen = entry_name_len(e);
        buf[pos++] = (uint8_t)nlen;
        buf[pos++] = e->kind;
        buf[pos++] = stored[i] ? 1u : 0u;
        put_u16(buf + pos, e->version);
        pos += 2;
        put_u32(buf + pos, e->len);
        pos += 4;
        put_u32(buf + pos, storedLen[i]);
        pos += 4;
        memcpy(buf + pos, e->name, nlen);
        pos += nlen;
        if (storedLen[i] > 0) {
            if (stored[i]) memcpy(buf + pos, stored[i], storedLen[i]);
            else memcpy(buf + pos, e->data, storedLen[i]);
        }
        pos += storedLen[i];
        free(stored[i]);
    }
    free(stored);
    free(storedLen);
    if (flags & GSV_FLAG_CRC) put_u32(buf + 8, GSv_Crc32(buf, total));
    *out = buf;
    *outLen = total;
    return GSV_OK;
}

static GSvResult parse_container(const uint8_t* buf, uint32_t size) {
    if (size < GSV_HDR) return GSV_ERR_CORRUPT;
    if (memcmp(buf, GSV_MAGIC, 4) != 0) return GSV_ERR_CORRUPT;
    uint16_t fmt = get_u16(buf + 4);
    if (fmt != GSV_FMT_VERSION && fmt != GSV_FMT_V1) return GSV_ERR_CORRUPT;
    uint16_t flags = get_u16(buf + 6);
    uint32_t crcStored = get_u32(buf + 8);
    uint32_t payLen = get_u32(buf + 12);
    uint32_t count = get_u32(buf + 16);
    if (payLen != size - GSV_HDR) return GSV_ERR_CORRUPT;
    if (flags & GSV_FLAG_CRC) {
        uint8_t* tmp = (uint8_t*)malloc(size);
        if (!tmp) return GSV_ERR_IO;
        memcpy(tmp, buf, size);
        memset(tmp + 8, 0, 4);
        uint32_t c = GSv_Crc32(tmp, size);
        free(tmp);
        if (c != crcStored) return GSV_ERR_CORRUPT;
    }
    if (count > 1000000u) return GSV_ERR_CORRUPT;
    clear_state();
    uint32_t pos = GSV_HDR;
    for (uint32_t i = 0; i < count; i++) {
        uint32_t comp = 0, len, storedLen;
        uint32_t nlen, kind, ver;
        if (fmt >= GSV_FMT_VERSION) {
            if (pos + 13u > size) return GSV_ERR_CORRUPT;
            nlen = buf[pos++];
            kind = buf[pos++];
            comp = buf[pos++];
            ver = get_u16(buf + pos);
            pos += 2;
            len = get_u32(buf + pos);
            pos += 4;
            storedLen = get_u32(buf + pos);
            pos += 4;
        } else {
            if (pos + 8u > size) return GSV_ERR_CORRUPT;
            nlen = buf[pos++];
            kind = buf[pos++];
            ver = get_u16(buf + pos);
            pos += 2;
            len = get_u32(buf + pos);
            pos += 4;
            storedLen = len;
        }
        if (nlen == 0 || nlen > GSV_MAX_NAME) return GSV_ERR_CORRUPT;
        if (kind < GSV_KIND_BLOCK || kind > GSV_KIND_BYTES)
            return GSV_ERR_CORRUPT;
        if (comp > 1) return GSV_ERR_CORRUPT;
        if (pos + nlen > size) return GSV_ERR_CORRUPT;
        if (storedLen > size - pos) return GSV_ERR_CORRUPT;
        if (g_count >= g_maxBlocks) return GSV_ERR_CORRUPT;
        if ((uint64_t)g_arenaUsed + (uint64_t)len > (uint64_t)g_arenaCap)
            return GSV_ERR_CORRUPT;
        GsvEntry* e = &g_entries[g_count++];
        memcpy(e->name, buf + pos, nlen);
        e->name[nlen] = '\0';
        pos += nlen;
        e->kind = (uint8_t)kind;
        e->version = (uint16_t)ver;
        e->len = len;
        e->data = g_arena + g_arenaUsed;
        if (storedLen > 0) {
            if (comp == 1) {
                /* v2 comprimida: se descomprime a la arena (en memoria la
                 * entrada SIEMPRE vive cruda: transparente al consumidor) */
                if (rle_decode(buf + pos, storedLen, e->data, len) == 0)
                    return GSV_ERR_CORRUPT;
            } else {
                if (storedLen != len) return GSV_ERR_CORRUPT;
                memcpy(e->data, buf + pos, storedLen);
            }
        }
        g_arenaUsed += len;
        pos += storedLen;
    }
    if (pos != size) return GSV_ERR_CORRUPT;
    for (uint32_t i = 0; i < g_count; i++) {
        GSvResult mr = migrate_entry(&g_entries[i]);
        if (mr != GSV_OK) return mr;
    }
    g_stats.blocks = g_count;
    g_stats.bytes = g_arenaUsed;
    return GSV_OK;
}

GSvResult GSv_Commit(void) {
    if (!g_inited) return GSV_ERR_ARG;
    uint8_t* buf = NULL;
    uint32_t size = 0;
    GSvResult res = serialize_container(&buf, &size);
    if (res != GSV_OK) return res;
    FILE* f = fopen(g_tmpPath, "wb");
    if (!f) {
        free(buf);
        return GSV_ERR_IO;
    }
    size_t wr = fwrite(buf, 1, size, f);
    if (wr != (size_t)size) {
        fclose(f);
        free(buf);
        file_remove(g_tmpPath);
        return GSV_ERR_IO;
    }
    fflush(f);
#if defined(GSV_HAS_UNISTD)
    if (!g_syncWrites) fsync(fileno(f));
#endif
    if (fclose(f) != 0) {
        free(buf);
        file_remove(g_tmpPath);
        return GSV_ERR_IO;
    }
    free(buf);
    if (g_integrity == GSV_INTEGRITY_MIRROR && file_exists(g_path)) {
        /* rotación de slots de la era, por renombre atómico: la copia buena
         * de antes pasa a ser el espejo SIN copiar ni un byte. La ventana
         * entre los dos renombres la cubre GSv_Load (recupera del espejo si
         * el principal falta o está podrido). */
        if (rename(g_path, g_bakPath) != 0) return GSV_ERR_IO;
    }
#if defined(_WIN32)
    file_remove(g_path);
#endif
    if (rename(g_tmpPath, g_path) != 0) return GSV_ERR_IO;
    g_dirty = false;
    g_stats.saves++;
    return GSV_OK;
}

GSvResult GSv_Load(void) {
    if (!g_inited) return GSV_ERR_ARG;
    uint32_t size = 0;
    uint8_t* buf = read_file(g_path, &size);
    GSvResult res = GSV_ERR_CORRUPT;
    if (buf) {
        res = parse_container(buf, size);
        free(buf);
        if (res == GSV_OK) {
            g_dirty = false;
            g_stats.loads++;
            return GSV_OK;
        }
    } else if (!file_exists(g_path)) {
        res = GSV_ERR_NO_ARCHIVE;
        if (g_integrity != GSV_INTEGRITY_MIRROR) return res;
    }
    clear_state();
    if (g_integrity != GSV_INTEGRITY_MIRROR) return res;
    /* espejo estilo memory card PSX: la copia buena de antes. Cubre tanto
     * el principal podrido como el principal ausente (ventana entre los
     * dos renombres de la rotación). */
    buf = read_file(g_bakPath, &size);
    if (!buf) return res;
    GSvResult mres = parse_container(buf, size);
    free(buf);
    if (mres != GSV_OK) {
        clear_state();
        return res;
    }
    copy_file(g_bakPath, g_path); /* reparar el principal, mejor esfuerzo */
    g_dirty = false;
    g_stats.recoveries++;
    g_stats.loads++;
    return GSV_OK;
}

void GSv_Clear(void) {
    if (!g_inited) return;
    clear_state();
    g_stats.blocks = 0;
    g_stats.bytes = 0;
    g_dirty = true;
}

bool GSv_IsDirty(void) {
    return g_dirty;
}

const GSvStats* GSv_GetStats(void) {
    return &g_stats;
}
