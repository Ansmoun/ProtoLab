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

static void wav_escribir(const char* ruta, const int16_t* m, uint32_t n)
{
    FILE* f = fopen(ruta, "wb");
    if (!f) { perror(ruta); exit(1); }
    uint32_t tamDatos = n * 2;
    uint8_t cab[44] = {
        'R','I','F','F', 0,0,0,0, 'W','A','V','E',
        'f','m','t',' ', 16,0,0,0, 1,0, 1,0,
        (uint8_t)(SR&255),(uint8_t)(SR>>8),(uint8_t)(SR>>16),(uint8_t)(SR>>24),
        (uint8_t)(SR*2&255),(uint8_t)(SR*2>>8),(uint8_t)(SR*2>>16),(uint8_t)(SR*2>>24),
        2,0, 16,0,
        'd','a','t','a', (uint8_t)(tamDatos&255),(uint8_t)(tamDatos>>8),
        (uint8_t)(tamDatos>>16),(uint8_t)(tamDatos>>24)
    };
    uint32_t tamArchivo = 36 + tamDatos;
    cab[4] = tamArchivo & 255; cab[5] = (tamArchivo >> 8) & 255;
    cab[6] = (tamArchivo >> 16) & 255; cab[7] = (tamArchivo >> 24) & 255;
    fwrite(cab, 1, 44, f);
    fwrite(m, 2, n, f);
    fclose(f);
}

typedef enum { ONDA_CUAD, ONDA_SIN } Onda;

/* barra de tono: f0 -> f1 (barrido lineal), envolvente exp, duty opcional */
static void tono(int16_t* m, uint32_t n, Onda o, float f0, float f1,
                 float vol, float decay)
{
    float fase = 0.0f;
    for (uint32_t i = 0; i < n; i++) {
        float t = (float)i / (float)SR;
        float f = f0 + (f1 - f0) * ((float)i / (float)n);
        fase += f / (float)SR;
        if (fase > 1.0f) fase -= 1.0f;
        float s = (o == ONDA_CUAD) ? (fase < 0.5f ? 1.0f : -1.0f)
                                   : sinf(2.0f * (float)M_PI * fase);
        float env = expf(-decay * t) * vol;
        m[i] = (int16_t)(s * env * 32000.0f);
    }
}

int main(void)
{
    int16_t* m = malloc(sizeof(int16_t) * SR * 2);
    if (!m) return 1;

    tono(m, SR / 10, ONDA_CUAD, 420, 640, 0.9f, 22.0f);
    wav_escribir("assets/pala.wav", m, SR / 10);

    tono(m, SR / 14, ONDA_CUAD, 200, 200, 0.55f, 30.0f);
    wav_escribir("assets/muro.wav", m, SR / 14);

    /* punto: barrido descendente largo, senoidal */
    tono(m, SR / 2, ONDA_SIN, 520, 130, 0.85f, 5.5f);
    wav_escribir("assets/punto.wav", m, SR / 2);

    /* powerup: senoidal ascendente rapida */
    tono(m, SR / 4, ONDA_SIN, 330, 990, 0.8f, 9.0f);
    wav_escribir("assets/powerup.wav", m, SR / 4);

    /* victoria: dos barridos ascendentes */
    tono(m, SR * 3 / 5, ONDA_SIN, 260, 1040, 0.85f, 2.6f);
    wav_escribir("assets/victoria.wav", m, SR * 3 / 5);

    /* obstaculo: golpe metalico grave (aparece un pilar en el campo) */
    tono(m, SR / 5, ONDA_CUAD, 150, 88, 0.9f, 14.0f);
    wav_escribir("assets/obstaculo.wav", m, SR / 5);

    /* portal: barrido ascendente-cortante (la bola entra y sale) */
    tono(m, SR / 5, ONDA_SIN, 220, 1400, 0.8f, 11.0f);
    wav_escribir("assets/portal.wav", m, SR / 5);

    /* musica (feedback 5): loop de 8 pasos, arpegio menor + bajo pulsante.
     * ~7.3 s a 22050 Hz; el núcleo la dispara en RLA_BUS_MUSIC con loop. */
    {
        enum { PASOS = 8, SP = SR / 4 };   /* 0.25 s por paso (120 bpm) */
        static const float notas[PASOS] = {
            220.0f, 261.63f, 329.63f, 261.63f,
            174.61f, 220.0f, 261.63f, 196.0f
        };
        uint32_t n = PASOS * SP;
        int16_t* mus = malloc(sizeof(int16_t) * n);
        if (!mus) return 1;
        for (uint32_t i = 0; i < n; i++) {
            uint32_t paso = i / SP;
            float tp = (float)(i % SP) / (float)SR;
            float f = notas[paso];
            /* arpegio: senoidal con quintilla una octava arriba al final */
            float ar = sinf(2.0f * M_PI * f * tp) +
                       0.35f * sinf(2.0f * M_PI * f * 2.0f * tp);
            float envA = expf(-6.5f * tp);
            /* bajo: la fundamental dos octavas abajo, pulsante */
            float bajo = (paso % 2 == 0 ? 1.0f : 0.55f) *
                         sinf(2.0f * M_PI * f * 0.25f * tp) * expf(-3.0f * tp);
            float s = (ar * envA * 0.55f + bajo * 0.75f) * 0.42f;
            if (s > 1.0f) s = 1.0f;
            if (s < -1.0f) s = -1.0f;
            mus[i] = (int16_t)(s * 32000.0f);
        }
        wav_escribir("assets/musica.wav", mus, n);
        free(mus);
    }

    free(m);
    printf("assets: pala muro punto powerup victoria obstaculo portal musica (22050 Hz PCM16)\n");
    return 0;
}
