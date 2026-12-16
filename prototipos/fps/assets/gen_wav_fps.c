/* gen_wav_fps.c — generador de sonidos del prototipo FPS (sin deps).
 * Igual que el gen_wav del pong: C99 puro, escribe WAV PCM 16-bit mono
 * 22050 Hz en assets/. Determinista, sin random: solo osciladores.
 * Sonidos: disparo (rifle), disparo escopeta, impacto, muerte, plantar
 * bomba, tick de bomba, explosión, respawn, paso (correr). */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SR 22050
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static void wav_write(const char* path, const int16_t* samples, int n) {
    FILE* f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "no se pudo abrir %s\n", path);
        return;
    }
    uint32_t dataSize = (uint32_t)n * 2;
    uint32_t chunkSize = 36 + dataSize;
    uint32_t fmtSize = 16, fmt = 1, sr = SR, br = SR * 2;
    uint16_t ch = 1, bits = 16;
    fwrite("RIFF", 1, 4, f);
    fwrite(&chunkSize, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f);
    fwrite(&fmtSize, 4, 1, f);
    fwrite(&fmt, 2, 1, f);
    fwrite(&ch, 2, 1, f);
    fwrite(&sr, 4, 1, f);
    fwrite(&br, 4, 1, f);
    fwrite(&ch, 2, 1, f);
    fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f);
    fwrite(&dataSize, 4, 1, f);
    fwrite(samples, 2, (size_t)n, f);
    fclose(f);
}

/* ruido blanco con envolvente exponencial + filtro paso bajo simple */
static int gen_noise(int16_t* out, int maxN, float dur, float decay,
                     float lowpass) {
    int n = (int)(dur * SR);
    if (n > maxN) n = maxN;
    uint32_t rng = 12345;
    float last = 0.0f;
    for (int i = 0; i < n; i++) {
        rng = rng * 1664525u + 1013904223u;
        float white = ((float)(rng >> 8) / 8388607.0f) - 1.0f;
        last = last * lowpass + white * (1.0f - lowpass);
        float env = expf(-(float)i / SR * decay);
        float v = last * env * 0.9f;
        out[i] = (int16_t)(v * 32000.0f);
    }
    return n;
}

/* seno con barrido descendente (bips de bomba, explosión grave) */
static int gen_sweep(int16_t* out, int maxN, float dur, float f0, float f1,
                     float decay) {
    int n = (int)(dur * SR);
    if (n > maxN) n = maxN;
    float phase = 0.0f;
    for (int i = 0; i < n; i++) {
        float t = (float)i / SR;
        float f = f0 + (f1 - f0) * (t / dur);
        phase += 2.0f * (float)M_PI * f / SR;
        float env = expf(-t * decay);
        out[i] = (int16_t)(sinf(phase) * env * 28000.0f);
    }
    return n;
}

/* dos tonos: golpe seco (impacto) */
static int gen_thud(int16_t* out, int maxN, float dur, float f) {
    int n = (int)(dur * SR);
    if (n > maxN) n = maxN;
    float phase = 0.0f;
    for (int i = 0; i < n; i++) {
        float t = (float)i / SR;
        phase += 2.0f * (float)M_PI * f * (1.0f - t * 0.5f) / SR;
        float env = expf(-t * 30.0f);
        float v = sinf(phase) * env * 0.6f;
        uint32_t r = (uint32_t)(i * 2654435761u);
        float noise = ((float)(r >> 24) / 127.5f) - 1.0f;
        v += noise * env * 0.4f;
        out[i] = (int16_t)(v * 30000.0f);
    }
    return n;
}

int main(void) {
    static int16_t buf[SR * 3];
    struct { const char* name; int n; } made[16];
    int madeN = 0;

    made[madeN].name = "disparo_rifle.wav";
    made[madeN++].n = gen_noise(buf, SR * 3, 0.22f, 26.0f, 0.55f);
    wav_write("assets/disparo_rifle.wav", buf, made[madeN - 1].n);

    made[madeN].name = "disparo_escopeta.wav";
    made[madeN++].n = gen_noise(buf, SR * 3, 0.34f, 17.0f, 0.35f);
    wav_write("assets/disparo_escopeta.wav", buf, made[madeN - 1].n);

    made[madeN].name = "impacto.wav";
    made[madeN++].n = gen_thud(buf, SR * 3, 0.12f, 220.0f);
    wav_write("assets/impacto.wav", buf, made[madeN - 1].n);

    made[madeN].name = "muerte.wav";
    made[madeN++].n = gen_sweep(buf, SR * 3, 0.5f, 420.0f, 90.0f, 6.0f);
    wav_write("assets/muerte.wav", buf, made[madeN - 1].n);

    made[madeN].name = "plantar.wav";
    made[madeN++].n = gen_sweep(buf, SR * 3, 0.3f, 660.0f, 880.0f, 5.0f);
    wav_write("assets/plantar.wav", buf, made[madeN - 1].n);

    made[madeN].name = "bomba_tick.wav";
    made[madeN++].n = gen_thud(buf, SR * 3, 0.08f, 1100.0f);
    wav_write("assets/bomba_tick.wav", buf, made[madeN - 1].n);

    made[madeN].name = "explosion.wav";
    made[madeN++].n = gen_noise(buf, SR * 3, 0.9f, 5.5f, 0.25f);
    wav_write("assets/explosion.wav", buf, made[madeN - 1].n);

    made[madeN].name = "respawn.wav";
    made[madeN++].n = gen_sweep(buf, SR * 3, 0.25f, 330.0f, 660.0f, 8.0f);
    wav_write("assets/respawn.wav", buf, made[madeN - 1].n);

    made[madeN].name = "paso.wav";
    made[madeN++].n = gen_thud(buf, SR * 3, 0.06f, 160.0f);
    wav_write("assets/paso.wav", buf, made[madeN - 1].n);

    for (int i = 0; i < madeN; i++)
        printf("%s (%d muestras)\n", made[i].name, made[i].n);
    return 0;
}
