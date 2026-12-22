/* gen_wav — genera los beeps del Pong (WAV PCM16 mono 22050 Hz).
 * Sintesis minima de la era: onda cuadrada/senoidal + envolvente exponencial.
 * Feedback 5: incluye la MUSICA — loop de arpegio neon (2 compases) con
 * bajo, generado con la misma sintesis (sin dependencias).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static const uint32_t SR = 22050;

static void wav_write(const char* path, const int16_t* m, uint32_t n)
{
    FILE* f = fopen(path, "wb");
    if (!f) { perror(path); exit(1); }
    uint32_t data_size = n * 2;
    uint8_t cab[44] = {
        'R','I','F','F', 0,0,0,0, 'W','A','V','E',
        'f','m','t',' ', 16,0,0,0, 1,0, 1,0,
        (uint8_t)(SR&255),(uint8_t)(SR>>8),(uint8_t)(SR>>16),(uint8_t)(SR>>24),
        (uint8_t)(SR*2&255),(uint8_t)(SR*2>>8),(uint8_t)(SR*2>>16),(uint8_t)(SR*2>>24),
        2,0, 16,0,
        'd','a','t','a', (uint8_t)(data_size&255),(uint8_t)(data_size>>8),
        (uint8_t)(data_size>>16),(uint8_t)(data_size>>24)
    };
    uint32_t file_size = 36 + data_size;
    cab[4] = file_size & 255; cab[5] = (file_size >> 8) & 255;
    cab[6] = (file_size >> 16) & 255; cab[7] = (file_size >> 24) & 255;
    fwrite(cab, 1, 44, f);
    fwrite(m, 2, n, f);
    fclose(f);
}

typedef enum { WAVE_QUAD, WAVE_WITHOUT } Wave;

/* barra de tono: f0 -> f1 (barrido lineal), envolvente exp, duty opcional */
static void tono(int16_t* m, uint32_t n, Wave o, float f0, float f1,
                 float vol, float decay)
{
    float phase = 0.0f;
    for (uint32_t i = 0; i < n; i++) {
        float t = (float)i / (float)SR;
        float f = f0 + (f1 - f0) * ((float)i / (float)n);
        phase += f / (float)SR;
        if (phase > 1.0f) phase -= 1.0f;
        float s = (o == WAVE_QUAD) ? (phase < 0.5f ? 1.0f : -1.0f)
                                   : sinf(2.0f * (float)M_PI * phase);
        float env = expf(-decay * t) * vol;
        m[i] = (int16_t)(s * env * 32000.0f);
    }
}

int main(void)
{
    int16_t* m = malloc(sizeof(int16_t) * SR * 2);
    if (!m) return 1;

    tono(m, SR / 10, WAVE_QUAD, 420, 640, 0.9f, 22.0f);
    wav_write("assets/pala.wav", m, SR / 10);

    tono(m, SR / 14, WAVE_QUAD, 200, 200, 0.55f, 30.0f);
    wav_write("assets/muro.wav", m, SR / 14);

    /* punto: barrido descendente largo, senoidal */
    tono(m, SR / 2, WAVE_WITHOUT, 520, 130, 0.85f, 5.5f);
    wav_write("assets/punto.wav", m, SR / 2);

    /* powerup: senoidal ascendente rapida */
    tono(m, SR / 4, WAVE_WITHOUT, 330, 990, 0.8f, 9.0f);
    wav_write("assets/powerup.wav", m, SR / 4);

    /* victoria: dos barridos ascendentes */
    tono(m, SR * 3 / 5, WAVE_WITHOUT, 260, 1040, 0.85f, 2.6f);
    wav_write("assets/victoria.wav", m, SR * 3 / 5);

    /* obstaculo: golpe metalico grave (aparece un pilar en el campo) */
    tono(m, SR / 5, WAVE_QUAD, 150, 88, 0.9f, 14.0f);
    wav_write("assets/obstaculo.wav", m, SR / 5);

    /* portal: barrido ascendente-cortante (la bola entra y sale) */
    tono(m, SR / 5, WAVE_WITHOUT, 220, 1400, 0.8f, 11.0f);
    wav_write("assets/portal.wav", m, SR / 5);

    /* musica (feedback 5): loop de 8 pasos, arpegio menor + bajo pulsante.
     * ~7.3 s a 22050 Hz; el núcleo la dispara en RLA_BUS_MUSIC con loop. */
    {
        enum { STEPS = 8, SP = SR / 4 };   /* 0.25 s por paso (120 bpm) */
        static const float notes[STEPS] = {
            220.0f, 261.63f, 329.63f, 261.63f,
            174.61f, 220.0f, 261.63f, 196.0f
        };
        uint32_t n = STEPS * SP;
        int16_t* mus = malloc(sizeof(int16_t) * n);
        if (!mus) return 1;
        for (uint32_t i = 0; i < n; i++) {
            uint32_t step = i / SP;
            float tp = (float)(i % SP) / (float)SR;
            float f = notes[step];
            /* arpegio: senoidal con quintilla una octava arriba al final */
            float ar = sinf(2.0f * M_PI * f * tp) +
                       0.35f * sinf(2.0f * M_PI * f * 2.0f * tp);
            float envA = expf(-6.5f * tp);
            /* bajo: la fundamental dos octavas abajo, pulsante */
            float low = (step % 2 == 0 ? 1.0f : 0.55f) *
                         sinf(2.0f * M_PI * f * 0.25f * tp) * expf(-3.0f * tp);
            float s = (ar * envA * 0.55f + low * 0.75f) * 0.42f;
            if (s > 1.0f) s = 1.0f;
            if (s < -1.0f) s = -1.0f;
            mus[i] = (int16_t)(s * 32000.0f);
        }
        wav_write("assets/musica.wav", mus, n);
        free(mus);
    }

    free(m);
    printf("assets: pala muro punto powerup victoria obstaculo portal musica (22050 Hz PCM16)\n");
    return 0;
}
