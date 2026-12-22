#include "rla_synth.h"

#include <math.h>
#include <string.h>

static int rla_synth_begin(RLA_SynthClip *clip, float durS) {
    if (!clip || !isfinite(durS) || durS <= 0.0f) return -1;
    uint32_t n = (uint32_t)(durS * (float)RLA_SYNTH_SAMPLE_RATE);
    if (n == 0u) return -1;
    if (n > RLA_SYNTH_MAX_SAMPLES) n = RLA_SYNTH_MAX_SAMPLES;
    clip->sampleRate = RLA_SYNTH_SAMPLE_RATE;
    clip->count = n;
    return 0;
}

static float rla_synth_gain(float gain) {
    if (!isfinite(gain) || gain < 0.0f) return 0.0f;
    return gain > 1.0f ? 1.0f : gain;
}

static float rla_synth_osc(float phase, RLA_SynthWave wave) {
    phase -= floorf(phase);
    switch (wave) {
    case RLA_SYNTH_SQUARE: return phase < 0.5f ? 1.0f : -1.0f;
    case RLA_SYNTH_SAW: return 2.0f * phase - 1.0f;
    case RLA_SYNTH_TRIANGLE: return 4.0f * fabsf(phase - 0.5f) - 1.0f;
    case RLA_SYNTH_SINE:
    default: return sinf(phase * 6.28318530717958647692f);
    }
}

static int16_t rla_synth_sample(float x) {
    if (x > 1.0f) x = 1.0f;
    if (x < -1.0f) x = -1.0f;
    return (int16_t)(x * 32767.0f);
}

int RLA_SynthSweep(RLA_SynthClip *clip, float durS, float f0, float f1,
                   RLA_SynthWave wave, float gain) {
    if (!isfinite(f0) || !isfinite(f1) || f0 < 0.0f || f1 < 0.0f ||
        wave < RLA_SYNTH_SINE || wave > RLA_SYNTH_TRIANGLE)
        return -1;
    if (rla_synth_begin(clip, durS) != 0) return -1;
    gain = rla_synth_gain(gain);
    float phase = 0.0f;
    for (uint32_t i = 0; i < clip->count; i++) {
        float t = (float)i / (float)clip->count;
        float freq = f0 + (f1 - f0) * t;
        phase += freq / (float)clip->sampleRate;
        float attack = t * 25.0f;
        if (attack > 1.0f) attack = 1.0f;
        float env = attack * powf(1.0f - t, 1.5f);
        clip->pcm[i] = rla_synth_sample(rla_synth_osc(phase, wave) * env * gain);
    }
    return 0;
}

int RLA_SynthNoise(RLA_SynthClip *clip, float durS, float gain, uint32_t seed) {
    if (rla_synth_begin(clip, durS) != 0) return -1;
    gain = rla_synth_gain(gain);
    uint32_t s = seed;
    for (uint32_t i = 0; i < clip->count; i++) {
        float t = (float)i / (float)clip->count;
        s = s * 1664525u + 1013904223u;
        float noise = (float)(s >> 16) / 32768.0f - 1.0f;
        float env = (1.0f - t) * (1.0f - t);
        clip->pcm[i] = rla_synth_sample(noise * env * gain);
    }
    return 0;
}

int RLA_SynthChime(RLA_SynthClip *clip, float durS, float freq, float gain) {
    if (!isfinite(freq) || freq < 0.0f) return -1;
    if (rla_synth_begin(clip, durS) != 0) return -1;
    gain = rla_synth_gain(gain);
    for (uint32_t i = 0; i < clip->count; i++) {
        float t = (float)i / (float)clip->sampleRate;
        float env = powf(1.0f - (float)i / (float)clip->count, 1.8f);
        float x = sinf(t * freq * 6.28318530717958647692f) * 0.65f +
                  sinf(t * freq * 1.5f * 6.28318530717958647692f) * 0.35f;
        clip->pcm[i] = rla_synth_sample(x * env * gain);
    }
    return 0;
}

static void rla_synth_put16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void rla_synth_put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

int RLA_SynthWav(const RLA_SynthClip *clip, uint8_t *out, uint32_t cap) {
    if (!clip || !out || clip->count == 0u || clip->count > RLA_SYNTH_MAX_SAMPLES ||
        clip->sampleRate == 0u)
        return -1;
    uint32_t dataBytes = clip->count * 2u;
    uint32_t total = 44u + dataBytes;
    if (cap < total) return -1;
    memcpy(out, "RIFF", 4);
    rla_synth_put32(out + 4, 36u + dataBytes);
    memcpy(out + 8, "WAVE", 4);
    memcpy(out + 12, "fmt ", 4);
    rla_synth_put32(out + 16, 16u);
    rla_synth_put16(out + 20, 1u);
    rla_synth_put16(out + 22, 1u);
    rla_synth_put32(out + 24, clip->sampleRate);
    rla_synth_put32(out + 28, clip->sampleRate * 2u);
    rla_synth_put16(out + 32, 2u);
    rla_synth_put16(out + 34, 16u);
    memcpy(out + 36, "data", 4);
    rla_synth_put32(out + 40, dataBytes);
    for (uint32_t i = 0; i < clip->count; i++)
        rla_synth_put16(out + 44 + i * 2u, (uint16_t)clip->pcm[i]);
    return (int)total;
}

void RLA_SfxLimiterReset(RLA_SfxLimiter *lim) {
    if (!lim) return;
    lim->hitCooldown = 0.0f;
    lim->dieCooldown = 0.0f;
    lim->xpCooldown = 0.0f;
}

void RLA_SfxTick(RLA_SfxLimiter *lim, float dt) {
    if (!lim) return;
    if (!isfinite(dt) || dt < 0.0f) dt = 0.0f;
    lim->hitCooldown = lim->hitCooldown > dt ? lim->hitCooldown - dt : 0.0f;
    lim->dieCooldown = lim->dieCooldown > dt ? lim->dieCooldown - dt : 0.0f;
    lim->xpCooldown = lim->xpCooldown > dt ? lim->xpCooldown - dt : 0.0f;
}

int RLA_SfxAllow(RLA_SfxLimiter *lim, int kind) {
    if (!lim) return 0;
    float *cd;
    float next;
    switch (kind) {
    case RLA_SFX_HIT: cd = &lim->hitCooldown; next = 0.045f; break;
    case RLA_SFX_DIE: cd = &lim->dieCooldown; next = 0.050f; break;
    case RLA_SFX_XP: cd = &lim->xpCooldown; next = 0.035f; break;
    default: return 0;
    }
    if (*cd > 0.0f) return 0;
    *cd = next;
    return 1;
}
