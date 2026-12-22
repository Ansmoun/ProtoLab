/* rla_synth.h — síntesis determinista de SFX para audio (C99, sin malloc).
 * Produce PCM16 mono a 22050 Hz en buffer del caller; la mezcla sigue en
 * rla_core.c y el backend raylib/miniaudio aplica gain/pan por API pública.
 */
#ifndef RLA_SYNTH_H
#define RLA_SYNTH_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RLA_SYNTH_MAX_SAMPLES 22050u
#define RLA_SYNTH_SAMPLE_RATE 22050u

typedef enum RLA_SynthWave {
    RLA_SYNTH_SINE = 0,
    RLA_SYNTH_SQUARE = 1,
    RLA_SYNTH_SAW = 2,
    RLA_SYNTH_TRIANGLE = 3
} RLA_SynthWave;

typedef struct RLA_SynthClip {
    uint32_t sampleRate;
    uint32_t count;
    int16_t pcm[RLA_SYNTH_MAX_SAMPLES];
} RLA_SynthClip;

int RLA_SynthSweep(RLA_SynthClip *clip, float durS, float f0, float f1,
                   RLA_SynthWave wave, float gain);
int RLA_SynthNoise(RLA_SynthClip *clip, float durS, float gain, uint32_t seed);
int RLA_SynthChime(RLA_SynthClip *clip, float durS, float freq, float gain);

/* RIFF/WAVE PCM16 little-endian. Devuelve bytes escritos o -1 si cap es
 * insuficiente o el clip es inválido; no escribe parcial en error. */
int RLA_SynthWav(const RLA_SynthClip *clip, uint8_t *out, uint32_t cap);

typedef struct RLA_SfxLimiter {
    float hitCooldown;
    float dieCooldown;
    float xpCooldown;
} RLA_SfxLimiter;

enum { RLA_SFX_HIT = 0, RLA_SFX_DIE = 1, RLA_SFX_XP = 2 };

void RLA_SfxLimiterReset(RLA_SfxLimiter *lim);
void RLA_SfxTick(RLA_SfxLimiter *lim, float dt);
int  RLA_SfxAllow(RLA_SfxLimiter *lim, int kind);

#ifdef __cplusplus
}
#endif

#endif /* RLA_SYNTH_H */
