// rla_core.c — nucleo de Audio: DECIDE la mezcla (buses, voces, espacial,
// ducking, playlist). Sin raylib, sin malloc, tick determinista por dt.
// Fusion documentada en docs/ENGINE.md (FMOD/Wwise x trackers/PSG/Quake).

#include "rla.h"
#include <string.h>
#include <math.h>

#ifndef RLA_DISABLED

typedef struct {
    float volume;
    int   mute;
} RLA_Bus;

typedef struct {
    int   alive, bus, priority, loop, order;
    float gain;
    float x, y, z;
    int   layer;             /* v0.4: capa de musica (-1 = sin capa) */
    float effGain, effPan;
    int   effLowpassQ8;      /* v0.4: decision de low-pass (dato) */
} RLA_Voice;

typedef struct {
    RLA_Bus  bus[RLA_MAX_BUSES];
    int      bus_parent[RLA_MAX_BUSES];
    RLA_Voice voice[RLA_MAX_VOICES];
    int   maxVoices, orderCounter;
    float lx, ly, lz, lrx, lrz;
    int   dim;
    float maxDist, minGain;
    int   rollModel;
    int   quantLevels;
    int   duckFrom, duckTo, duckActive;
    float duckAmount, duckAttack, duckRelease, duckCurrent;
    const char *const *tracks;
    int   trackN, trackI;
    /* v0.4: musica dinamica por capas + low-pass por distancia */
    int   layers, distFilter;
    float layerW[RLA_MAX_LAYERS], layerTarget[RLA_MAX_LAYERS];
} RLA_State;

static RLA_State S;

void RLA_Init(int maxVoices)
{
    memset(&S, 0, sizeof S);
    S.maxVoices = (maxVoices > 0 && maxVoices <= RLA_MAX_VOICES) ? maxVoices : RLA_MAX_VOICES;
    for (int i = 0; i < RLA_MAX_BUSES; i++) S.bus[i].volume = 1.0f;
    S.bus_parent[0] = -1;                      // MASTER siempre cima
    for (int i = 1; i < RLA_MAX_BUSES; i++) S.bus_parent[i] = 0;
    S.lrx = 1.0f;                              // "derecha" por defecto: +X
    S.maxDist = 40.0f;
    S.rollModel = RLA_ROLL_LINEAR;
    S.minGain = 0.0f;
    S.trackI = -1;
    S.layers = 0;
    S.distFilter = 0;
}

void RLA_Shutdown(void) { memset(&S, 0, sizeof S); S.trackI = -1; }

void RLA_SetBusVolume(int bus, float v)
{
    if (bus < 0 || bus >= RLA_MAX_BUSES) return;
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    S.bus[bus].volume = v;
}

float RLA_GetBusVolume(int bus)
{
    return (bus >= 0 && bus < RLA_MAX_BUSES) ? S.bus[bus].volume : 0.0f;
}

void RLA_BusMute(int bus, int m)
{
    if (bus >= 0 && bus < RLA_MAX_BUSES) S.bus[bus].mute = m ? 1 : 0;
}

void RLA_SetBusRoute(int bus, int parent)
{
    if (bus <= 0 || bus >= RLA_MAX_BUSES) return;  // MASTER sin padre, siempre cima
    if (parent >= RLA_MAX_BUSES) return;
    if (parent == bus) return;
    if (parent >= 0) {
        int b = parent, hops = 0;
        while (b >= 0 && hops < RLA_MAX_BUSES) {
            if (b == bus) return;                  // cerraria un ciclo: rechazo
            b = S.bus_parent[b];
            hops++;
        }
    }
    S.bus_parent[bus] = parent;
}

int RLA_GetBusRoute(int bus)
{
    return (bus >= 0 && bus < RLA_MAX_BUSES) ? S.bus_parent[bus] : -1;
}

// gain efectivo de un bus: producto por toda su ruta hacia la cima;
// un mute en CUALQUIER eslabon silencia (volumen por grupo, FMOD/Wwise).
static float rla_bus_gain(int bus)
{
    float g = 1.0f;
    int b = bus, hops = 0;
    while (b >= 0 && b < RLA_MAX_BUSES && hops < RLA_MAX_BUSES) {
        if (S.bus[b].mute) return 0.0f;
        g *= S.bus[b].volume;
        b = S.bus_parent[b];
        hops++;
    }
    return g;
}

void RLA_SetListener(float x, float y, float z, int dim)
{
    S.lx = x; S.ly = y; S.lz = z;
    S.dim = (dim == RLA_DIM_3D) ? RLA_DIM_3D : RLA_DIM_2D;
}

void RLA_SetListenerRight(float rx, float rz)
{
    float len = rx * rx + rz * rz;
    if (len > 1e-12f) { S.lrx = rx / len; S.lrz = rz / len; } // normalizado
    else { S.lrx = 1.0f; S.lrz = 0.0f; }
}

void RLA_SetSpatial(float maxDist, int model, float minGain)
{
    S.maxDist = maxDist > 0.0f ? maxDist : 40.0f;
    S.rollModel = (model == RLA_ROLL_LINEAR_CLAMPED) ? RLA_ROLL_LINEAR_CLAMPED : RLA_ROLL_LINEAR;
    if (minGain < 0.0f) minGain = 0.0f;
    if (minGain > 1.0f) minGain = 1.0f;
    S.minGain = minGain;
}

void RLA_SetQuantize(int levels) { S.quantLevels = levels > 1 ? levels : 0; }

static int rla_find_voice(int priority)
{
    for (int i = 0; i < S.maxVoices; i++)
        if (!S.voice[i].alive) return i;
    // presupuesto lleno: robo por prioridad (epoca: trackers/Quake).
    // roba la voz con MENOR prioridad; empate: la mas vieja.
    int victim = -1;
    for (int i = 0; i < S.maxVoices; i++) {
        RLA_Voice *v = &S.voice[i];
        if (victim < 0 || v->priority < S.voice[victim].priority ||
            (v->priority == S.voice[victim].priority && v->order < S.voice[victim].order))
            victim = i;
    }
    if (victim >= 0 && priority >= S.voice[victim].priority) return victim;
    return -1;                                   // el nuevo no merece la ranura
}

static int rla_start(int bus, int priority, int loop, float gain, float x, float y, float z, int spatial)
{
    if (bus < 0 || bus >= RLA_MAX_BUSES) return -1;
    int i = rla_find_voice(priority);
    if (i < 0) return -1;
    RLA_Voice *v = &S.voice[i];
    v->alive = 1;
    v->bus = bus;
    v->priority = priority;
    v->loop = loop ? 1 : 0;
    v->gain = gain;
    v->x = x; v->y = y; v->z = z;
    v->order = S.orderCounter++;
    v->layer = -1;
    v->effGain = spatial ? 0.0f : gain;          // sin tick todavia: 2D plano ya vale
    v->effPan = 0.0f;
    v->effLowpassQ8 = 255;
    (void)spatial;
    return i;
}

int RLA_Play(int bus, int priority, int loop, float gain)
{
    return rla_start(bus, priority, loop, gain, 0.0f, 0.0f, 0.0f, 0);
}

int RLA_PlayAt(int bus, int priority, int loop, float gain, float x, float y, float z)
{
    return rla_start(bus, priority, loop, gain, x, y, z, 1);
}

int RLA_PlayLayer(int bus, int layer, int priority, int loop, float gain)
{
    int i = rla_start(bus, priority, loop, gain, 0.0f, 0.0f, 0.0f, 0);
    if (i < 0) return -1;
    if (layer >= 0 && layer < S.layers) S.voice[i].layer = layer;
    return i;
}

void RLA_Stop(int voice)
{
    if (voice >= 0 && voice < S.maxVoices) S.voice[voice].alive = 0;
}

void RLA_StopBus(int bus)
{
    if (bus < 0 || bus >= RLA_MAX_BUSES) return;
    for (int i = 0; i < S.maxVoices; i++)
        if (S.voice[i].alive && S.voice[i].bus == bus) S.voice[i].alive = 0;
}

int RLA_VoiceAlive(int voice)
{
    return (voice >= 0 && voice < S.maxVoices) ? S.voice[voice].alive : 0;
}

void RLA_SetVoiceGain(int voice, float g)
{
    if (voice >= 0 && voice < S.maxVoices) S.voice[voice].gain = g;
}

void RLA_SetVoicePos(int voice, float x, float y, float z)
{
    if (voice >= 0 && voice < S.maxVoices) { S.voice[voice].x = x; S.voice[voice].y = y; S.voice[voice].z = z; }
}

/* ---- v0.4 (pase F0): musica dinamica por capas ------------------------ */

void RLA_SetLayers(int n)
{
    if (n < 0) n = 0;
    if (n > RLA_MAX_LAYERS) n = RLA_MAX_LAYERS;
    S.layers = n;
    for (int i = 0; i < RLA_MAX_LAYERS; i++) {
        S.layerW[i] = 0.0f;
        S.layerTarget[i] = 0.0f;
    }
}

int RLA_Layers(void) { return S.layers; }

void RLA_SetLayerWeight(int layer, float w)
{
    if (layer < 0 || layer >= S.layers) return;
    if (w < 0.0f) w = 0.0f;
    if (w > 1.0f) w = 1.0f;
    S.layerTarget[layer] = w;
}

float RLA_LayerWeight(int layer)
{
    return (layer >= 0 && layer < S.layers) ? S.layerW[layer] : 0.0f;
}

void RLA_SetDistanceFilter(int on) { S.distFilter = on ? 1 : 0; }

void RLA_Duck(int fromBus, int toBus, float amount, float attackS, float releaseS)
{
    S.duckFrom = fromBus;
    S.duckTo = toBus;
    if (amount < 0.0f) amount = 0.0f;
    if (amount > 1.0f) amount = 1.0f;
    S.duckAmount = amount;
    S.duckAttack = attackS > 0.0f ? attackS : 0.001f;
    S.duckRelease = releaseS > 0.0f ? releaseS : 0.001f;
    S.duckActive = 1;
}

void RLA_Tick(float dt)
{
    if (dt < 0.0f) dt = 0.0f;
    // ducking: acerca el nivel actual al objetivo (ataque/liberacion por dt)
    if (S.duckActive) {
        int speaking = 0;
        for (int i = 0; i < S.maxVoices; i++)
            if (S.voice[i].alive && S.voice[i].bus == S.duckFrom) { speaking = 1; break; }
        float target = speaking ? S.duckAmount : 0.0f;
        // attackS/releaseS = tiempo en recorrer el tramo completo (0 <-> amount)
        float speed = (target > S.duckCurrent)
            ? S.duckAmount / S.duckAttack
            : S.duckAmount / S.duckRelease;
        float step = speed * dt;
        if (S.duckCurrent < target) { S.duckCurrent += step; if (S.duckCurrent > target) S.duckCurrent = target; }
        else { S.duckCurrent -= step; if (S.duckCurrent < target) S.duckCurrent = target; }
    }

    // v0.4: fade de capas de musica (ritmo fijo, clamp en el objetivo)
    for (int l = 0; l < S.layers; l++) {
        float step = 1.0f * dt;                  // RLA_FADE_RATE = 1.0/s
        float w = S.layerW[l], t = S.layerTarget[l];
        if (w < t) { w += step; if (w > t) w = t; }
        else if (w > t) { w -= step; if (w < t) w = t; }
        S.layerW[l] = w;
    }

    for (int i = 0; i < S.maxVoices; i++) {
        RLA_Voice *v = &S.voice[i];
        if (!v->alive) continue;
        float gain = v->gain;

        // capa bus (FMOD/Wwise): grafo de rutas — volumen y mute por la
        // cadena completa hacia la cima (volumen por grupo)
        gain *= rla_bus_gain(v->bus);

        // v0.4: capa de musica (orden del contrato: bus → capa)
        if (v->layer >= 0 && v->layer < S.layers)
            gain *= S.layerW[v->layer];

        // capa ducking
        if (S.duckActive && v->bus == S.duckTo)
            gain *= (1.0f - S.duckCurrent);

        // capa espacial (epoca: falloff lineal y pan por lateral)
        float dx = v->x - S.lx, dy = v->y - S.ly, dz = v->z - S.lz;
        float d, pan = 0.0f;
        if (S.dim == RLA_DIM_2D) {
            d = dx < 0.0f ? -dx : dx;            // el plano 2D: solo el eje x
            pan = dx / S.maxDist;
            if (pan < -1.0f) pan = -1.0f;
            if (pan > 1.0f) pan = 1.0f;
        } else {
            d = sqrtf(dx * dx + dy * dy + dz * dz);
            float lat = dx * S.lrx + dz * S.lrz; // lateral respecto al "derecha"
            pan = lat / S.maxDist;
            if (pan < -1.0f) pan = -1.0f;
            if (pan > 1.0f) pan = 1.0f;
        }
        // falloff: dentro del rango g=1-d/max con suelo minGain; fuera:
        // LINEAR silencia, CLAMPED mantiene el suelo audible (OpenAL/epoca)
        float g = (d >= S.maxDist)
            ? ((S.rollModel == RLA_ROLL_LINEAR_CLAMPED) ? S.minGain : 0.0f)
            : (1.0f - d / S.maxDist < S.minGain ? S.minGain : 1.0f - d / S.maxDist);
        gain *= g;
        if (gain < 0.0f) gain = 0.0f;
        if (gain > 1.0f) gain = 1.0f;
        if (S.quantLevels > 1) {                 // estetica PSG de epoca (opcional)
            float q = (float)(S.quantLevels - 1);
            gain = (float)((int)(gain * q + 0.5f)) / q;
        }
        v->effGain = gain;
        v->effPan = pan;

        // v0.4: decision de low-pass por distancia (DATO para el backend)
        if (S.distFilter) {
            float lp = g * 255.0f;               // g = falloff espacial
            if (lp < 0.0f) lp = 0.0f;
            if (lp > 255.0f) lp = 255.0f;
            v->effLowpassQ8 = (int)lp;           // truncado: 127 en media dist
        } else {
            v->effLowpassQ8 = 255;
        }
    }
}

int RLA_GetEffective(int voice, RLA_Eff *out)
{
    if (voice < 0 || voice >= S.maxVoices || !out || !S.voice[voice].alive) return 0;
    out->gain = S.voice[voice].effGain;
    out->pan = S.voice[voice].effPan;
    out->lowpass_q8 = S.voice[voice].effLowpassQ8;
    return 1;
}

void RLA_SetPlaylist(const char *const *names, int n)
{
    S.tracks = names;
    S.trackN = n;
    S.trackI = n > 0 ? 0 : -1;
}

int RLA_NextTrack(void)
{
    if (S.trackN <= 0) return -1;
    S.trackI = (S.trackI + 1) % S.trackN;
    return S.trackI;
}

int RLA_CurrentTrack(void) { return S.trackI; }

#endif // RLA_DISABLED
