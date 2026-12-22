// test_core.c — tests deterministas del nucleo de Audio (sin ventana, sin
// device): la DECISION de mezcla con numeros exactos. El dt del tick es el
// "reloj inyectado" de este modulo.

#define _POSIX_C_SOURCE 199309L

#include "../../modules/audio/src/rla.h"
#include <stdio.h>
#include <math.h>
#include <time.h>

static int g_checks = 0, g_fails = 0;
#define CHECK(cond, msg) do { g_checks++; if (!(cond)) { g_fails++; \
    printf("FALLO: %s (linea %d)\n", msg, __LINE__); } } while (0)
#define NEAR(a, b) (fabs((double)(a) - (double)(b)) < 1e-6)

static double wall_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0;
}

int main(void)
{
    RLA_Eff e;

    // --- init y capa bus -----------------------------------------------------
    RLA_Init(32);
    CHECK(NEAR(RLA_GetBusVolume(RLA_BUS_SFX), 1.0f), "volumen de bus por defecto 1.0");
    RLA_SetBusVolume(RLA_BUS_SFX, 0.5f);
    RLA_SetBusVolume(RLA_BUS_MUSIC, 1.5f);       // se acota a 1
    CHECK(NEAR(RLA_GetBusVolume(RLA_BUS_MUSIC), 1.0f), "volumen de bus acotado");

    int v = RLA_Play(RLA_BUS_SFX, 1, 0, 0.8f);   // voz 2D plana
    RLA_SetListener(0, 0, 0, RLA_DIM_2D);
    RLA_SetSpatial(40.0f, RLA_ROLL_LINEAR, 0.0f);
    RLA_Tick(0.016f);
    CHECK(RLA_GetEffective(v, &e) && NEAR(e.gain, 0.8f * 0.5f), "2D plano: gain x bus");
    CHECK(RLA_GetEffective(v, &e) && NEAR(e.pan, 0.0f), "2D en el oyente: pan 0");

    // --- falloff lineal y pan 2D --------------------------------------------
    RLA_Stop(v);
    RLA_SetBusVolume(RLA_BUS_SFX, 1.0f);
    v = RLA_PlayAt(RLA_BUS_SFX, 1, 0, 1.0f, 10.0f, 0, 0);   // d=10 de 40
    RLA_Tick(0.016f);
    CHECK(RLA_GetEffective(v, &e) && NEAR(e.gain, 0.75f), "falloff lineal a d=10/40");
    CHECK(RLA_GetEffective(v, &e) && NEAR(e.pan, 0.25f), "pan 2D = dx/maxDist");
    RLA_SetVoicePos(v, 40.0f, 0, 0);
    RLA_Tick(0.016f);
    CHECK(RLA_GetEffective(v, &e) && NEAR(e.gain, 0.0f), "LINEAR silencia en maxDist");
    RLA_SetVoicePos(v, 50.0f, 0, 0);
    RLA_Tick(0.016f);
    CHECK(RLA_GetEffective(v, &e) && NEAR(e.gain, 0.0f), "LINEAR: silencio mas alla");
    CHECK(RLA_GetEffective(v, &e) && NEAR(e.pan, 1.0f), "pan acotado a 1");

    // --- CLAMPED: suelo audible ------------------------------------------------
    RLA_SetSpatial(40.0f, RLA_ROLL_LINEAR_CLAMPED, 0.05f);
    RLA_SetVoicePos(v, 50.0f, 0, 0);
    RLA_Tick(0.016f);
    CHECK(RLA_GetEffective(v, &e) && NEAR(e.gain, 0.05f), "CLAMPED: suelo mas alla del rango");
    RLA_SetSpatial(40.0f, RLA_ROLL_LINEAR, 0.0f);

    // --- mute -----------------------------------------------------------------
    RLA_BusMute(RLA_BUS_SFX, 1);
    RLA_Tick(0.016f);
    CHECK(RLA_GetEffective(v, &e) && NEAR(e.gain, 0.0f), "mute de bus silencia");
    RLA_BusMute(RLA_BUS_SFX, 0);
    RLA_Stop(v);

    // --- espacial 3D con distancia y lateral ----------------------------------
    RLA_SetListener(0, 0, 0, RLA_DIM_3D);
    v = RLA_PlayAt(RLA_BUS_SFX, 1, 0, 1.0f, 0, 0, 30.0f);   // d=30 de 40
    RLA_Tick(0.016f);
    CHECK(RLA_GetEffective(v, &e) && NEAR(e.gain, 0.25f), "3D: falloff por distancia real");
    CHECK(RLA_GetEffective(v, &e) && NEAR(e.pan, 0.0f), "3D: sin lateral, pan 0");
    RLA_SetListenerRight(1.0f, 0.0f);
    RLA_SetVoicePos(v, 10.0f, 0, 0);
    RLA_Tick(0.016f);
    CHECK(RLA_GetEffective(v, &e) && NEAR(e.pan, 0.25f), "3D: pan por eje derecha");
    RLA_SetListenerRight(0.0f, 1.0f);            // girado 90: ahora el lateral es z
    RLA_SetVoicePos(v, 0.0f, 0, 10.0f);
    RLA_Tick(0.016f);
    CHECK(RLA_GetEffective(v, &e) && NEAR(e.pan, 0.25f), "3D: pan sigue al eje derecha");
    RLA_Stop(v);

    // --- presupuesto de voces y robo por prioridad ----------------------------
    RLA_Shutdown();
    RLA_Init(2);
    RLA_SetListener(0, 0, 0, RLA_DIM_2D);
    RLA_SetSpatial(40.0f, RLA_ROLL_LINEAR, 0.0f);
    int a = RLA_Play(RLA_BUS_SFX, 5, 0, 0.10f);  // mas vieja de pri 5
    int b = RLA_Play(RLA_BUS_SFX, 5, 0, 0.20f);
    CHECK(a >= 0 && b >= 0, "dos voces caben (presupuesto 2)");
    CHECK(RLA_Play(RLA_BUS_SFX, 3, 0, 1.0f) == -1, "prioridad menor: rechazada");
    int c = RLA_Play(RLA_BUS_SFX, 7, 0, 0.90f);  // roba la de menor prioridad
    CHECK(c >= 0, "prioridad mayor roba ranura");
    RLA_Tick(0.016f);
    int aliveHigh = 0, aliveNewTie = 0;
    for (int i = 0; i < 2; i++) {
        if (!RLA_VoiceAlive(i)) continue;
        RLA_GetEffective(i, &e);
        if (NEAR(e.gain, 0.90f)) aliveHigh++;    // c esta viva
        if (NEAR(e.gain, 0.20f)) aliveNewTie++;  // en empate: la MAS NUEVA sobrevive
    }
    CHECK(aliveHigh == 1, "la voz robada (pri 7) esta viva");
    CHECK(aliveNewTie == 1, "empate de prioridad: se roba la mas vieja");
    (void)a; (void)b; (void)c;

    // --- ducking con ataque y liberacion --------------------------------------
    RLA_Shutdown();
    RLA_Init(8);
    RLA_SetListener(0, 0, 0, RLA_DIM_2D);
    RLA_SetSpatial(40.0f, RLA_ROLL_LINEAR, 0.0f);
    RLA_Duck(RLA_BUS_SFX, RLA_BUS_MUSIC, 0.8f, 0.5f, 1.0f);
    int sfx = RLA_Play(RLA_BUS_SFX, 1, 0, 1.0f);
    int mus = RLA_Play(RLA_BUS_MUSIC, 1, 1, 1.0f);
    RLA_Tick(0.1f);                               // sube 0.1/0.5 = 0.2 del amount... current=0.16
    RLA_GetEffective(mus, &e);
    CHECK(NEAR(e.gain, 1.0f - 0.16f), "ducking: primer paso de ataque (0.16)");
    for (int i = 0; i < 50; i++) RLA_Tick(0.1f);  // alcanza el amount (5 s)
    RLA_GetEffective(mus, &e);
    CHECK(NEAR(e.gain, 0.2f), "ducking: musica al 20% con amount 0.8");
    RLA_GetEffective(sfx, &e);
    CHECK(NEAR(e.gain, 1.0f), "el bus que habla no se aja");
    RLA_Stop(sfx);                                // deja de hablar
    for (int i = 0; i < 120; i++) RLA_Tick(0.1f); // liberacion 1 s
    RLA_GetEffective(mus, &e);
    CHECK(NEAR(e.gain, 1.0f), "ducking: liberacion completa");
    RLA_Stop(mus);

    // --- StopBus: para solo las voces del bus exacto ---------------------------
    RLA_Shutdown();
    RLA_Init(8);
    int m1 = RLA_Play(RLA_BUS_MUSIC, 1, 1, 1.0f);
    int m2 = RLA_Play(RLA_BUS_MUSIC, 1, 1, 1.0f);
    int s1 = RLA_Play(RLA_BUS_SFX, 1, 0, 1.0f);
    RLA_StopBus(RLA_BUS_MUSIC);
    CHECK(!RLA_VoiceAlive(m1) && !RLA_VoiceAlive(m2),
          "StopBus: las voces del bus mueren");
    CHECK(RLA_VoiceAlive(s1), "StopBus: otros buses intactos");
    RLA_StopBus(-1); RLA_StopBus(99);         // honestidad
    CHECK(RLA_VoiceAlive(s1), "StopBus: bus invalido = no-op");
    RLA_StopBus(RLA_BUS_SFX);
    CHECK(!RLA_VoiceAlive(s1), "StopBus: segunda llamada sobre el otro bus");

    // --- cuantizacion retro opcional ------------------------------------------
    RLA_SetQuantize(16);                          // PSG de 8-bit: 16 niveles
    int q = RLA_Play(RLA_BUS_SFX, 1, 0, 0.37f);
    RLA_Tick(0.016f);
    RLA_GetEffective(q, &e);
    CHECK(NEAR(e.gain, 6.0f / 15.0f), "cuantizacion a 16 niveles (PSG)");
    RLA_SetQuantize(0);
    RLA_Tick(0.016f);
    RLA_GetEffective(q, &e);
    CHECK(NEAR(e.gain, 0.37f), "sin cuantizar: continua");
    RLA_Stop(q);

    // --- rotacion de musica ----------------------------------------------------
    const char *tracks[3] = { "tema_a", "tema_b", "tema_c" };
    RLA_SetPlaylist(tracks, 3);
    CHECK(RLA_CurrentTrack() == 0, "playlist: empieza en 0");
    CHECK(RLA_NextTrack() == 1 && RLA_NextTrack() == 2 && RLA_NextTrack() == 0,
          "playlist: rotacion circular");
    RLA_SetPlaylist(tracks, 0);
    CHECK(RLA_NextTrack() == -1 && RLA_CurrentTrack() == -1, "playlist vacia: -1");

    // --- coste propio (restriccion: tick con 32 voces <= 0.02 ms) --------------
    RLA_Shutdown();
    RLA_Init(32);
    for (int i = 0; i < 32; i++) RLA_PlayAt(RLA_BUS_SFX, i % 7, 1, 0.5f,
                                            (float)i, 0, (float)(i % 5));
    const int FRAMES = 5000;
    double t0 = wall_ms();
    for (int f = 0; f < FRAMES; f++) RLA_Tick(0.016f);
    double perFrame = (wall_ms() - t0) / (double)FRAMES;
    CHECK(perFrame < 0.02, "coste: tick de 32 voces < 0.02 ms");
    printf("coste medido: %.5f ms/tick (32 voces, %d ticks)\n", perFrame, FRAMES);

    RLA_Shutdown();
    printf("%d/%d checks ok\n", g_checks - g_fails, g_checks);
    return g_fails ? 1 : 0;
}
