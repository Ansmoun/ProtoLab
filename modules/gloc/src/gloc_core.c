/* gloc_core.c — núcleo del módulo gloc (C99 puro). */
#include "gloc.h"

#include <stdlib.h>
#include <string.h>

#define GLC_DEF_MAX_KEYS  512
#define GLC_DEF_MAX_LANGS 8
#define GLC_MAX_LANG_NAME 16
#define GLC_ARENA_BYTES   (256u * 1024u) /* claves + valores compartidos    */
#define GLC_NO_ID         0xFFFFFFFFu

typedef struct GLCLang {
    bool     used;
    char     name[GLC_MAX_LANG_NAME];
    /* valor por id de clave: GLC_NO_ID pasa de largo; NULL = sin traducción */
    char**   values; /* [maxKeys] */
    uint32_t entries;
} GLCLang;

typedef struct GLCEntry { /* cubeta de la tabla de claves (abierto)        */
    uint32_t id;      /* 0 = libre (ids reales arrancan en 1)              */
    uint32_t len;
    const char* key;  /* en el arena                                       */
} GLCEntry;

struct GLCWorld {
    uint32_t maxKeys;
    uint32_t maxLangs;

    /* arena única: claves (permanentes) y valores (por idioma)            */
    char     arena[GLC_ARENA_BYTES];
    uint32_t arenaUsed;

    /* internado de claves: ids estables para siempre                     */
    GLCEntry* map;      /* abierto, tamaño 2*maxKeys                        */
    uint32_t  mapMask;
    uint32_t  keyCount;

    GLCLang* langs;     /* [maxLangs]                                       */
    int32_t  active;    /* -1 ninguno                                       */
    int32_t  fallback;

    uint32_t reloads;
    uint32_t misses;
    uint32_t ignoredLines;
};

/* ------------------------------------------------------------------ util */

static uint32_t fnv1a(const char* s, uint32_t len)
{
    uint32_t h = 2166136261u;
    for (uint32_t i = 0; i < len; i++) {
        h ^= (uint8_t)s[i];
        h *= 16777619u;
    }
    return h;
}

GLCWorld* GLC_New(const GLCConfig* cfg)
{
    GLCWorld* w = (GLCWorld*)calloc(1, sizeof(GLCWorld));
    if (!w)
        return NULL;

    w->maxKeys  = (cfg && cfg->maxKeys > 0) ? cfg->maxKeys : GLC_DEF_MAX_KEYS;
    w->maxLangs = (cfg && cfg->maxLanguages > 0) ? cfg->maxLanguages : GLC_DEF_MAX_LANGS;

    w->map     = (GLCEntry*)calloc((size_t)w->maxKeys * 2, sizeof(GLCEntry));
    w->mapMask = w->maxKeys * 2 - 1;
    w->langs   = (GLCLang*)calloc(w->maxLangs, sizeof(GLCLang));
    if (!w->map || !w->langs) {
        GLC_Free(w);
        return NULL;
    }
    for (uint32_t i = 0; i < w->maxLangs; i++) {
        w->langs[i].values = (char**)calloc(w->maxKeys, sizeof(char*));
        if (!w->langs[i].values) {
            GLC_Free(w);
            return NULL;
        }
    }
    w->active   = -1;
    w->fallback = -1;
    return w;
}

void GLC_Free(GLCWorld* w)
{
    if (!w)
        return;
    if (w->langs) {
        for (uint32_t i = 0; i < w->maxLangs; i++)
            free(w->langs[i].values);
    }
    free(w->langs);
    free(w->map);
    free(w);
}

/* ------------------------------------------------------------- idiomas */

static GLCLang* lang_by_name(GLCWorld* w, const char* name)
{
    for (uint32_t i = 0; i < w->maxLangs; i++) {
        if (w->langs[i].used && strcmp(w->langs[i].name, name) == 0)
            return &w->langs[i];
    }
    return NULL;
}

static GLCLang* lang_alloc(GLCWorld* w, const char* name)
{
    if (strlen(name) >= GLC_MAX_LANG_NAME)
        return NULL;
    for (uint32_t i = 0; i < w->maxLangs; i++) {
        if (!w->langs[i].used) {
            GLCLang* l = &w->langs[i];
            l->used = true;
            memset(l->values, 0, w->maxKeys * sizeof(char*));
            l->entries = 0;
            strncpy(l->name, name, GLC_MAX_LANG_NAME - 1);
            l->name[GLC_MAX_LANG_NAME - 1] = '\0';
            return l;
        }
    }
    return NULL;
}

/* ---------------------------------------------------------- internado */

static uint32_t intern(GLCWorld* w, const char* key, uint32_t len)
{
    uint32_t slot = fnv1a(key, len) & w->mapMask;
    while (w->map[slot].id != 0) {
        if (w->map[slot].len == len && memcmp(w->map[slot].key, key, len) == 0)
            return w->map[slot].id - 1; /* ids internos arrancan en 1     */
        slot = (slot + 1) & w->mapMask;
    }

    if (w->keyCount >= w->maxKeys)
        return GLC_NO_ID;
    if (w->arenaUsed + len + 1 > GLC_ARENA_BYTES)
        return GLC_NO_ID;

    char* dst = &w->arena[w->arenaUsed];
    memcpy(dst, key, len);
    dst[len] = '\0';
    w->arenaUsed += len + 1;

    w->map[slot].id  = ++w->keyCount; /* id público = interno - 1         */
    w->map[slot].key = dst;
    w->map[slot].len = len;
    return w->keyCount - 1;
}

uint32_t GLC_Intern(GLCWorld* w, const char* key)
{
    if (!w || !key || !key[0])
        return GLC_NO_ID;
    return intern(w, key, (uint32_t)strlen(key));
}

const char* GLC_KeyById(GLCWorld* w, uint32_t id)
{
    if (!w || id >= w->keyCount)
        return NULL;
    for (uint32_t s = 0; s <= w->mapMask; s++) {
        if (w->map[s].id == id + 1)
            return w->map[s].key;
    }
    return NULL;
}

/* ------------------------------------------------------------ parsing */

static char* trim(char* s)
{
    while (*s == ' ' || *s == '\t')
        s++;
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r'))
        s[--n] = '\0';
    return s;
}

/* des-escapa "\n" (solo secuencias \\n) in situ; devuelve longitud         */
static void unescape(char* s)
{
    char* r = s;
    while (*s) {
        if (s[0] == '\\' && s[1] == 'n') {
            *r++ = '\n';
            s += 2;
        } else {
            *r++ = *s++;
        }
    }
    *r = '\0';
}

int GLC_LoadLanguage(GLCWorld* w, const char* name, const char* buffer)
{
    if (!w || !name || !name[0] || !buffer)
        return -1;
    if (strlen(name) >= GLC_MAX_LANG_NAME)
        return -1;

    GLCLang* l = lang_by_name(w, name);
    if (!l) {
        l = lang_alloc(w, name);
        if (!l)
            return -1;
    } else {
        /* recarga en caliente: valores fuera, ids intactos               */
        memset(l->values, 0, w->maxKeys * sizeof(char*));
        l->entries = 0;
        w->reloads++;
    }

    int count = 0;
    const char* p = buffer;
    while (*p) {
        const char* eol = p;
        while (*eol && *eol != '\n')
            eol++;
        size_t lineLen = (size_t)(eol - p);

        char line[1024];
        if (lineLen >= sizeof(line)) {
            w->ignoredLines++;
            p = (*eol) ? eol + 1 : eol;
            continue;
        }
        memcpy(line, p, lineLen);
        line[lineLen] = '\0';

        char* s = trim(line);
        bool skip = (s[0] == '\0' || s[0] == '#' || s[0] == ';');
        if (!skip) {
            char* eq = strchr(s, '=');
            if (!eq) {
                w->ignoredLines++;
            } else {
                *eq = '\0';
                char* key = trim(s);
                char* val = trim(eq + 1);

                uint32_t id = intern(w, key, (uint32_t)strlen(key));
                if (id != GLC_NO_ID && val[0] != '\0'
                    && w->arenaUsed + strlen(val) + 1 <= GLC_ARENA_BYTES) {
                    char* dst = &w->arena[w->arenaUsed];
                    size_t vlen = strlen(val);
                    memcpy(dst, val, vlen + 1);
                    w->arenaUsed += (uint32_t)vlen + 1;
                    unescape(dst);
                    if (!l->values[id]) /* duplicado en buffer: gana última, cuenta 1 */
                        l->entries++;
                    l->values[id] = dst;
                    count++;
                } else {
                    w->ignoredLines++;
                }
            }
        }
        p = (*eol) ? eol + 1 : eol;
    }

    if (w->active < 0)
        w->active = (int32_t)(l - w->langs);
    return count;
}

bool GLC_UnloadLanguage(GLCWorld* w, const char* name)
{
    if (!w)
        return false;
    GLCLang* l = lang_by_name(w, name);
    if (!l)
        return false;
    int32_t idx = (int32_t)(l - w->langs);
    l->used = false;
    memset(l->values, 0, w->maxKeys * sizeof(char*));
    l->entries = 0;
    if (w->active == idx)
        w->active = -1;
    if (w->fallback == idx)
        w->fallback = -1;
    return true;
}

bool GLC_HasLanguage(GLCWorld* w, const char* name)
{
    return w && name && lang_by_name(w, name) != NULL;
}

bool GLC_SetLanguage(GLCWorld* w, const char* name)
{
    if (!w || !name)
        return false;
    GLCLang* l = lang_by_name(w, name);
    if (!l)
        return false;
    w->active = (int32_t)(l - w->langs);
    return true;
}

bool GLC_SetFallbackLanguage(GLCWorld* w, const char* name)
{
    if (!w || !name)
        return false;
    GLCLang* l = lang_by_name(w, name);
    if (!l)
        return false;
    w->fallback = (int32_t)(l - w->langs);
    return true;
}

const char* GLC_Language(GLCWorld* w)
{
    if (!w || w->active < 0)
        return NULL;
    return w->langs[w->active].name;
}

const char* GLC_FallbackLanguage(GLCWorld* w)
{
    if (!w || w->fallback < 0)
        return NULL;
    return w->langs[w->fallback].name;
}

/* ---------------------------------------------------------- consultas */

static const char* lookup(GLCWorld* w, int32_t lang, uint32_t id)
{
    if (lang < 0 || id == GLC_NO_ID || id >= w->keyCount)
        return NULL;
    return w->langs[lang].values[id];
}

const char* GLC_TextById(GLCWorld* w, uint32_t id)
{
    if (!w)
        return NULL;
    const char* v = lookup(w, w->active, id);
    if (!v)
        v = lookup(w, w->fallback, id);
    if (!v)
        w->misses++;
    return v; /* NULL: el consumidor decide (o usa la clave)              */
}

const char* GLC_Text(GLCWorld* w, const char* key)
{
    if (!w || !key || !key[0] || w->active < 0)
        return key ? key : "";
    uint32_t id = intern(w, key, (uint32_t)strlen(key));
    if (id == GLC_NO_ID)
        return key;
    const char* v = GLC_TextById(w, id);
    return v ? v : key;
}

const char* GLC_TextOf(GLCWorld* w, const char* lang, const char* key)
{
    if (!w || !lang || !key || !key[0])
        return key ? key : "";
    GLCLang* l = lang_by_name(w, lang);
    if (!l)
        return key;
    uint32_t id = intern(w, key, (uint32_t)strlen(key));
    if (id == GLC_NO_ID)
        return key;
    const char* v = lookup(w, (int32_t)(l - w->langs), id);
    return v ? v : key;
}

/* -------------------------------------------------------------- stats */

void GLC_GetStats(GLCWorld* w, GLCStats* out)
{
    if (!out)
        return;
    memset(out, 0, sizeof(*out));
    if (!w)
        return;

    out->keys = w->keyCount;
    out->misses = w->misses;
    out->reloads = w->reloads;
    out->ignoredLines = w->ignoredLines;
    for (uint32_t i = 0; i < w->maxLangs; i++)
        if (w->langs[i].used)
            out->languages++;
    if (w->active >= 0)
        out->entries = w->langs[w->active].entries;
}

/* ------------------------------------------------------- formato (v0.2) */

static int format_text(const char* s, char* out, uint32_t cap,
                       const char* const* args, int nargs)
{
    uint32_t n = 0;
    out[0] = '\0';
    for (; *s; s++) {
        if (s[0] == '{' && s[1] == '{') {           /* "{{" = "{" literal */
            s++;
            if (n + 1 < cap) out[n++] = '{';
            continue;
        }
        if (s[0] == '}' && s[1] == '}') {           /* "}}" = "}" literal */
            s++;
            if (n + 1 < cap) out[n++] = '}';
            continue;
        }
        if (s[0] == '{' && s[1] >= '0' && s[1] <= '9' && s[2] == '}') {
            int i = s[1] - '0';
            if (i < nargs && args[i]) {
                for (const char* a = args[i]; *a; a++)
                    if (n + 1 < cap) out[n++] = *a;
                s += 2;
                continue;
            }
            /* sin argumento: el token se deja intacto */
            if (n + 3 < cap) { out[n++] = '{'; out[n++] = s[1]; out[n++] = '}'; }
            s += 2;
            continue;
        }
        if (n + 1 < cap) out[n++] = *s;
    }
    out[n] = '\0';
    return (int)n;
}

int GLC_Format(GLCWorld* w, const char* key, char* out, uint32_t cap,
               const char* const* args, int nargs)
{
    if (!out || cap == 0 || nargs < 0 || (nargs > 0 && !args))
        return -1;
    const char* s = GLC_Text(w, key);
    if (!s) return -1;
    return format_text(s, out, cap, args, nargs);
}

int GLC_FormatById(GLCWorld* w, uint32_t id, char* out, uint32_t cap,
                   const char* const* args, int nargs)
{
    if (!out || cap == 0 || nargs < 0 || (nargs > 0 && !args))
        return -1;
    const char* s = GLC_TextById(w, id);
    if (!s) return -1;
    return format_text(s, out, cap, args, nargs);
}
