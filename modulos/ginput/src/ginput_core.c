/* ginput — núcleo del módulo 12 (Input). Diseño: docs/MOTOR.md. */

#include "ginput.h"

#include <stdlib.h>
#include <string.h>

#define GIN_DEF_ACTIONS 64
#define GIN_DEF_BINDINGS 128
#define GIN_DEF_SOURCES 8
#define GIN_DEF_DEADZONE 0.12f
#define GIN_DEF_COMBOS 16
#define GIN_DEF_RUMBLE 32

typedef struct {
    char name[GIN_MAX_NAME + 1];
    float value;     /* procesado 0..1 (snapshot del frame) */
    float raw;       /* antes de curva/sensibilidad */
    float prev;
    float threshold;
    float sens;
    GICurve curve;
    bool invert;
    /* F0: consumo + auto-repeat */
    bool consumed;
    bool repeatOn;
    uint32_t repeatDelay; /* ticks de mantenimiento antes del 1er repeat */
    uint32_t repeatRate;  /* ticks entre repeats */
    uint32_t held;        /* ticks continuos con valor >= umbral */
    uint32_t next;        /* tick (relativo) del próximo repeat */
    bool repeated;
} GinAction;

typedef struct {
    int action;
    int source;
    uint32_t control;
    bool isAxis;
} GinBinding;

typedef struct {
    char name[GIN_MAX_NAME + 1];
    uint32_t buttons;
    uint32_t axes;
    uint8_t* btnState;
    float* axisVal;
    float* deadZone;
    bool alive;
} GinSource;

/* F0: combo = secuencia de acciones que debe completarse con bordes de
 * Pressed dentro de una ventana de ticks. */
typedef struct {
    int seq[GIN_MAX_COMBO];
    uint32_t n;
    uint32_t ventana;
    uint32_t progress;
    uint32_t windowStart;
    uint32_t lastFired; /* tick de la última culminación */
    bool alive;
} GinCombo;

/* F0: cola FIFO global de comandos de vibración (drena el adaptador). */
typedef struct {
    int fuente;
    GIRumble cmd;
} GinRumbleEntry;

static GinAction* g_actions;
static uint32_t g_actionCap, g_actionCount;
static GinBinding* g_bindings;
static uint32_t g_bindCap, g_bindCount;
static GinSource* g_sources;
static uint32_t g_sourceCap, g_sourceCount;
static GinCombo* g_combos;
static uint32_t g_comboCap, g_comboCount;
static GinRumbleEntry* g_rumble;
static uint32_t g_rumbleCap, g_rumbleCount;
static uint32_t g_tick;
static bool g_inited;
static GIStats g_stats;

/* ---------------- utilidades ----------------------------------------- */

static bool name_valid(const char* n) {
    if (!n || n[0] == '\0') return false;
    return strlen(n) <= GIN_MAX_NAME;
}

static float clamp01(float v) {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

/* ---------------- ciclo de vida --------------------------------------- */

GIResult GI_Init(const GIConfig* cfg) {
    if (g_inited) GI_Shutdown();

    GIConfig def;
    if (!cfg) {
        memset(&def, 0, sizeof def); /* 0 = defectos en TODOS los campos */
        cfg = &def;
    }
    g_actionCap = cfg->maxActions ? cfg->maxActions : GIN_DEF_ACTIONS;
    g_bindCap = cfg->maxBindings ? cfg->maxBindings : GIN_DEF_BINDINGS;
    g_sourceCap = cfg->maxSources ? cfg->maxSources : GIN_DEF_SOURCES;
    g_comboCap = cfg->maxCombos ? cfg->maxCombos : GIN_DEF_COMBOS;
    g_rumbleCap = cfg->maxRumble ? cfg->maxRumble : GIN_DEF_RUMBLE;

    g_actions = (GinAction*)calloc(g_actionCap, sizeof(GinAction));
    g_bindings = (GinBinding*)calloc(g_bindCap, sizeof(GinBinding));
    g_sources = (GinSource*)calloc(g_sourceCap, sizeof(GinSource));
    g_combos = (GinCombo*)calloc(g_comboCap, sizeof(GinCombo));
    g_rumble = (GinRumbleEntry*)calloc(g_rumbleCap, sizeof(GinRumbleEntry));
    if (!g_actions || !g_bindings || !g_sources || !g_combos || !g_rumble) {
        GI_Shutdown();
        return GIN_ERR_ARG;
    }
    g_actionCount = 0;
    g_bindCount = 0;
    g_sourceCount = 0;
    g_comboCount = 0;
    g_rumbleCount = 0;
    g_tick = 0;
    g_inited = true;
    memset(&g_stats, 0, sizeof g_stats);
    return GIN_OK;
}

void GI_Shutdown(void) {
    if (g_sources) {
        for (uint32_t i = 0; i < g_sourceCap; i++) {
            free(g_sources[i].btnState);
            free(g_sources[i].axisVal);
            free(g_sources[i].deadZone);
        }
    }
    free(g_actions);
    free(g_bindings);
    free(g_sources);
    free(g_combos);
    free(g_rumble);
    g_actions = NULL;
    g_bindings = NULL;
    g_sources = NULL;
    g_combos = NULL;
    g_rumble = NULL;
    g_actionCap = g_actionCount = 0;
    g_bindCap = g_bindCount = 0;
    g_sourceCap = g_sourceCount = 0;
    g_comboCap = g_comboCount = 0;
    g_rumbleCap = g_rumbleCount = 0;
    g_tick = 0;
    g_inited = false;
    memset(&g_stats, 0, sizeof g_stats);
}

const GIStats* GI_GetStats(void) {
    g_stats.actions = g_actionCount;
    g_stats.bindings = g_bindCount;
    g_stats.sources = g_sourceCount;
    g_stats.combos = g_comboCount;
    return &g_stats;
}

/* ---------------- fuentes --------------------------------------------- */

int GI_AddSource(const char* nombre, uint32_t botones, uint32_t ejes) {
    if (!g_inited || !name_valid(nombre)) return -1;
    if (g_sourceCount >= g_sourceCap) return -1;
    if (botones > 1024u || ejes > 64u) return -1;
    GinSource* s = &g_sources[g_sourceCount];
    memset(s, 0, sizeof *s);
    strcpy(s->name, nombre);
    s->buttons = botones;
    s->axes = ejes;
    s->alive = true;
    if (botones > 0) {
        s->btnState = (uint8_t*)calloc(botones, 1);
        if (!s->btnState) return -1;
    }
    if (ejes > 0) {
        s->axisVal = (float*)calloc(ejes, sizeof(float));
        s->deadZone = (float*)calloc(ejes, sizeof(float));
        if (!s->axisVal || !s->deadZone) {
            free(s->btnState);
            free(s->axisVal);
            free(s->deadZone);
            memset(s, 0, sizeof *s);
            return -1;
        }
        for (uint32_t i = 0; i < ejes; i++) s->deadZone[i] = GIN_DEF_DEADZONE;
    }
    return (int)g_sourceCount++;
}

int GI_FindSource(const char* nombre) {
    if (!g_inited || !nombre) return -1;
    for (uint32_t i = 0; i < g_sourceCount; i++)
        if (strcmp(g_sources[i].name, nombre) == 0) return (int)i;
    return -1;
}

void GI_SetButton(int fuente, uint32_t boton, bool down) {
    if (!g_inited || fuente < 0 || (uint32_t)fuente >= g_sourceCount) return;
    GinSource* s = &g_sources[fuente];
    if (boton >= s->buttons) return;
    s->btnState[boton] = down ? 1u : 0u;
}

void GI_SetAxis(int fuente, uint32_t eje, float valor) {
    if (!g_inited || fuente < 0 || (uint32_t)fuente >= g_sourceCount) return;
    GinSource* s = &g_sources[fuente];
    if (eje >= s->axes) return;
    if (valor < -1.0f) valor = -1.0f;
    if (valor > 1.0f) valor = 1.0f;
    s->axisVal[eje] = valor;
}

GIResult GI_SetDeadZone(int fuente, uint32_t eje, float dz) {
    if (!g_inited) return GIN_ERR_STATE;
    if (fuente < 0 || (uint32_t)fuente >= g_sourceCount) return GIN_ERR_NOT_FOUND;
    GinSource* s = &g_sources[fuente];
    if (eje >= s->axes) return GIN_ERR_ARG;
    if (dz < 0.0f) dz = 0.0f;
    if (dz > 0.9f) dz = 0.9f;
    s->deadZone[eje] = dz;
    return GIN_OK;
}

/* ---------------- acciones --------------------------------------------- */

int GI_AddAction(const char* nombre) {
    if (!g_inited || !name_valid(nombre)) return -1;
    if (GI_FindAction(nombre) >= 0) return -1;
    if (g_actionCount >= g_actionCap) return -1;
    GinAction* a = &g_actions[g_actionCount];
    memset(a, 0, sizeof *a);
    strcpy(a->name, nombre);
    a->threshold = 0.5f;
    a->sens = 1.0f;
    a->curve = GI_CURVE_LINEAR;
    return (int)g_actionCount++;
}

int GI_FindAction(const char* nombre) {
    if (!g_inited || !nombre) return -1;
    for (uint32_t i = 0; i < g_actionCount; i++)
        if (strcmp(g_actions[i].name, nombre) == 0) return (int)i;
    return -1;
}

static GinAction* action_at(int accion) {
    if (!g_inited || accion < 0 || (uint32_t)accion >= g_actionCount)
        return NULL;
    return &g_actions[accion];
}

GIResult GI_Bind(int accion, int fuente, uint32_t control, bool esEje) {
    if (!g_inited) return GIN_ERR_STATE;
    if (!action_at(accion)) return GIN_ERR_NOT_FOUND;
    if (fuente < 0 || (uint32_t)fuente >= g_sourceCount)
        return GIN_ERR_NOT_FOUND;
    GinSource* s = &g_sources[fuente];
    if (esEje ? (control >= s->axes) : (control >= s->buttons))
        return GIN_ERR_ARG;
    if (g_bindCount >= g_bindCap) return GIN_ERR_FULL;
    GinBinding* b = &g_bindings[g_bindCount++];
    b->action = accion;
    b->source = fuente;
    b->control = control;
    b->isAxis = esEje;
    return GIN_OK;
}

void GI_UnbindAll(int accion) {
    if (!g_inited || accion < 0) return;
    uint32_t w = 0;
    for (uint32_t i = 0; i < g_bindCount; i++) {
        if (g_bindings[i].action != accion) g_bindings[w++] = g_bindings[i];
    }
    g_bindCount = w;
}

GIResult GI_SetCurve(int accion, GICurve curva) {
    GinAction* a = action_at(accion);
    if (!a) return GIN_ERR_NOT_FOUND;
    if (curva < GI_CURVE_LINEAR || curva > GI_CURVE_BINARY) return GIN_ERR_ARG;
    a->curve = curva;
    return GIN_OK;
}

GIResult GI_SetSensitivity(int accion, float s) {
    GinAction* a = action_at(accion);
    if (!a) return GIN_ERR_NOT_FOUND;
    if (s <= 0.0f) return GIN_ERR_ARG;
    a->sens = s;
    return GIN_OK;
}

GIResult GI_SetInvert(int accion, bool invertir) {
    GinAction* a = action_at(accion);
    if (!a) return GIN_ERR_NOT_FOUND;
    a->invert = invertir;
    return GIN_OK;
}

GIResult GI_SetThreshold(int accion, float t) {
    GinAction* a = action_at(accion);
    if (!a) return GIN_ERR_NOT_FOUND;
    if (t < 0.0f || t > 1.0f) return GIN_ERR_ARG;
    a->threshold = t;
    return GIN_OK;
}

/* ---------------- snapshot del frame ----------------------------------- */

static float dead_zone_scale(float x, float dz) {
    float a = x < 0.0f ? -x : x;
    if (a <= dz) return 0.0f;
    return (a - dz) / (1.0f - dz); /* escalada SDL: reaparece suave */
}

void GI_Update(void) {
    if (!g_inited) return;
    g_tick++;
    /* F0: el consumo dura hasta el inicio del siguiente frame */
    for (uint32_t i = 0; i < g_actionCount; i++) g_actions[i].consumed = false;
    for (uint32_t i = 0; i < g_actionCount; i++) {
        GinAction* a = &g_actions[i];
        a->prev = a->value;
        float best = 0.0f;
        float raw = 0.0f;
        for (uint32_t j = 0; j < g_bindCount; j++) {
            GinBinding* b = &g_bindings[j];
            if (b->action != (int)i) continue;
            GinSource* s = &g_sources[b->source];
            float v;
            if (!b->isAxis) {
                v = s->btnState[b->control] ? 1.0f : 0.0f;
            } else {
                float x = s->axisVal[b->control];
                v = dead_zone_scale(x, s->deadZone[b->control]);
                if (x < 0.0f) v = -v; /* conserva el signo */
            }
            if (v > raw) raw = v;
            if (a->invert && b->isAxis) v = -v;
            if (v < 0.0f) v = 0.0f;
            v *= a->sens;
            if (a->curve == GI_CURVE_EXPO) v = v * (v < 0.0f ? -v : v);
            else if (a->curve == GI_CURVE_BINARY) v = v >= 0.5f ? 1.0f : 0.0f;
            v = clamp01(v);
            if (v > best) best = v;
        }
        a->raw = clamp01(raw);
        a->value = best;
    }
    /* F0: auto-repeat por acción (máquina de estados sobre la señal
     * física: ticks = llamadas a GI_Update, cero reloj de pared) */
    for (uint32_t i = 0; i < g_actionCount; i++) {
        GinAction* a = &g_actions[i];
        if (a->value >= a->threshold) {
            if (a->held < UINT32_MAX) a->held++;
            if (a->held == 1) {
                a->repeated = false;
                if (a->repeatOn) a->next = a->held + a->repeatDelay;
            } else {
                a->repeated = a->repeatOn && a->held >= a->next;
                if (a->repeated) {
                    a->next = (a->next > UINT32_MAX - a->repeatRate)
                                  ? UINT32_MAX
                                  : a->next + a->repeatRate;
                }
            }
        } else {
            a->held = 0;
            a->repeated = false;
        }
    }
    /* F0: combos, por ORDEN DE ALTA (determinista). Expiración ANTES
     * del matching del tick; los bordes de Pressed de acciones ajenas
     * al combo no lo afectan. */
    for (uint32_t c = 0; c < g_comboCount; c++) {
        GinCombo* cb = &g_combos[c];
        if (!cb->alive) continue;
        if (cb->progress > 0 && g_tick - cb->windowStart >= cb->ventana)
            cb->progress = 0;
        for (uint32_t p = 0; p < g_actionCount; p++) {
            GinAction* a = &g_actions[p];
            if (!(a->value >= a->threshold && a->prev < a->threshold))
                continue;
            bool enCombo = false;
            for (uint32_t k = 0; k < cb->n; k++) {
                if (cb->seq[k] == (int)p) {
                    enCombo = true;
                    break;
                }
            }
            if (!enCombo) continue; /* acción ajena: no afecta */
            if (cb->seq[cb->progress] == (int)p) {
                /* el paso esperado: avanza */
                cb->progress++;
                if (cb->progress == 1) cb->windowStart = g_tick;
                if (cb->progress == cb->n) {
                    cb->lastFired = g_tick;
                    cb->progress = 0;
                }
            } else if (cb->seq[0] == (int)p) {
                cb->progress = 1; /* reinicia por el primer paso */
                cb->windowStart = g_tick;
            } else {
                cb->progress = 0; /* paso equivocado: reset */
            }
        }
    }
    g_stats.updates++;
}

/* ---------------- consultas --------------------------------------------- */

bool GI_DownId(int accion, bool* out) {
    GinAction* a = action_at(accion);
    if (!a) {
        if (out) *out = false;
        return false;
    }
    if (out) *out = !a->consumed && a->value >= a->threshold;
    return true;
}

bool GI_Down(const char* accion) {
    bool v = false;
    GI_DownId(GI_FindAction(accion), &v);
    return v;
}

bool GI_PressedId(int accion, bool* out) {
    GinAction* a = action_at(accion);
    if (!a) {
        if (out) *out = false;
        return false;
    }
    if (out)
        *out = !a->consumed && a->value >= a->threshold &&
               a->prev < a->threshold;
    return true;
}

bool GI_Pressed(const char* accion) {
    bool v = false;
    GI_PressedId(GI_FindAction(accion), &v);
    return v;
}

bool GI_ReleasedId(int accion, bool* out) {
    GinAction* a = action_at(accion);
    if (!a) {
        if (out) *out = false;
        return false;
    }
    if (out)
        *out = !a->consumed && a->value < a->threshold &&
               a->prev >= a->threshold;
    return true;
}

bool GI_Released(const char* accion) {
    bool v = false;
    GI_ReleasedId(GI_FindAction(accion), &v);
    return v;
}

void GI_ValueId(int accion, float* out) {
    if (out) *out = 0.0f;
    GinAction* a = action_at(accion);
    if (a && out && !a->consumed) *out = a->value;
}

float GI_Value(const char* accion) {
    float v = 0.0f;
    GI_ValueId(GI_FindAction(accion), &v);
    return v;
}

float GI_RawValue(const char* accion) {
    GinAction* a = action_at(GI_FindAction(accion));
    return a ? a->raw : 0.0f;
}

/* ---------------- perfiles: bindings como datos ------------------------ */

uint32_t GI_SerializeBindings(uint8_t* buf, uint32_t cap) {
    if (!g_inited || !buf) return 0;
    uint32_t need = 4; /* count u32 */
    for (uint32_t i = 0; i < g_bindCount; i++) {
        GinBinding* b = &g_bindings[i];
        need += 1 + (uint32_t)strlen(g_actions[b->action].name);
        need += 1 + (uint32_t)strlen(g_sources[b->source].name);
        need += 5; /* control u32 + esEje u8 */
    }
    if (need > cap) return 0;
    uint32_t pos = 0;
    for (int k = 0; k < 4; k++)
        buf[pos++] = (uint8_t)((g_bindCount >> (8 * k)) & 0xFF);
    for (uint32_t i = 0; i < g_bindCount; i++) {
        GinBinding* b = &g_bindings[i];
        const char* an = g_actions[b->action].name;
        uint32_t al = (uint32_t)strlen(an);
        buf[pos++] = (uint8_t)al;
        memcpy(buf + pos, an, al);
        pos += al;
        const char* sn = g_sources[b->source].name;
        uint32_t sl = (uint32_t)strlen(sn);
        buf[pos++] = (uint8_t)sl;
        memcpy(buf + pos, sn, sl);
        pos += sl;
        for (int k = 0; k < 4; k++)
            buf[pos++] = (uint8_t)((b->control >> (8 * k)) & 0xFF);
        buf[pos++] = b->isAxis ? 1u : 0u;
    }
    return pos;
}

GIResult GI_LoadBindings(const uint8_t* buf, uint32_t len) {
    if (!g_inited) return GIN_ERR_STATE;
    if (!buf || len < 4) return GIN_ERR_DATA;
    uint32_t pos = 0, count = 0;
    for (int k = 0; k < 4; k++)
        count |= (uint32_t)buf[pos++] << (8 * k);
    g_bindCount = 0; /* REEMPLAZA, no mezcla: doc "limpia y aplica" (U77) */
    for (uint32_t i = 0; i < count; i++) {
        if (pos >= len) return GIN_ERR_DATA;
        uint32_t al = buf[pos++];
        if (pos + al + 1 > len) return GIN_ERR_DATA;
        char aname[GIN_MAX_NAME + 1];
        if (al == 0 || al > GIN_MAX_NAME) return GIN_ERR_DATA;
        memcpy(aname, buf + pos, al);
        aname[al] = '\0';
        pos += al;
        if (pos >= len) return GIN_ERR_DATA;
        uint32_t sl = buf[pos++];
        if (sl == 0 || sl > GIN_MAX_NAME) return GIN_ERR_DATA;
        char sname[GIN_MAX_NAME + 1];
        if (pos + sl + 5 > len) return GIN_ERR_DATA;
        memcpy(sname, buf + pos, sl);
        sname[sl] = '\0';
        pos += sl;
        uint32_t control = 0;
        for (int k = 0; k < 4; k++)
            control |= (uint32_t)buf[pos++] << (8 * k);
        bool esEje = buf[pos++] != 0;
        int act = GI_FindAction(aname);
        int src = GI_FindSource(sname);
        if (act < 0 || src < 0) continue; /* se salta, no aborta */
        GI_Bind(act, src, control, esEje); /* FULL: se salta también */
    }
    return GIN_OK;
}

/* ---------------- F0: consumo de input --------------------------------- */

GIResult GI_ConsumeId(int accion) {
    if (!g_inited) return GIN_ERR_STATE;
    GinAction* a = action_at(accion);
    if (!a) return GIN_ERR_NOT_FOUND;
    a->consumed = true; /* idempotente dentro del frame */
    return GIN_OK;
}

GIResult GI_Consume(const char* accion) {
    return GI_ConsumeId(GI_FindAction(accion));
}

bool GI_ConsumedId(int accion, bool* out) {
    GinAction* a = action_at(accion);
    if (out) *out = a ? a->consumed : false;
    return a != NULL;
}

bool GI_Consumed(const char* accion) {
    bool v = false;
    GI_ConsumedId(GI_FindAction(accion), &v);
    return v;
}

/* ---------------- F0: auto-repeat --------------------------------------- */

GIResult GI_SetRepeatId(int accion, uint32_t delayTicks, uint32_t rateTicks) {
    GinAction* a = action_at(accion);
    if (!a) return GIN_ERR_NOT_FOUND;
    if (delayTicks == 0 && rateTicks == 0) {
        a->repeatOn = false;
        a->repeatDelay = 0;
        a->repeatRate = 0;
        return GIN_OK;
    }
    if (rateTicks == 0) return GIN_ERR_ARG;
    a->repeatOn = true;
    a->repeatDelay = delayTicks;
    a->repeatRate = rateTicks;
    return GIN_OK;
}

bool GI_RepeatedId(int accion, bool* out) {
    GinAction* a = action_at(accion);
    if (!a) {
        if (out) *out = false;
        return false;
    }
    if (out) *out = !a->consumed && a->repeated;
    return true;
}

bool GI_Repeated(const char* accion) {
    bool v = false;
    GI_RepeatedId(GI_FindAction(accion), &v);
    return v;
}

/* ---------------- F0: combos -------------------------------------------- */

int GI_ComboAdd(const int* acciones, uint32_t n, uint32_t ventanaTicks) {
    if (!g_inited || !acciones) return -1;
    if (n == 0 || n > GIN_MAX_COMBO) return -1;
    if (ventanaTicks == 0) return -1;
    for (uint32_t k = 0; k < n; k++) {
        if (!action_at(acciones[k])) return -1;
    }
    if (g_comboCount >= g_comboCap) return -1;
    GinCombo* cb = &g_combos[g_comboCount];
    memset(cb, 0, sizeof *cb);
    for (uint32_t k = 0; k < n; k++) cb->seq[k] = acciones[k];
    cb->n = n;
    cb->ventana = ventanaTicks;
    cb->alive = true;
    return (int)g_comboCount++;
}

bool GI_ComboFiredId(int combo, bool* out) {
    bool fired = false;
    if (g_inited && combo >= 0 && (uint32_t)combo < g_comboCount &&
        g_combos[combo].alive) {
        fired = g_combos[combo].lastFired == g_tick && g_tick > 0;
    }
    if (out) *out = fired;
    return fired;
}

bool GI_ComboFired(int combo) {
    return GI_ComboFiredId(combo, NULL);
}

/* ---------------- F0: vibración (cola FIFO para el adaptador) ----------- */

GIResult GI_Rumble(int fuente, uint32_t ms, uint16_t fuerte, uint16_t debil) {
    if (!g_inited) return GIN_ERR_STATE;
    if (fuente < 0 || (uint32_t)fuente >= g_sourceCount)
        return GIN_ERR_NOT_FOUND;
    if (ms == 0) return GIN_ERR_ARG;
    if (g_rumbleCount >= g_rumbleCap) return GIN_ERR_FULL;
    g_rumble[g_rumbleCount].fuente = fuente;
    g_rumble[g_rumbleCount].cmd.ms = ms;
    g_rumble[g_rumbleCount].cmd.fuerte = fuerte;
    g_rumble[g_rumbleCount].cmd.debil = debil;
    g_rumbleCount++;
    g_stats.rumbles++;
    return GIN_OK;
}

bool GI_RumblePop(int fuente, GIRumble* out) {
    if (out) {
        out->ms = 0;
        out->fuerte = 0;
        out->debil = 0;
    }
    if (!g_inited || fuente < 0 || (uint32_t)fuente >= g_sourceCount)
        return false;
    for (uint32_t i = 0; i < g_rumbleCount; i++) {
        if (g_rumble[i].fuente != fuente) continue;
        if (out) *out = g_rumble[i].cmd;
        for (uint32_t j = i; j + 1 < g_rumbleCount; j++)
            g_rumble[j] = g_rumble[j + 1]; /* compacta: conserva FIFO */
        g_rumbleCount--;
        return true;
    }
    return false;
}
