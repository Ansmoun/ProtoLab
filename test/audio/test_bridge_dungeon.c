/* test_bridge_dungeon.c — oraculo puente: Procedural (9) -> Audio (16).
 * Solo API pública: los eventos del mazo (distancia entre salas, entrada
 * a sala nueva, peligro cerca) mueven la espacialización, la playlist y
 * el ducking del núcleo de decisión de audio. */
#include "../../modules/audio/src/rla.h"
#include "../../modules/procedural/src/rlpg.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-52s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-52s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

static void room_center(const RLPG_Dungeon *d, int i, float c[3]) {
    c[0] = (float)(d->rooms[i].x + d->rooms[i].w / 2);
    c[1] = 0.0f;
    c[2] = (float)(d->rooms[i].y + d->rooms[i].h / 2);
}

int main(void) {
    printf("== Puente Mazo (procedural) -> Audio ==\n");

    RLPG_DungeonCfg dc = { 48, 48, 8, 3, 3, 6, 6, 40 };
    RLPG_Dungeon d;
    CHECK(RLPG_DungeonGen(606u, &dc, &d) >= 3, "mazo con >= 3 salas", "%d",
          d.roomCount);
    CHECK(RLPG_DungeonConnected(&d), "mazo conectado", "");

    float ca[3], cb[3], cc[3];
    room_center(&d, 0, ca);
    room_center(&d, 1, cb);
    room_center(&d, 2, cc);
    float dAB = sqrtf((ca[0]-cb[0])*(ca[0]-cb[0]) +
                      (ca[2]-cb[2])*(ca[2]-cb[2]));
    float dAC = sqrtf((ca[0]-cc[0])*(ca[0]-cc[0]) +
                      (ca[2]-cc[2])*(ca[2]-cc[2]));

    RLA_Init(16);
    RLA_SetListener(ca[0], 0.0f, ca[2], RLA_DIM_3D);
    RLA_SetSpatial(40.0f, RLA_ROLL_LINEAR_CLAMPED, 0.0f);

    /* espacialización: NPC en sala lejana se oye MÁS BAJO que en cercana */
    int vFar = RLA_PlayAt(RLA_BUS_SFX, 5, 1, 1.0f, cc[0], 0, cc[2]);
    RLA_Tick(1.0f / 60.0f);
    RLA_Eff far;
    RLA_GetEffective(vFar, &far);
    RLA_Stop(vFar);
    int vNear = RLA_PlayAt(RLA_BUS_SFX, 5, 1, 1.0f, cb[0], 0, cb[2]);
    RLA_Tick(1.0f / 60.0f);
    RLA_Eff near;
    RLA_GetEffective(vNear, &near);
    int cmp = dAC > dAB;
    CHECK(cmp && far.gain < near.gain,
          "sala lejana suena más bajo (falloff con distancia del mazo)",
          "far=%.3f near=%.3f (dAC=%.1f dAB=%.1f)",
          far.gain, near.gain, dAC, dAB);

    /* falloff lineal exacto: gain = 1 - d/maxDist */
    float wantNear = 1.0f - dAB / 40.0f;
    if (wantNear < 0) wantNear = 0;
    CHECK(fabsf(near.gain - wantNear) < 0.01f,
          "falloff lineal exacto entre centros de sala", "%.3f==%.3f",
          near.gain, wantNear);

    /* playlist: cada entrada a sala nueva avanza la rotación */
    const char *tracks[3] = { "t1", "t2", "t3" };
    RLA_SetPlaylist(tracks, 3);
    CHECK(RLA_CurrentTrack() == 0, "playlist: primera pista activa", "");
    int entered = d.roomCount;
    for (int i = 0; i < entered; i++) RLA_NextTrack();
    CHECK(RLA_CurrentTrack() == entered % 3,
          "entrada a cada sala avanza la pista", "track=%d de %d salas",
          RLA_CurrentTrack(), entered);

    /* ducking: amenaza en la misma sala que el jugador baja la música */
    int music = RLA_Play(RLA_BUS_MUSIC, 1, 1, 1.0f);
    RLA_Tick(1.0f / 60.0f);
    RLA_Eff mBase;
    RLA_GetEffective(music, &mBase);
    RLA_Duck(RLA_BUS_SFX, RLA_BUS_MUSIC, 0.8f, 0.05f, 0.3f);
    int vSfx = RLA_PlayAt(RLA_BUS_SFX, 9, 0, 1.0f, ca[0], 0, ca[2]);
    RLA_Tick(1.0f / 60.0f);
    RLA_Tick(1.0f / 60.0f);
    RLA_Eff mDuring;
    RLA_GetEffective(music, &mDuring);
    CHECK(mDuring.gain < mBase.gain * 0.6f,
          "peligro en la sala hace ducking a la música", "%.3f < %.3f",
          mDuring.gain, mBase.gain);
    RLA_Stop(vSfx);
    RLA_Stop(vNear);
    for (int i = 0; i < 60; i++) RLA_Tick(1.0f / 60.0f);
    RLA_Eff mAfter;
    RLA_GetEffective(music, &mAfter);
    CHECK(fabsf(mAfter.gain - mBase.gain) < 0.02f,
          "la música recupera EXACTAMENTE su base al pasar el peligro",
          "%.3f -> %.3f (base %.3f)", mDuring.gain, mAfter.gain,
          mBase.gain);

    /* determinismo: repetir la secuencia da los mismos efectivos */
    RLA_Shutdown();
    RLA_Init(16);
    RLA_SetListener(ca[0], 0.0f, ca[2], RLA_DIM_3D);
    RLA_SetSpatial(40.0f, RLA_ROLL_LINEAR_CLAMPED, 0.0f);
    int vNear2 = RLA_PlayAt(RLA_BUS_SFX, 5, 1, 1.0f, cb[0], 0, cb[2]);
    RLA_Tick(1.0f / 60.0f);
    RLA_Eff near2;
    RLA_GetEffective(vNear2, &near2);
    CHECK(fabsf(near2.gain - near.gain) < 1e-6f &&
          fabsf(near2.pan - near.pan) < 1e-6f,
          "determinismo bit a bit del puente", "");
    RLA_Shutdown();

    printf("== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
