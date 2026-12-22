#include "rla_synth.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int g_pass, g_fail;

#define CHECK(cond) do { \
    if (cond) g_pass++; \
    else { g_fail++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
} while (0)

static uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int main(void) {
    static RLA_SynthClip a, b;
    static uint8_t wav[44 + RLA_SYNTH_MAX_SAMPLES * 2];

    CHECK(RLA_SynthSweep(&a, 0.1f, 880.0f, 260.0f, RLA_SYNTH_SQUARE, 0.25f) == 0);
    CHECK(a.sampleRate == RLA_SYNTH_SAMPLE_RATE);
    CHECK(a.count == 2205u);
    CHECK(RLA_SynthSweep(&b, 0.1f, 880.0f, 260.0f, RLA_SYNTH_SQUARE, 0.25f) == 0);
    CHECK(memcmp(a.pcm, b.pcm, a.count * sizeof(int16_t)) == 0);

    CHECK(RLA_SynthNoise(&a, 0.05f, 0.4f, 123) == 0);
    CHECK(a.count == 1102u || a.count == 1103u);
    CHECK(RLA_SynthNoise(&b, 0.05f, 0.4f, 123) == 0);
    CHECK(memcmp(a.pcm, b.pcm, a.count * sizeof(int16_t)) == 0);
    CHECK(RLA_SynthNoise(&b, 0.05f, 0.4f, 124) == 0);
    CHECK(memcmp(a.pcm, b.pcm, a.count * sizeof(int16_t)) != 0);

    CHECK(RLA_SynthChime(&a, 0.08f, 660.0f, 0.3f) == 0);
    CHECK(a.count == 1764u);
    int wavBytes = RLA_SynthWav(&a, wav, sizeof wav);
    CHECK(wavBytes == (int)(44u + a.count * 2u));
    CHECK(memcmp(wav, "RIFF", 4) == 0);
    CHECK(memcmp(wav + 8, "WAVE", 4) == 0);
    CHECK(rd32(wav + 4) == (uint32_t)(36u + a.count * 2u));
    CHECK(rd32(wav + 24) == RLA_SYNTH_SAMPLE_RATE);
    CHECK(rd32(wav + 40) == a.count * 2u);
    CHECK((int16_t)(wav[44] | (wav[45] << 8)) == a.pcm[0]);
    CHECK(RLA_SynthWav(&a, wav, 10) == -1);

    RLA_SfxLimiter lim;
    RLA_SfxLimiterReset(&lim);
    CHECK(RLA_SfxAllow(&lim, RLA_SFX_HIT) == 1);
    CHECK(RLA_SfxAllow(&lim, RLA_SFX_HIT) == 0);
    CHECK(RLA_SfxAllow(&lim, RLA_SFX_DIE) == 1);
    RLA_SfxTick(&lim, 0.04f);
    CHECK(RLA_SfxAllow(&lim, RLA_SFX_HIT) == 0);
    RLA_SfxTick(&lim, 0.01f);
    CHECK(RLA_SfxAllow(&lim, RLA_SFX_HIT) == 1);
    CHECK(RLA_SfxAllow(&lim, 99) == 0);
    RLA_SfxTick(&lim, -1.0f);
    RLA_SfxTick(NULL, 1.0f);

    for (int i = 0; i < 1000; i++) {
        float dur = 0.001f + (float)(i % 50) * 0.001f;
        float f0 = (float)(i % 1000);
        float f1 = (float)((i * 7) % 1200);
        float gain = (float)(i % 100) / 100.0f;
        CHECK(RLA_SynthSweep(&a, dur, f0, f1, (RLA_SynthWave)(i % 4), gain) == 0);
        CHECK(a.count > 0u && a.count <= RLA_SYNTH_MAX_SAMPLES);
        int n = RLA_SynthWav(&a, wav, sizeof wav);
        CHECK(n == (int)(44u + a.count * 2u));
    }

    printf("audio-synth: %d checks, %d fallos\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
