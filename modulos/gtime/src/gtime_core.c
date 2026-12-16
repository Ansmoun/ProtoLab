/* gtime_core.c — núcleo del módulo gtime (C99 puro). */
#include "gtime.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ pools */

#define GTM_MAX_TIMERS     256
#define GTM_MAX_TWENS      256
#define GTM_MAX_ALARM_OWNERS 128
#define GTM_NAME_LEN       24
#define GTM_HANDLE_INDEX(h)  ((h) & 0xFFFFu)
#define GTM_HANDLE_GEN(h)    ((h) >> 16)
#define GTM_HANDLE_MAKE(gen, idx) ((((uint32_t)(gen)) << 16) | (uint32_t)(idx))
#define GTM_INDEX_INVALID  0xFFFFu

typedef struct GTMTimer {
    uint32_t   gen;          /* generación del handle (crece por reuso)    */
    bool       active;
    int32_t    layer;
    double     duration;
    double     remaining;
    int32_t    repeats;      /* 0 un disparo, n extra, -1 infinito         */
    GTMCallback cb;
    void*      ud;
    bool       firedThisFrame;
} GTMTimer;

typedef struct GTMTween {
    uint32_t   gen;
    bool       active;
    int32_t    layer;
    double     from, to, duration, elapsed;
    GTMEase    ease;
    float*     bind;
    GTMCallback cb;
    void*      ud;
    bool       finishedThisFrame;
} GTMTween;

typedef struct GTMAlarmBank {
    uint32_t owner;
    bool     used;
    double   rem[GTM_ALARM_SLOTS];
    uint8_t  firedMask;
} GTMAlarmBank;

typedef struct GTMLayer {
    char   name[GTM_NAME_LEN];
    double scale;
    double time;
    bool   used;
    bool   paused;      /* v0.2: capa congelada (master y otras siguen)  */
} GTMLayer;

struct GTMWorld {
    /* config efectiva */
    double fixedDt;
    int    maxSteps;
    double timeScale;

    /* reloj maestro */
    double   accum;
    double   time;
    double   realTime;
    uint64_t ticks;
    uint32_t stepsThisFrame;

    /* capas */
    GTMLayer layers[GTM_MAX_LAYERS];
    uint32_t layerCount;

    /* pools */
    GTMTimer timers[GTM_MAX_TIMERS];
    uint32_t fired[GTM_MAX_TIMERS];
    uint32_t firedCount;

    GTMTween tweens[GTM_MAX_TWENS];
    uint32_t finished[GTM_MAX_TWENS];
    uint32_t finishedCount;

    GTMAlarmBank banks[GTM_MAX_ALARM_OWNERS];
    uint32_t     bankCount; /* bancos usados (no compactados)                  */
};

/* ----------------------------------------------------------------- util */

static double safe_dt(double dt)
{
    if (isnan(dt) || dt < 0.0)
        return 0.0;
    return dt;
}

GTMWorld* GTM_New(const GTMConfig* cfg)
{
    GTMWorld* w = (GTMWorld*)calloc(1, sizeof(GTMWorld));
    if (!w)
        return NULL;

    w->fixedDt   = (cfg && cfg->fixedDt > 0.0) ? cfg->fixedDt : (1.0 / 60.0);
    w->maxSteps  = (cfg && cfg->maxStepsPerFrame > 0) ? cfg->maxStepsPerFrame : 5;
    w->timeScale = (cfg && cfg->timeScale > 0.0) ? cfg->timeScale : 1.0;

    GTMLayer* m = &w->layers[0];
    m->used = true;
    memcpy(m->name, "master", 7);
    m->scale = w->timeScale;
    w->layerCount = 1;

    return w;
}

void GTM_Free(GTMWorld* w)
{
    free(w);
}

/* --------------------------------------------------------------- capas */

int GTM_AddLayer(GTMWorld* w, const char* name, double scale)
{
    if (!w || !name || !name[0])
        return -1;

    int existing = GTM_LayerByName(w, name);
    if (existing >= 0)
        return existing;

    if (w->layerCount >= GTM_MAX_LAYERS)
        return -1;

    GTMLayer* l = &w->layers[w->layerCount];
    l->used  = true;
    l->scale = (scale >= 0.0) ? scale : 0.0;
    strncpy(l->name, name, GTM_NAME_LEN - 1);
    l->name[GTM_NAME_LEN - 1] = '\0';

    return (int)w->layerCount++;
}

int GTM_LayerByName(GTMWorld* w, const char* name)
{
    if (!w || !name)
        return -1;
    for (uint32_t i = 0; i < w->layerCount; i++) {
        if (w->layers[i].used && strcmp(w->layers[i].name, name) == 0)
            return (int)i;
    }
    return -1;
}

void GTM_SetLayerScale(GTMWorld* w, int layer, double scale)
{
    if (!w || layer < 0 || layer >= (int)w->layerCount)
        return;
    w->layers[layer].scale = (scale >= 0.0) ? scale : 0.0;
    if (layer == 0)
        w->timeScale = w->layers[0].scale;
}

double GTM_LayerScale(GTMWorld* w, int layer)
{
    if (!w || layer < 0 || layer >= (int)w->layerCount)
        return 0.0;
    return w->layers[layer].scale;
}

double GTM_LayerTime(GTMWorld* w, int layer)
{
    if (!w || layer < 0 || layer >= (int)w->layerCount)
        return 0.0;
    return w->layers[layer].time;
}

const char* GTM_LayerName(GTMWorld* w, int layer)
{
    if (!w || layer < 0 || layer >= (int)w->layerCount)
        return NULL;
    return w->layers[layer].name;
}

/* ------------------------------------------------------- reloj maestro */

uint64_t GTM_TickCount(GTMWorld* w)     { return w ? w->ticks : 0; }
double   GTM_Time(GTMWorld* w)          { return w ? w->time : 0.0; }
double   GTM_RealTime(GTMWorld* w)      { return w ? w->realTime : 0.0; }
uint32_t GTM_StepsThisFrame(GTMWorld* w){ return w ? w->stepsThisFrame : 0; }

double GTM_Alpha(GTMWorld* w)
{
    if (!w || w->fixedDt <= 0.0)
        return 0.0;
    double a = w->accum / w->fixedDt;
    if (a < 0.0) a = 0.0;
    if (a > 1.0) a = 1.0;
    return a;
}

double GTM_FixedDt(GTMWorld* w) { return w ? w->fixedDt : 0.0; }

bool GTM_SetLayerPaused(GTMWorld* w, int layer, bool paused)
{
    if (!w || layer <= 0 || layer >= (int)w->layerCount)
        return false;      /* la capa 0 es el reloj maestro: no se pausa */
    w->layers[layer].paused = paused;
    return true;
}

bool GTM_LayerPaused(GTMWorld* w, int layer)
{
    if (!w || layer < 0 || layer >= (int)w->layerCount)
        return false;
    return w->layers[layer].paused;
}

void GTM_SetTimeScale(GTMWorld* w, double scale)
{
    GTM_SetLayerScale(w, 0, scale);
}

double GTM_TimeScale(GTMWorld* w)
{
    return GTM_LayerScale(w, 0);
}

/* ----------------------------------------------------------------- tick */

static double layer_dt(GTMWorld* w, int32_t layer, double realDt)
{
    if (layer < 0 || layer >= (int)w->layerCount)
        return 0.0;
    if (w->layers[layer].paused)
        return 0.0;
    return realDt * w->layers[layer].scale;
}

static void tick_timers(GTMWorld* w, double realDt)
{
    for (uint32_t i = 0; i < GTM_MAX_TIMERS; i++) {
        GTMTimer* t = &w->timers[i];
        if (!t->active)
            continue;
        t->firedThisFrame = false;
        t->remaining -= layer_dt(w, t->layer, realDt);
        if (t->remaining > 0.0)
            continue;

        /* disparo */
        t->firedThisFrame = true;
        w->fired[w->firedCount++] = GTM_HANDLE_MAKE(t->gen, i + 1);
        if (t->cb)
            t->cb(w, w->fired[w->firedCount - 1], t->ud);

        if (t->repeats > 0) {
            t->repeats--;
            t->remaining += t->duration;
            if (t->remaining <= 0.0)
                t->remaining = t->duration;
        } else if (t->repeats < 0) {
            t->remaining += t->duration;
            if (t->remaining <= 0.0)
                t->remaining = t->duration;
        } else {
            t->active = false; /* one-shot: libre (gen se conserva)        */
        }
    }
}

static void tick_alarms(GTMWorld* w, double realDt)
{
    double dt = layer_dt(w, 0, realDt);
    for (uint32_t b = 0; b < GTM_MAX_ALARM_OWNERS; b++) {
        GTMAlarmBank* bank = &w->banks[b];
        if (!bank->used)
            continue;
        bank->firedMask = 0;
        for (int s = 0; s < GTM_ALARM_SLOTS; s++) {
            if (bank->rem[s] < 0.0)
                continue;
            bank->rem[s] -= dt;
            if (bank->rem[s] <= 0.0) {
                bank->rem[s] = -1.0;      /* convención GameMaker: -1 off */
                bank->firedMask |= (uint8_t)(1u << s);
            }
        }
    }
}

static void tick_tweens(GTMWorld* w, double realDt)
{
    for (uint32_t i = 0; i < GTM_MAX_TWENS; i++) {
        GTMTween* tw = &w->tweens[i];
        if (!tw->active)
            continue;
        tw->finishedThisFrame = false;
        tw->elapsed += layer_dt(w, tw->layer, realDt);

        double t = (tw->duration > 0.0) ? (tw->elapsed / tw->duration) : 1.0;
        if (t < 0.0) t = 0.0;
        if (t > 1.0) t = 1.0;

        double v = tw->from + (tw->to - tw->from) * GTM_Ease(tw->ease, t);

        if (t >= 1.0)
            v = tw->to; /* aterrizaje exacto: determinismo                */

        if (tw->bind)
            *tw->bind = (float)v;

        if (t >= 1.0) {
            tw->finishedThisFrame = true;
            w->finished[w->finishedCount++] = GTM_HANDLE_MAKE(tw->gen, i + 1);
            if (tw->cb)
                tw->cb(w, w->finished[w->finishedCount - 1], tw->ud);
            tw->active = false;
        }
    }
}

void GTM_Tick(GTMWorld* w, double realDt)
{
    if (!w)
        return;

    realDt = safe_dt(realDt);
    w->realTime += realDt;
    w->stepsThisFrame = 0;
    w->firedCount = 0;
    w->finishedCount = 0;

    /* capas: tiempo continuo */
    for (uint32_t i = 0; i < w->layerCount; i++)
        w->layers[i].time += layer_dt(w, (int32_t)i, realDt);

    /* reloj maestro: acumulador de paso fijo con guardia anti-espiral */
    double dt0 = layer_dt(w, 0, realDt);
    w->accum += dt0;

    int steps = 0;
    while (w->accum >= w->fixedDt && steps < w->maxSteps) {
        w->time += w->fixedDt;
        w->ticks++;
        w->accum -= w->fixedDt;
        steps++;
    }
    if (w->accum >= w->fixedDt)
        w->accum = 0.0; /* spiral of death: se descarta el excedente      */
    w->stepsThisFrame = (uint32_t)steps;

    /* consumidores de tiempo (delta de capa, no de paso fijo)           */
    tick_timers(w, realDt);
    tick_alarms(w, realDt);
    tick_tweens(w, realDt);
}

/* --------------------------------------------------------------- timers */

uint32_t GTM_TimerStart(GTMWorld* w, int layer, double seconds, int32_t repeats)
{
    if (!w || seconds <= 0.0)
        return 0;
    if (layer < 0 || layer >= (int)w->layerCount)
        return 0;

    for (uint32_t i = 0; i < GTM_MAX_TIMERS; i++) {
        GTMTimer* t = &w->timers[i];
        if (t->active)
            continue;
        uint32_t gen = (t->gen + 1 >= 0xFFFFu) ? 1u : t->gen + 1;
        memset(t, 0, sizeof(*t));
        t->gen       = gen;
        t->active    = true;
        t->layer     = layer;
        t->duration  = seconds;
        t->remaining = seconds;
        t->repeats   = repeats;
        return GTM_HANDLE_MAKE(gen, i + 1);
    }
    return 0;
}

bool GTM_TimerActive(GTMWorld* w, uint32_t handle)
{
    if (!w || handle == 0)
        return false;
    uint32_t idx = GTM_HANDLE_INDEX(handle) - 1;
    if (idx >= GTM_MAX_TIMERS)
        return false;
    const GTMTimer* t = &w->timers[idx];
    return t->active && GTM_HANDLE_GEN(handle) == t->gen;
}

double GTM_TimerRemaining(GTMWorld* w, uint32_t handle)
{
    if (!GTM_TimerActive(w, handle))
        return -1.0;
    return w->timers[GTM_HANDLE_INDEX(handle) - 1].remaining;
}

double GTM_TimerDuration(GTMWorld* w, uint32_t handle)
{
    if (!GTM_TimerActive(w, handle))
        return -1.0;
    return w->timers[GTM_HANDLE_INDEX(handle) - 1].duration;
}

int32_t GTM_TimerRepeats(GTMWorld* w, uint32_t handle)
{
    if (!GTM_TimerActive(w, handle))
        return -2;
    return w->timers[GTM_HANDLE_INDEX(handle) - 1].repeats;
}

void GTM_TimerCancel(GTMWorld* w, uint32_t handle)
{
    if (!GTM_TimerActive(w, handle))
        return;
    w->timers[GTM_HANDLE_INDEX(handle) - 1].active = false;
}

void GTM_TimerSetCallback(GTMWorld* w, uint32_t h, GTMCallback cb, void* ud)
{
    if (!GTM_TimerActive(w, h))
        return;
    GTMTimer* t = &w->timers[GTM_HANDLE_INDEX(h) - 1];
    t->cb = cb;
    t->ud = ud;
}

uint32_t GTM_TimersFiredCount(GTMWorld* w) { return w ? w->firedCount : 0; }

uint32_t GTM_TimersFiredAt(GTMWorld* w, uint32_t i)
{
    if (!w || i >= w->firedCount)
        return 0;
    return w->fired[i];
}

/* --------------------------------------------------------------- alarms */

bool GTM_AlarmSet(GTMWorld* w, uint32_t owner, int slot, double seconds)
{
    if (!w || slot < 0 || slot >= GTM_ALARM_SLOTS)
        return false;

    GTMAlarmBank* bank = NULL;
    for (uint32_t b = 0; b < GTM_MAX_ALARM_OWNERS; b++) {
        if (w->banks[b].used && w->banks[b].owner == owner) {
            bank = &w->banks[b];
            break;
        }
        if (!bank && !w->banks[b].used)
            bank = &w->banks[b];
    }
    if (!bank)
        return false;
    if (!bank->used) {
        bank->used  = true;
        bank->owner = owner;
        for (int s = 0; s < GTM_ALARM_SLOTS; s++)
            bank->rem[s] = -1.0;
        w->bankCount++;
    }

    bank->rem[slot] = (seconds > 0.0) ? seconds : -1.0;
    return true;
}

double GTM_AlarmRemaining(GTMWorld* w, uint32_t owner, int slot)
{
    if (!w || slot < 0 || slot >= GTM_ALARM_SLOTS)
        return -1.0;
    for (uint32_t b = 0; b < GTM_MAX_ALARM_OWNERS; b++) {
        if (w->banks[b].used && w->banks[b].owner == owner)
            return w->banks[b].rem[slot];
    }
    return -1.0;
}

bool GTM_AlarmFired(GTMWorld* w, uint32_t owner, int slot)
{
    if (!w || slot < 0 || slot >= GTM_ALARM_SLOTS)
        return false;
    for (uint32_t b = 0; b < GTM_MAX_ALARM_OWNERS; b++) {
        if (w->banks[b].used && w->banks[b].owner == owner)
            return (w->banks[b].firedMask >> slot) & 1;
    }
    return false;
}

uint8_t GTM_AlarmFiredMask(GTMWorld* w, uint32_t owner)
{
    if (!w)
        return 0;
    for (uint32_t b = 0; b < GTM_MAX_ALARM_OWNERS; b++) {
        if (w->banks[b].used && w->banks[b].owner == owner)
            return w->banks[b].firedMask;
    }
    return 0;
}

/* --------------------------------------------------------------- tweens */

double GTM_Ease(GTMEase e, double t)
{
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;

    switch (e) {
    case GTM_EASE_LINEAR:      return t;
    case GTM_EASE_SINE_IN:     return 1.0 - cos(t * (3.14159265358979323846 / 2.0));
    case GTM_EASE_SINE_OUT:    return sin(t * (3.14159265358979323846 / 2.0));
    case GTM_EASE_SINE_INOUT:  return -(cos(3.14159265358979323846 * t) - 1.0) / 2.0;
    case GTM_EASE_QUAD_IN:     return t * t;
    case GTM_EASE_QUAD_OUT:    return 1.0 - (1.0 - t) * (1.0 - t);
    case GTM_EASE_QUAD_INOUT:  return (t < 0.5) ? 2.0 * t * t
                                    : 1.0 - pow(-2.0 * t + 2.0, 2.0) / 2.0;
    case GTM_EASE_CUBIC_IN:    return t * t * t;
    case GTM_EASE_CUBIC_OUT:   return 1.0 - pow(1.0 - t, 3.0);
    case GTM_EASE_CUBIC_INOUT: return (t < 0.5) ? 4.0 * t * t * t
                                    : 1.0 - pow(-2.0 * t + 2.0, 3.0) / 2.0;
    case GTM_EASE_BACK_OUT: {
        const double c1 = 1.70158, c3 = c1 + 1.0;
        return 1.0 + c3 * pow(t - 1.0, 3.0) + c1 * pow(t - 1.0, 2.0);
    }
    case GTM_EASE_ELASTIC_OUT: {
        if (t == 0.0 || t == 1.0)
            return t;
        const double c4 = 2.0 * 3.14159265358979323846 / 3.0;
        return pow(2.0, -10.0 * t) * sin((t * 10.0 - 0.75) * c4) + 1.0;
    }
    case GTM_EASE_BOUNCE_OUT: {
        const double n1 = 7.5625, d1 = 2.75;
        if (t < 1.0 / d1) return n1 * t * t;
        if (t < 2.0 / d1) { t -= 1.5 / d1; return n1 * t * t + 0.75; }
        if (t < 2.5 / d1) { t -= 2.25 / d1; return n1 * t * t + 0.9375; }
        t -= 2.625 / d1;
        return n1 * t * t + 0.984375;
    }
    }
    return t;
}

uint32_t GTM_TweenStart(GTMWorld* w, int layer, double from, double to,
                        double seconds, GTMEase ease)
{
    if (!w || seconds <= 0.0)
        return 0;
    if (layer < 0 || layer >= (int)w->layerCount)
        return 0;

    for (uint32_t i = 0; i < GTM_MAX_TWENS; i++) {
        GTMTween* tw = &w->tweens[i];
        if (tw->active)
            continue;
        uint32_t gen = (tw->gen + 1 >= 0xFFFFu) ? 1u : tw->gen + 1;
        memset(tw, 0, sizeof(*tw));
        tw->gen      = gen;
        tw->active   = true;
        tw->layer    = layer;
        tw->from     = from;
        tw->to       = to;
        tw->duration = seconds;
        tw->ease     = ease;
        return GTM_HANDLE_MAKE(gen, i + 1);
    }
    return 0;
}

bool GTM_TweenActive(GTMWorld* w, uint32_t handle)
{
    if (!w || handle == 0)
        return false;
    uint32_t idx = GTM_HANDLE_INDEX(handle) - 1;
    if (idx >= GTM_MAX_TWENS)
        return false;
    const GTMTween* tw = &w->tweens[idx];
    return tw->active && GTM_HANDLE_GEN(handle) == tw->gen;
}

double GTM_TweenValue(GTMWorld* w, uint32_t handle)
{
    if (!GTM_TweenActive(w, handle))
        return 0.0;
    const GTMTween* tw = &w->tweens[GTM_HANDLE_INDEX(handle) - 1];
    double t = (tw->duration > 0.0) ? (tw->elapsed / tw->duration) : 1.0;
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    return tw->from + (tw->to - tw->from) * GTM_Ease(tw->ease, t);
}

void GTM_TweenBind(GTMWorld* w, uint32_t handle, float* target)
{
    if (!GTM_TweenActive(w, handle))
        return;
    w->tweens[GTM_HANDLE_INDEX(handle) - 1].bind = target;
}

void GTM_TweenCancel(GTMWorld* w, uint32_t handle)
{
    if (!GTM_TweenActive(w, handle))
        return;
    w->tweens[GTM_HANDLE_INDEX(handle) - 1].active = false;
}

void GTM_TweenSetCallback(GTMWorld* w, uint32_t h, GTMCallback cb, void* ud)
{
    if (!GTM_TweenActive(w, h))
        return;
    GTMTween* tw = &w->tweens[GTM_HANDLE_INDEX(h) - 1];
    tw->cb = cb;
    tw->ud = ud;
}

uint32_t GTM_TweensFinishedCount(GTMWorld* w) { return w ? w->finishedCount : 0; }

uint32_t GTM_TweensFinishedAt(GTMWorld* w, uint32_t i)
{
    if (!w || i >= w->finishedCount)
        return 0;
    return w->finished[i];
}

/* ---------------------------------------------------------------- stats */

void GTM_GetStats(GTMWorld* w, GTMStats* out)
{
    if (!out)
        return;
    memset(out, 0, sizeof(*out));
    if (!w)
        return;

    out->time             = w->time;
    out->realTime         = w->realTime;
    out->ticks            = w->ticks;
    out->stepsThisFrame   = w->stepsThisFrame;
    out->alpha            = GTM_Alpha(w);
    out->layers           = w->layerCount;
    out->firedThisFrame   = w->firedCount;
    out->finishedThisFrame = w->finishedCount;
    out->alarmOwners      = w->bankCount;

    for (uint32_t i = 0; i < GTM_MAX_TIMERS; i++)
        if (w->timers[i].active)
            out->activeTimers++;
    for (uint32_t i = 0; i < GTM_MAX_TWENS; i++)
        if (w->tweens[i].active)
            out->activeTweens++;
}
