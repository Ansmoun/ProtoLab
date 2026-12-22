/* gui — núcleo del módulo 4. Diseño: docs/MOTOR.md. */

#include "gui.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define GUI_DEF_WIDGETS 256
#define GUI_DEF_TWEENS 64
#define GUI_DEF_CLIPS 16
#define GUI_DEF_LOC 256
#define GUI_DEF_LOC_ARENA (16u * 1024u)

/* ---------------- tipos internos ---------------------------------------- */

typedef struct {
    char nombre[GUI_MAX_KEY + 1];
    int32_t parent;
    GUIDef d;     /* parámetros de layout tal cual se declararon */
    GUIRect rect; /* resuelto en la última pasada */
    bool visible;
    bool declared;
} GuiWidget;

typedef struct {
    float from, to, dur, t;
    GUIEase ease;
    bool active;
} GuiTween;

typedef struct {
    char locale[GUI_MAX_KEY + 1];
    char clave[GUI_MAX_KEY + 1];
    uint32_t offset; /* en la arena */
    uint16_t len;
    bool active;
} GuiLoc;

/* ---------------- estado ------------------------------------------------ */

static GuiWidget* g_w;
static uint32_t g_wCap, g_wCount;
static GuiTween* g_tw;
static uint32_t g_twCap, g_twCount;
static GUIRect* g_clips;
static uint32_t g_clipCap, g_clipCount;
static GuiLoc* g_loc;
static uint32_t g_locCap, g_locCount;
static char* g_arena;
static uint32_t g_arenaCap, g_arenaUsed;
static char g_curLocale[GUI_MAX_KEY + 1] = "";
static const GUIFont* g_font;
static float g_ptrX, g_ptrY;
static bool g_pressed, g_prevPressed;
static int g_hoverId, g_clickId;
static uint32_t g_locMissing;
static GUIResult g_lastError;
static GUIStats g_stats;

/* ---------------- ciclo de vida ----------------------------------------- */

GUIResult GUI_Init(const GUIConfig* cfg) {
    GUI_Shutdown();
    GUIConfig def;
    if (!cfg) {
        memset(&def, 0, sizeof def);
        cfg = &def;
    }
    g_wCap = cfg->maxWidgets ? cfg->maxWidgets : GUI_DEF_WIDGETS;
    g_twCap = cfg->maxTweens ? cfg->maxTweens : GUI_DEF_TWEENS;
    g_clipCap = cfg->maxClipDepth ? cfg->maxClipDepth : GUI_DEF_CLIPS;
    g_locCap = cfg->maxLocEntries ? cfg->maxLocEntries : GUI_DEF_LOC;
    g_arenaCap = cfg->locArenaKB ? cfg->locArenaKB * 1024u
                                 : GUI_DEF_LOC_ARENA;
    g_w = (GuiWidget*)calloc(g_wCap, sizeof(GuiWidget));
    g_tw = (GuiTween*)calloc(g_twCap, sizeof(GuiTween));
    g_clips = (GUIRect*)calloc(g_clipCap, sizeof(GUIRect));
    g_loc = (GuiLoc*)calloc(g_locCap, sizeof(GuiLoc));
    g_arena = (char*)malloc(g_arenaCap);
    if (!g_w || !g_tw || !g_clips || !g_loc || !g_arena) {
        GUI_Shutdown();
        g_lastError = GUI_ERR_ARG;
        return GUI_ERR_ARG;
    }
    g_wCount = g_twCount = g_clipCount = g_locCount = g_arenaUsed = 0;
    g_font = NULL;
    g_ptrX = g_ptrY = -1;
    g_pressed = g_prevPressed = false;
    g_hoverId = g_clickId = -1;
    g_locMissing = 0;
    g_curLocale[0] = '\0';
    g_lastError = GUI_OK;
    memset(&g_stats, 0, sizeof g_stats);
    return GUI_OK;
}

void GUI_Shutdown(void) {
    free(g_w);
    free(g_tw);
    free(g_clips);
    free(g_loc);
    free(g_arena);
    g_w = NULL;
    g_tw = NULL;
    g_clips = NULL;
    g_loc = NULL;
    g_arena = NULL;
    g_wCap = g_wCount = 0;
    g_twCap = g_twCount = 0;
    g_clipCap = g_clipCount = 0;
    g_locCap = g_locCount = 0;
    g_arenaCap = g_arenaUsed = 0;
    g_font = NULL;
    g_hoverId = g_clickId = -1;
    memset(&g_stats, 0, sizeof g_stats);
    g_lastError = GUI_OK;
}

static bool name_ok(const char* n) {
    return n && n[0] != '\0' && strlen(n) <= GUI_MAX_KEY;
}

/* ---------------- jerarquía ---------------------------------------------- */

int GUI_Define(const GUIDef* def) {
    g_lastError = GUI_OK;
    if (!def || !name_ok(def->nombre)) {
        g_lastError = GUI_ERR_ARG;
        return -1;
    }
    if (g_wCount >= g_wCap) {
        g_lastError = GUI_ERR_FULL;
        return -1;
    }
    if (GUI_Id(def->nombre) >= 0) {
        g_lastError = GUI_ERR_ARG;
        return -1;
    }
    if (def->parent >= (int32_t)g_wCount) {
        g_lastError = GUI_ERR_ARG; /* el padre se declara ANTES */
        return -1;
    }
    GuiWidget* w = &g_w[g_wCount];
    memset(w, 0, sizeof *w);
    strcpy(w->nombre, def->nombre);
    w->parent = def->parent;
    w->d = *def;
    w->visible = true;
    w->declared = true;
    return (int)g_wCount++;
}

int GUI_DefineAll(const GUIDef* defs, int n) {
    int first = -1;
    for (int i = 0; i < n; i++) {
        int id = GUI_Define(&defs[i]);
        if (id < 0) return -1;
        if (first < 0) first = id;
    }
    return first;
}

int GUI_Id(const char* nombre) {
    if (!nombre) return -1;
    for (uint32_t i = 0; i < g_wCount; i++)
        if (strcmp(g_w[i].nombre, nombre) == 0) return (int)i;
    return -1;
}

const char* GUI_Name(int id) {
    if (id < 0 || (uint32_t)id >= g_wCount) return NULL;
    return g_w[id].nombre;
}

int GUI_Parent(int id) {
    if (id < 0 || (uint32_t)id >= g_wCount) return -1;
    return g_w[id].parent;
}

int GUI_Count(void) {
    return (int)g_wCount;
}

GUIRect GUI_Rect(int id) {
    if (id < 0 || (uint32_t)id >= g_wCount) return (GUIRect){0, 0, 0, 0};
    return g_w[id].rect;
}

GUIResult GUI_SetVisible(int id, bool visible) {
    if (id < 0 || (uint32_t)id >= g_wCount) return GUI_ERR_ARG;
    g_w[id].visible = visible;
    return GUI_OK;
}

bool GUI_Visible(int id) {
    if (id < 0 || (uint32_t)id >= g_wCount) return false;
    return g_w[id].visible;
}

void GUI_Resolve(float vw, float vh) {
    for (uint32_t i = 0; i < g_wCount; i++) {
        GuiWidget* w = &g_w[i];
        GUIRect p;
        if (w->parent == -1) {
            p = (GUIRect){0, 0, vw, vh}; /* raíz: relativa al viewport */
        } else {
            p = g_w[w->parent].rect; /* padres primero por declaración */
        }
        float x0 = p.x + w->d.ax0 * p.w + w->d.ox0;
        float y0 = p.y + w->d.ay0 * p.h + w->d.oy0;
        float x1 = p.x + w->d.ax1 * p.w + w->d.ox1;
        float y1 = p.y + w->d.ay1 * p.h + w->d.oy1;
        w->rect.x = x0;
        w->rect.y = y0;
        w->rect.w = x1 - x0;
        w->rect.h = y1 - y0;
    }
    g_stats.resolves++;
}

/* ---------------- entrada + tick ---------------------------------------- */

void GUI_Pointer(float x, float y, bool pressed) {
    g_ptrX = x;
    g_ptrY = y;
    g_pressed = pressed;
}

static bool visible_chain(int id) {
    while (id >= 0) {
        if (!g_w[id].visible) return false;
        id = g_w[id].parent;
    }
    return true;
}

static bool contains(GUIRect r, float x, float y) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

void GUI_Tick(float dt) {
    (void)dt;

    /* hover: el ÚLTIMO declarado que contiene al punto gana (z-order por
     * declaración, como las capas de la era) */
    g_hoverId = -1;
    for (uint32_t i = 0; i < g_wCount; i++) {
        if (g_w[i].visible && contains(g_w[i].rect, g_ptrX, g_ptrY))
            g_hoverId = (int)i;
    }
    if (g_hoverId >= 0 && !visible_chain(g_hoverId)) g_hoverId = -1;

    g_clickId = -1;
    if (g_hoverId >= 0 && g_pressed && !g_prevPressed) g_clickId = g_hoverId;
    g_prevPressed = g_pressed;

    /* tweens */
    for (uint32_t i = 0; i < g_twCount; i++) {
        GuiTween* tw = &g_tw[i];
        if (!tw->active) continue;
        tw->t += dt;
        if (tw->t >= tw->dur) {
            tw->t = tw->dur;
            tw->active = false; /* terminado: done=true, valor=to */
        }
    }
}

bool GUI_Hover(const char* nombre) {
    int id = GUI_Id(nombre);
    return id >= 0 && g_hoverId == id;
}

bool GUI_Down(const char* nombre) {
    int id = GUI_Id(nombre);
    return id >= 0 && g_hoverId == id && g_pressed;
}

bool GUI_Clicked(const char* nombre) {
    int id = GUI_Id(nombre);
    return id >= 0 && g_clickId == id;
}

/* ---------------- 9-slice y atlas --------------------------------------- */

int GUI_NineSlice(GUIRect r, float border, GUIRect out[9]) {
    if (!out || border <= 0 || 2 * border > r.w || 2 * border > r.h)
        return 0;
    float ix = r.x + border, iy = r.y + border;
    float iw = r.w - 2 * border, ih = r.h - 2 * border;
    float B = border;
    out[0] = (GUIRect){r.x, r.y, B, B};           /* NO */
    out[1] = (GUIRect){ix, r.y, iw, B};           /* N  */
    out[2] = (GUIRect){ix + iw, r.y, B, B};       /* NE */
    out[3] = (GUIRect){r.x, iy, B, ih};           /* O  */
    out[4] = (GUIRect){ix, iy, iw, ih};           /* C  */
    out[5] = (GUIRect){ix + iw, iy, B, ih};       /* E  */
    out[6] = (GUIRect){r.x, iy + ih, B, B};       /* SO */
    out[7] = (GUIRect){ix, iy + ih, iw, B};       /* S  */
    out[8] = (GUIRect){ix + iw, iy + ih, B, B};   /* SE */
    return 9;
}

GUIRect GUI_AtlasRect(int cols, int rows, int i) {
    if (cols <= 0 || rows <= 0 || i < 0 || i >= cols * rows)
        return (GUIRect){0, 0, 0, 0};
    int cx = i % cols, cy = i / cols;
    return (GUIRect){(float)cx / cols, (float)cy / rows, 1.0f / cols,
                     1.0f / rows};
}

/* ---------------- fuentes ------------------------------------------------ */

void GUI_SetFont(const GUIFont* f) {
    g_font = f;
}

static float glyph_w(uint32_t cp) {
    if (!g_font) return 6.0f; /* monospace por defecto */
    if (cp >= g_font->first && cp < g_font->first + g_font->count)
        return g_font->widths[cp - g_font->first];
    return g_font->defaultWidth;
}

static float text_w(const char* s, uint32_t len) {
    float w = 0;
    for (uint32_t i = 0; i < len && s[i]; i++)
        w += glyph_w((uint8_t)s[i]);
    return w;
}

float GUI_MeasureText(const char* s, float* outHeight) {
    if (!s) return 0;
    if (!g_font) {
        if (outHeight) *outHeight = 10.0f;
        return text_w(s, (uint32_t)strlen(s));
    }
    if (outHeight) *outHeight = g_font->lineHeight;
    return text_w(s, (uint32_t)strlen(s));
}

int GUI_WrapText(const char* s, float maxW, GUILine* outLines, int cap) {
    if (!s) return -1;
    int n = 0;
    const char* p = s;
    while (*p) {
        if (n < cap && outLines) {
            outLines[n].start = p;
        }
        if (*p == '\n') { /* línea vacía forzada */
            if (n < cap && outLines) {
                outLines[n].len = 0;
                outLines[n].width = 0;
            }
            n++;
            p++;
            continue;
        }
        /* medir palabra a palabra hasta maxW */
        const char* lineStart = p;
        const char* best = p; /* corte válido (último espacio) */
        float w = 0;
        const char* q = p;
        while (*q && *q != '\n') {
            float cw = glyph_w((uint8_t)*q);
            if (w + cw > maxW && q > lineStart) break;
            w += cw;
            if (*q == ' ') best = q + 1; /* se puede cortar tras el espacio */
            q++;
        }
        const char* end;
        if (*q == '\0' || *q == '\n') {
            end = q; /* la línea acaba sola: cabe entera */
        } else if (best > lineStart) {
            end = best; /* cortar en el último espacio */
        } else {
            /* la palabra no cabe NI sola: desborda honesta, entera,
             * sin cortarla a medias (semántica documentada) */
            const char* q2 = q;
            while (*q2 && *q2 != ' ' && *q2 != '\n') q2++;
            end = q2;
        }
        /* recortar espacios finales del corte y no dejar espacios al
         * principio de la siguiente línea (el espacio nunca abre línea) */
        while (end > lineStart && end[-1] == ' ') end--;
        if (end == lineStart) end = lineStart + 1; /* progreso garantizado */
        if (n < cap && outLines) {
            outLines[n].len = (uint32_t)(end - lineStart);
            outLines[n].width = text_w(lineStart, outLines[n].len);
        }
        n++;
        p = (*end == '\n') ? end + 1 : end;
        while (*p == ' ') p++;
    }
    return n;
}

/* ---------------- easing y tweens --------------------------------------- */

float GUI_Ease(GUIEase e, float t) {
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    switch (e) {
        case GUI_EASE_LINEAR: return t;
        case GUI_EASE_QUAD_IN: return t * t;
        case GUI_EASE_QUAD_OUT: return 1 - (1 - t) * (1 - t);
        case GUI_EASE_CUBIC_OUT: {
            float u = 1 - t;
            return 1 - u * u * u;
        }
        case GUI_EASE_EXPO_OUT:
            return t >= 1 ? 1 : 1 - powf(2, -10 * t);
        case GUI_EASE_ELASTIC_LITE: {
            if (t >= 1) return 1;
            if (t <= 0) return 0;
            /* un solo rebote: cubic out + seno amortiguado */
            float base = 1 - powf(1 - t, 3);
            return base + sinf(t * 6.2831853f) * 0.1f * (1 - t);
        }
        default: return t;
    }
}

int GUI_Tween(float from, float to, float durSec, GUIEase e) {
    g_lastError = GUI_OK;
    if (durSec < 0 || e < GUI_EASE_LINEAR || e > GUI_EASE_ELASTIC_LITE) {
        g_lastError = GUI_ERR_ARG;
        return -1;
    }
    /* reutiliza lápidas (mismo criterio que los acoplamientos) */
    uint32_t slot = g_twCount;
    for (uint32_t i = 0; i < g_twCount; i++) {
        if (!g_tw[i].active && g_tw[i].t >= g_tw[i].dur) {
            slot = i;
            break;
        }
    }
    if (slot >= g_twCap) {
        g_lastError = GUI_ERR_FULL;
        return -1;
    }
    GuiTween* tw = &g_tw[slot];
    tw->from = from;
    tw->to = to;
    tw->dur = durSec > 0 ? durSec : 0.0001f;
    tw->t = 0;
    tw->ease = e;
    tw->active = true;
    if (slot == g_twCount) g_twCount++;
    return (int)slot;
}

float GUI_TweenValue(int id) {
    if (id < 0 || (uint32_t)id >= g_twCount) return 0;
    const GuiTween* tw = &g_tw[id];
    float k = tw->dur > 0 ? tw->t / tw->dur : 1;
    return tw->from + (tw->to - tw->from) * GUI_Ease(tw->ease, k);
}

bool GUI_TweenDone(int id) {
    if (id < 0 || (uint32_t)id >= g_twCount) return true;
    return !g_tw[id].active;
}

GUIResult GUI_TweenKill(int id) {
    if (id < 0 || (uint32_t)id >= g_twCount) return GUI_ERR_NOT_FOUND;
    g_tw[id].active = false;
    return GUI_OK;
}

/* ---------------- planos (PS2) ------------------------------------------- */

void GUI_PlaneTransform(int index, float t, float* outOffsetX,
                        float* outScale) {
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    float k = 1 - GUI_Ease(GUI_EASE_CUBIC_OUT, t); /* cuánto falta */
    if (index < 0) index = 0;
    if (outOffsetX) *outOffsetX = 400.0f * (float)index * k;
    if (outScale) *outScale = 1.0f - 0.1f * (float)index * k;
}

/* ---------------- clips --------------------------------------------------- */

GUIResult GUI_PushClip(GUIRect r) {
    if (g_clipCount >= g_clipCap) return GUI_ERR_FULL;
    GUIRect c = r;
    if (g_clipCount > 0) { /* intersección con el clip vigente */
        GUIRect p = g_clips[g_clipCount - 1];
        float x0 = c.x > p.x ? c.x : p.x;
        float y0 = c.y > p.y ? c.y : p.y;
        float x1 = (c.x + c.w) < (p.x + p.w) ? (c.x + c.w) : (p.x + p.w);
        float y1 = (c.y + c.h) < (p.y + p.h) ? (c.y + c.h) : (p.y + p.h);
        c = (GUIRect){x0, y0, x1 - x0, y1 - y0};
        if (c.w < 0) c.w = 0;
        if (c.h < 0) c.h = 0;
    }
    g_clips[g_clipCount++] = c;
    return GUI_OK;
}

GUIResult GUI_PopClip(void) {
    if (g_clipCount == 0) return GUI_ERR_ARG;
    g_clipCount--;
    return GUI_OK;
}

GUIRect GUI_ClipRect(void) {
    if (g_clipCount == 0) {
        /* sin clip: el rect "infinito" honesto de la era */
        return (GUIRect){-1e9f, -1e9f, 2e9f, 2e9f};
    }
    return g_clips[g_clipCount - 1];
}

/* ---------------- canvas 3D ---------------------------------------------- */

GUIVec3 GUI_Canvas3DProject(const GUICanvas3D* c, float px, float py) {
    GUIVec3 r = {0, 0, 0};
    if (!c) return r;
    float u = c->w > 0 ? px / c->w : 0;
    float v = c->h > 0 ? py / c->h : 0;
    r.x = c->origin.x + c->right.x * u + c->up.x * v;
    r.y = c->origin.y + c->right.y * u + c->up.y * v;
    r.z = c->origin.z + c->right.z * u + c->up.z * v;
    return r;
}

static float v3_dot(GUIVec3 a, GUIVec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static GUIVec3 v3_sub(GUIVec3 a, GUIVec3 b) {
    return (GUIVec3){a.x - b.x, a.y - b.y, a.z - b.z};
}

bool GUI_Canvas3DUnproject(const GUICanvas3D* c, GUIVec3 world, float* outPx,
                           float* outPy) {
    if (!c) return false;
    GUIVec3 d = v3_sub(world, c->origin);
    float rr = v3_dot(c->right, c->right);
    float uu = v3_dot(c->up, c->up);
    if (rr <= 0 || uu <= 0) return false;
    float u = v3_dot(d, c->right) / rr;
    float v = v3_dot(d, c->up) / uu;
    if (outPx) *outPx = u * c->w;
    if (outPy) *outPy = v * c->h;
    return u >= 0 && u <= 1 && v >= 0 && v <= 1;
}

/* ---------------- localización ------------------------------------------- */

GUIResult GUI_LocAdd(const char* locale, const char* clave,
                     const char* texto) {
    g_lastError = GUI_OK;
    if (!name_ok(locale) || !name_ok(clave) || !texto) {
        g_lastError = GUI_ERR_ARG;
        return GUI_ERR_ARG;
    }
    uint32_t len = (uint32_t)strlen(texto);
    if (g_arenaUsed + len + 1 > g_arenaCap) {
        g_lastError = GUI_ERR_FULL;
        return GUI_ERR_FULL;
    }
    for (uint32_t i = 0; i < g_locCount; i++) {
        if (g_loc[i].active && strcmp(g_loc[i].locale, locale) == 0 &&
            strcmp(g_loc[i].clave, clave) == 0) {
            g_lastError = GUI_ERR_ARG; /* duplicado: el dato manda */
            return GUI_ERR_ARG;
        }
    }
    if (g_locCount >= g_locCap) {
        g_lastError = GUI_ERR_FULL;
        return GUI_ERR_FULL;
    }
    GuiLoc* e = &g_loc[g_locCount++];
    memset(e, 0, sizeof *e);
    strcpy(e->locale, locale);
    strcpy(e->clave, clave);
    e->offset = g_arenaUsed;
    e->len = (uint16_t)len;
    memcpy(g_arena + g_arenaUsed, texto, len + 1);
    g_arenaUsed += len + 1;
    e->active = true;
    return GUI_OK;
}

GUIResult GUI_LocSet(const char* locale) {
    if (!locale || !name_ok(locale)) return GUI_ERR_ARG;
    strcpy(g_curLocale, locale);
    return GUI_OK;
}

static const char* loc_find(const char* locale, const char* clave) {
    for (uint32_t i = 0; i < g_locCount; i++) {
        if (g_loc[i].active && strcmp(g_loc[i].locale, locale) == 0 &&
            strcmp(g_loc[i].clave, clave) == 0)
            return g_arena + g_loc[i].offset;
    }
    return NULL;
}

const char* GUI_Loc(const char* clave) {
    const char* s = NULL;
    if (g_curLocale[0]) s = loc_find(g_curLocale, clave);
    if (!s) {
        /* fallback: el PRIMER registro que tenga la clave (el orden de
         * registro manda como fuente, contrato documentado) */
        for (uint32_t i = 0; i < g_locCount && !s; i++) {
            if (g_loc[i].active && strcmp(g_loc[i].clave, clave) == 0)
                s = g_arena + g_loc[i].offset;
        }
    }
    if (!s) {
        g_locMissing++;
        return clave; /* fallback honesto: la clave misma */
    }
    return s;
}

uint32_t GUI_LocMissing(void) {
    return g_locMissing;
}

/* ---------------- stats --------------------------------------------------- */

GUIResult GUI_GetError(void) {
    return g_lastError;
}

const GUIStats* GUI_GetStats(void) {
    g_stats.widgets = g_wCount;
    uint32_t activos = 0;
    for (uint32_t i = 0; i < g_twCount; i++)
        if (g_tw[i].active) activos++;
    g_stats.tweens = activos;
    uint32_t entradas = 0;
    for (uint32_t i = 0; i < g_locCount; i++)
        if (g_loc[i].active) entradas++;
    g_stats.entries = entradas;
    return &g_stats;
}
