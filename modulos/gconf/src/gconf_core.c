/* gconf — núcleo del módulo 17 (Configuración). Diseño: docs/MOTOR.md. */

#include "gconf.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GC_DEF_ENTRIES 64
#define GC_MAX_WATCHERS 32

typedef struct {
    char nombre[GC_MAX_NAME + 1];
    GCType tipo;
    double defNum;
    double min, max;
    char defStr[GC_MAX_STR + 1];
    char valStr[GC_MAX_STR + 1];
    int64_t valInt;
    double valFloat;
    bool valBool;
    bool overridden;
} GcEntry;

typedef struct {
    char nombre[GC_MAX_NAME + 1];
    GCChangeFn fn;
    void* userData;
    bool active;
} GcWatcher;

static GcEntry* g_entries;
static uint32_t g_entryCap, g_entryCount;
static GcWatcher g_watchers[GC_MAX_WATCHERS];
static uint32_t g_watcherCount;
static GCMode g_mode;
static bool g_inited;
static GCStats g_stats;

/* ---------------- utilidades ------------------------------------------ */

static bool name_valid(const char* n) {
    if (!n || n[0] == '\0') return false;
    return strlen(n) <= GC_MAX_NAME;
}

static GcEntry* entry_at(int id) {
    if (!g_inited || id < 0 || (uint32_t)id >= g_entryCount) return NULL;
    return &g_entries[id];
}

static void notify(const GcEntry* e) {
    g_stats.changes++;
    for (uint32_t i = 0; i < g_watcherCount; i++) {
        GcWatcher* w = &g_watchers[i];
        if (w->active && strcmp(w->nombre, e->nombre) == 0)
            w->fn(e->nombre, w->userData);
    }
}

/* clamp con aviso: la validación nunca es silenciosa (devuelve si cambió) */
static double clamp_range(const GcEntry* e, double v, GCResult* res) {
    if (e->tipo == GC_INT || e->tipo == GC_FLOAT) {
        if (v < e->min) {
            *res = GC_OK; /* clamp: satura */
            return e->min;
        }
        if (v > e->max) {
            *res = GC_OK;
            return e->max;
        }
    }
    return v;
}

/* ---------------- ciclo de vida --------------------------------------- */

GCResult GC_Init(const GCConfig* cfg) {
    if (g_inited) GC_Shutdown();
    GCConfig def;
    if (!cfg) {
        def.maxEntries = 0;
        def.mode = GC_MODE_CLAMP;
        cfg = &def;
    }
    g_entryCap = cfg->maxEntries ? cfg->maxEntries : GC_DEF_ENTRIES;
    g_mode = cfg->mode;
    g_entries = (GcEntry*)calloc(g_entryCap, sizeof(GcEntry));
    if (!g_entries) return GC_ERR_ARG;
    g_entryCount = 0;
    g_watcherCount = 0;
    g_inited = true;
    memset(&g_stats, 0, sizeof g_stats);
    return GC_OK;
}

void GC_Shutdown(void) {
    free(g_entries);
    g_entries = NULL;
    g_entryCap = g_entryCount = 0;
    g_watcherCount = 0;
    g_inited = false;
    memset(&g_stats, 0, sizeof g_stats);
}

const GCStats* GC_GetStats(void) {
    g_stats.entries = g_entryCount;
    g_stats.overridden = 0;
    for (uint32_t i = 0; i < g_entryCount; i++)
        if (g_entries[i].overridden) g_stats.overridden++;
    return &g_stats;
}

/* ---------------- schema ----------------------------------------------- */

GCResult GC_Define(const char* nombre, GCType tipo, double defNum,
                   const char* defStr, double min, double max) {
    if (!g_inited) return GC_ERR_ARG;
    if (!name_valid(nombre)) return GC_ERR_ARG;
    if (tipo < GC_INT || tipo > GC_STR) return GC_ERR_ARG;
    if (GC_Id(nombre) >= 0) return GC_ERR_ARG; /* duplicado: error explícito */
    if (g_entryCount >= g_entryCap) return GC_ERR_FULL;
    if (tipo == GC_STR && (!defStr || strlen(defStr) > GC_MAX_STR))
        return GC_ERR_ARG;
    GcEntry* e = &g_entries[g_entryCount++];
    memset(e, 0, sizeof *e);
    strcpy(e->nombre, nombre);
    e->tipo = tipo;
    e->defNum = defNum;
    e->min = min;
    e->max = max;
    if (tipo == GC_STR) strcpy(e->defStr, defStr ? defStr : "");
    e->valInt = (int64_t)defNum;
    e->valFloat = defNum;
    e->valBool = defNum != 0.0;
    if (tipo == GC_STR) strcpy(e->valStr, e->defStr);
    return GC_OK;
}

int GC_Id(const char* nombre) {
    if (!g_inited || !nombre) return -1;
    for (uint32_t i = 0; i < g_entryCount; i++)
        if (strcmp(g_entries[i].nombre, nombre) == 0) return (int)i;
    return -1;
}

const char* GC_Name(int id) {
    GcEntry* e = entry_at(id);
    return e ? e->nombre : NULL;
}

GCType GC_Type(int id) {
    GcEntry* e = entry_at(id);
    return e ? e->tipo : (GCType)-1;
}

/* ---------------- setters (validación en la frontera) ------------------ */

static GCResult apply_num(GcEntry* e, double v) {
    GCResult r = GC_OK;
    double c = clamp_range(e, v, &r);
    if (g_mode == GC_MODE_STRICT && c != v) return GC_ERR_REJECT;
    bool cambia = (e->tipo == GC_INT)
        ? ((int64_t)c != e->valInt || !e->overridden)
        : (c != e->valFloat || !e->overridden);
    if (e->tipo == GC_INT) e->valInt = (int64_t)c;
    else e->valFloat = c;
    e->overridden = true;
    if (cambia) notify(e);
    return GC_OK;
}

GCResult GC_SetInt(int id, int64_t v) {
    GcEntry* e = entry_at(id);
    if (!e) return GC_ERR_NOT_FOUND;
    if (e->tipo != GC_INT) return GC_ERR_TYPE;
    return apply_num(e, (double)v);
}

GCResult GC_SetFloat(int id, double v) {
    GcEntry* e = entry_at(id);
    if (!e) return GC_ERR_NOT_FOUND;
    if (e->tipo != GC_FLOAT) return GC_ERR_TYPE;
    return apply_num(e, v);
}

GCResult GC_SetBool(int id, bool v) {
    GcEntry* e = entry_at(id);
    if (!e) return GC_ERR_NOT_FOUND;
    if (e->tipo != GC_BOOL) return GC_ERR_TYPE;
    bool cambia = (v != e->valBool) || !e->overridden;
    e->valBool = v;
    e->overridden = true;
    if (cambia) notify(e);
    return GC_OK;
}

GCResult GC_SetStr(int id, const char* v) {
    GcEntry* e = entry_at(id);
    if (!e) return GC_ERR_NOT_FOUND;
    if (e->tipo != GC_STR) return GC_ERR_TYPE;
    if (!v) return GC_ERR_ARG;
    if (strlen(v) > GC_MAX_STR) return GC_ERR_REJECT;
    bool cambia = (strcmp(v, e->valStr) != 0) || !e->overridden;
    strcpy(e->valStr, v);
    e->overridden = true;
    if (cambia) notify(e);
    return GC_OK;
}

/* ---------------- getters O(1) ----------------------------------------- */

int64_t GC_GetInt(int id, int64_t defecto) {
    GcEntry* e = entry_at(id);
    if (!e || e->tipo != GC_INT) return defecto;
    return e->valInt;
}

double GC_GetFloat(int id, double defecto) {
    GcEntry* e = entry_at(id);
    if (!e || e->tipo != GC_FLOAT) return defecto;
    return e->valFloat;
}

bool GC_GetBool(int id, bool defecto) {
    GcEntry* e = entry_at(id);
    if (!e || e->tipo != GC_BOOL) return defecto;
    return e->valBool;
}

const char* GC_GetStr(int id, const char* defecto) {
    GcEntry* e = entry_at(id);
    if (!e || e->tipo != GC_STR) return defecto;
    return e->valStr;
}

bool GC_IsOverridden(int id) {
    GcEntry* e = entry_at(id);
    return e ? e->overridden : false;
}

GCResult GC_Reset(int id) {
    GcEntry* e = entry_at(id);
    if (!e) return GC_ERR_NOT_FOUND;
    e->valInt = (int64_t)e->defNum;
    e->valFloat = e->defNum;
    e->valBool = e->defNum != 0.0;
    strcpy(e->valStr, e->defStr);
    e->overridden = false;
    notify(e);
    return GC_OK;
}

void GC_ResetAll(void) {
    for (uint32_t i = 0; i < g_entryCount; i++) GC_Reset((int)i);
}

/* ---------------- hot-reload: callbacks de cambio ----------------------- */

int GC_OnChange(const char* nombre, GCChangeFn fn, void* userData) {
    if (!g_inited || !name_valid(nombre) || !fn) return -1;
    if (GC_Id(nombre) < 0) return -1; /* el schema manda: sin declaración */
    if (g_watcherCount >= GC_MAX_WATCHERS) return -1;
    GcWatcher* w = &g_watchers[g_watcherCount++];
    memset(w, 0, sizeof *w);
    strcpy(w->nombre, nombre);
    w->fn = fn;
    w->userData = userData;
    w->active = true;
    return (int)g_watcherCount - 1;
}

GCResult GC_OffChange(int id) {
    if (!g_inited || id < 0 || (uint32_t)id >= g_watcherCount)
        return GC_ERR_NOT_FOUND;
    g_watchers[id].active = false;
    return GC_OK;
}

/* ---------------- INI plano de la era ---------------------------------- */

static char* trim(char* s) {
    while (*s == ' ' || *s == '\t') s++;
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r'))
        s[--n] = '\0';
    return s;
}

static bool parse_bool(const char* v) {
    return strcmp(v, "1") == 0 || strcmp(v, "true") == 0 ||
           strcmp(v, "si") == 0 || strcmp(v, "on") == 0;
}

static void apply_text_pair(const char* clave, char* valor) {
    int id = GC_Id(clave);
    if (id < 0) {
        g_stats.unknown++;
        return;
    }
    GcEntry* e = &g_entries[id];
    GCResult r;
    switch (e->tipo) {
        case GC_INT: {
            char* fin = NULL;
            long long v = strtoll(valor, &fin, 10);
            if (fin == valor) {
                g_stats.badLines++;
                return;
            }
            r = GC_SetInt(id, (int64_t)v);
            break;
        }
        case GC_FLOAT: {
            char* fin = NULL;
            double v = strtod(valor, &fin);
            if (fin == valor) {
                g_stats.badLines++;
                return;
            }
            r = GC_SetFloat(id, v);
            break;
        }
        case GC_BOOL:
            r = GC_SetBool(id, parse_bool(valor));
            break;
        case GC_STR: {
            size_t n = strlen(valor);
            if (n >= 2 && valor[0] == '"' && valor[n - 1] == '"') {
                valor[n - 1] = '\0';
                valor++;
            }
            r = GC_SetStr(id, valor);
            break;
        }
        default:
            r = GC_ERR_ARG;
            break;
    }
    if (r != GC_OK) g_stats.badLines++;
}

GCResult GC_ReloadText(const char* texto) {
    if (!g_inited) return GC_ERR_ARG;
    if (!texto) return GC_ERR_ARG;
    g_stats.badLines = 0;
    g_stats.unknown = 0;
    static char linea[256]; /* una pasada, buffer fijo */
    const char* p = texto;
    while (*p) {
        size_t n = 0;
        while (p[n] && p[n] != '\n' && n < sizeof linea - 1) n++;
        memcpy(linea, p, n);
        linea[n] = '\0';
        p += n;
        while (*p == '\n') p++;
        char* s = trim(linea);
        if (*s == '\0' || *s == '#' || *s == ';') continue;
        char* eq = strchr(s, '=');
        if (!eq) {
            g_stats.badLines++;
            continue;
        }
        *eq = '\0';
        char* clave = trim(s);
        char* valor = trim(eq + 1);
        if (*clave == '\0' || *valor == '\0') {
            g_stats.badLines++;
            continue;
        }
        apply_text_pair(clave, valor);
    }
    g_stats.reloads++;
    return GC_OK;
}

static void dump_entry(const GcEntry* e, char* buf, uint32_t cap,
                       uint32_t* pos) {
    int n;
    if (e->tipo == GC_STR)
        n = snprintf(buf + *pos, cap - *pos, "%s = \"%s\"\n", e->nombre,
                     e->valStr);
    else if (e->tipo == GC_BOOL)
        n = snprintf(buf + *pos, cap - *pos, "%s = %s\n", e->nombre,
                     e->valBool ? "true" : "false");
    else if (e->tipo == GC_INT)
        n = snprintf(buf + *pos, cap - *pos, "%s = %lld\n", e->nombre,
                     (long long)e->valInt);
    else
        n = snprintf(buf + *pos, cap - *pos, "%s = %.17g\n", e->nombre,
                     e->valFloat);
    if (n > 0 && (uint32_t)n < cap - *pos) *pos += (uint32_t)n;
}

uint32_t GC_DumpText(char* buf, uint32_t cap) {
    if (!g_inited || !buf || cap == 0) return 0;
    uint32_t pos = 0;
    buf[0] = '\0';
    for (uint32_t i = 0; i < g_entryCount; i++)
        dump_entry(&g_entries[i], buf, cap, &pos);
    return pos;
}

/* ---------------- overrides binarios (para gsave) ----------------------- */

uint32_t GC_DumpOverrides(uint8_t* buf, uint32_t cap) {
    if (!g_inited || !buf) return 0;
    uint32_t need = 4, nOver = 0;
    for (uint32_t i = 0; i < g_entryCount; i++) {
        if (!g_entries[i].overridden) continue;
        nOver++;
        GcEntry* e = &g_entries[i];
        need += 1 + (uint32_t)strlen(e->nombre); /* nombre */
        need += (e->tipo == GC_STR) ? 1 + strlen(e->valStr) : 9;
    }
    if (need > cap) return 0;
    uint32_t pos = 0;
    for (int k = 0; k < 4; k++)
        buf[pos++] = (uint8_t)((nOver >> (8 * k)) & 0xFF);
    for (uint32_t i = 0; i < g_entryCount; i++) {
        GcEntry* e = &g_entries[i];
        if (!e->overridden) continue;
        uint32_t nl = (uint32_t)strlen(e->nombre);
        buf[pos++] = (uint8_t)nl;
        memcpy(buf + pos, e->nombre, nl);
        pos += nl;
        if (e->tipo == GC_STR) {
            uint32_t sl = (uint32_t)strlen(e->valStr);
            buf[pos++] = (uint8_t)sl;
            memcpy(buf + pos, e->valStr, sl);
            pos += sl;
        } else {
            uint64_t bits;
            if (e->tipo == GC_INT) bits = (uint64_t)e->valInt;
            else if (e->tipo == GC_FLOAT) memcpy(&bits, &e->valFloat, 8);
            else bits = e->valBool ? 1u : 0u;
            for (int k = 0; k < 8; k++)
                buf[pos++] = (uint8_t)((bits >> (8 * k)) & 0xFF);
        }
    }
    return pos;
}

GCResult GC_LoadOverrides(const uint8_t* buf, uint32_t len) {
    if (!g_inited || !buf || len < 4) return GC_ERR_ARG;
    uint32_t pos = 0, count = 0;
    for (int k = 0; k < 4; k++) count |= (uint32_t)buf[pos++] << (8 * k);
    for (uint32_t i = 0; i < count; i++) {
        if (pos >= len) return GC_ERR_ARG;
        uint32_t nl = buf[pos++];
        if (nl == 0 || nl > GC_MAX_NAME || pos + nl > len) return GC_ERR_ARG;
        char nombre[GC_MAX_NAME + 1];
        memcpy(nombre, buf + pos, nl);
        nombre[nl] = '\0';
        pos += nl;
        int id = GC_Id(nombre);
        if (id < 0) { /* ajuste no declarado: el schema manda, se salta */
            /* no sabemos el tamaño del valor: error de formato honesto */
            return GC_ERR_ARG;
        }
        GcEntry* e = &g_entries[id];
        if (e->tipo == GC_STR) {
            if (pos >= len) return GC_ERR_ARG;
            uint32_t sl = buf[pos++];
            if (sl > GC_MAX_STR || pos + sl > len) return GC_ERR_ARG;
            char tmp[GC_MAX_STR + 1];
            memcpy(tmp, buf + pos, sl);
            tmp[sl] = '\0';
            pos += sl;
            GC_SetStr(id, tmp);
        } else {
            if (pos + 8 > len) return GC_ERR_ARG;
            uint64_t bits = 0;
            for (int k = 0; k < 8; k++)
                bits |= (uint64_t)buf[pos++] << (8 * k);
            if (e->tipo == GC_INT) GC_SetInt(id, (int64_t)bits);
            else if (e->tipo == GC_FLOAT) {
                double f;
                memcpy(&f, &bits, 8);
                GC_SetFloat(id, f);
            } else GC_SetBool(id, bits != 0);
        }
    }
    return GC_OK;
}
