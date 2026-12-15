// rla_raylib.h — capa fina de Audio: APLICA al backend raylib/miniaudio lo
// que el nucleo DECIDE (rla.h). El nucleo nunca toca el device; esta capa
// nunca decide: es SOLO APLICACION de los efectivos por voz.
//
// Registro de instancias: el consumidor crea el sonido y lo registra en una
// voz del nucleo; cada frame, rla_Apply(v) pone volumen/pan donde el nucleo
// dijo. Voz rechazada por el nucleo (-1) = no registrar nada (silencio
// honesto del presupuesto).
//
// Musica: raylib Music con playlist del nucleo — rla_MusicTick avanza la
// rotacion al terminar el tema y aplica bus+duck.

#ifndef RLA_RAYLIB_H
#define RLA_RAYLIB_H

#include "raylib.h"
#include "rla.h"
#include <string.h>

#define RLA_INST_MAX 32

typedef struct {
    Sound  snd[RLA_INST_MAX];    // copia del consumidor (Sound es un handle)
    Music  mus;                  // musica actual (una a la vez, playlist)
    int    musVoice;             // voz del nucleo asociada a la musica
    int    musLoaded;
} RLAB;

static RLAB RLAB_S;

static inline void RLAB_Reset(void)
{
    memset(&RLAB_S, 0, sizeof RLAB_S);
    RLAB_S.musVoice = -1;
}

// registra el Sound del consumidor en la voz que devolvio RLA_Play/PlayAt
static inline void RLAB_Bind(int voice, Sound snd)
{
    if (voice < 0 || voice >= RLA_INST_MAX) return;
    RLAB_S.snd[voice] = snd;
}

// aplica el efectivo del nucleo a la instancia de la voz (llamar tras RLA_Tick)
static inline void RLAB_Apply(int voice)
{
    if (voice < 0 || voice >= RLA_INST_MAX) return;
    RLA_Eff e;
    if (!RLA_GetEffective(voice, &e)) return;
    if (!IsSoundValid(RLAB_S.snd[voice])) return;
    SetSoundVolume(RLAB_S.snd[voice], e.gain);
    SetSoundPan(RLAB_S.snd[voice], (e.pan + 1.0f) * 0.5f); // raylib: 0..1
}

// reproduce un Sound ya registrado: arranca y aplica el efectivo del frame
static inline void RLAB_Play(int voice)
{
    if (voice < 0 || voice >= RLA_INST_MAX) return;
    if (!IsSoundValid(RLAB_S.snd[voice])) return;
    PlaySound(RLAB_S.snd[voice]);
    RLAB_Apply(voice);
}

// --- musica con playlist del nucleo ---------------------------------------

// hook de rotacion: el nucleo avanza el indice (RLA_NextTrack) y aqui el
// CONSUMIDOR resuelve nombre->archivo y llama a RLAB_MusicSet con el nuevo
static void (*RLAB_OnTrackChanged)(int trackIndex) = 0;

static inline void RLAB_SetTrackHook(void (*fn)(int trackIndex))
{
    RLAB_OnTrackChanged = fn;
}

// el consumidor carga el archivo y entrega el Music: la voz nace en el bus
// MUSIC y el ducking del nucleo la gobierna desde ya
static inline void RLAB_MusicSet(Music m)
{
    if (RLAB_S.musLoaded) { StopMusicStream(RLAB_S.mus); UnloadMusicStream(RLAB_S.mus); }
    RLAB_S.mus = m;
    RLAB_S.musLoaded = IsMusicValid(m);
    RLAB_S.musVoice = RLA_Play(RLA_BUS_MUSIC, 1, 0, 1.0f);
    if (RLAB_S.musLoaded) PlayMusicStream(RLAB_S.mus);
}

// por frame: avanza el stream, aplica bus+duck del nucleo, y rota al terminar
static inline void RLAB_MusicTick(void)
{
    if (!RLAB_S.musLoaded) return;
    UpdateMusicStream(RLAB_S.mus);
    if (RLAB_S.musVoice >= 0) {
        RLA_Eff e;
        if (RLA_GetEffective(RLAB_S.musVoice, &e)) {
            SetMusicVolume(RLAB_S.mus, e.gain);
            SetMusicPan(RLAB_S.mus, (e.pan + 1.0f) * 0.5f);
        }
    }
    if (GetMusicTimePlayed(RLAB_S.mus) >= GetMusicTimeLength(RLAB_S.mus) - 0.05f) {
        if (RLA_NextTrack() < 0) { RLAB_Reset(); return; }
        if (RLAB_OnTrackChanged) RLAB_OnTrackChanged(RLA_CurrentTrack());
    }
}

#endif // RLA_RAYLIB_H
