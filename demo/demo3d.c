// demo 3D de rlight3d — "la galeria" v0.6.1: prueba de la Fase 1 del motor
// en una sala COMPLETAMENTE oscura con PAREDES que reciben luz:
//   - LUZ ROJA (oeste) y LUZ AZUL (este), fijas: entre ambas, cada pilar
//     proyecta DOS sombras y cada una la pinta la luz CONTRARIA (sombras de
//     colores: la sombra que apaga a la roja queda iluminada por la azul)
//   - donde rojo y azul se cruzan en el suelo, la suma aditiva da VIOLETA
//   - PAREDES: los 4 muros reciben el charco vertical y las sombras
//   - emisor central blanco sobre pedestal: cicla sus efectos en fases
//     largas y etiquetadas (fade-in, pulso, fluorescente, vela, strobe,
//     apagon) — en el APAGON se apagan TAMBIEN roja y azul
//   - LUZ ESTATICA: una antorcha de esquina se HORNEA una vez (BakeStatics)
//     y es lo UNICO que sobrevive al apagon: coste por frame cero
//   - LUZ ANCLADA: la esfera LLEVA su luz (RL3D_Attach) y su elipse de
//     sombra recorre suelo y muros
// Sin sistemas especiales: AddTorch + Fade/PlayStyle + Attach + SetStatic +
// BakeStatics + AddShadow* + AddWall.
//
// Telemetria: F1 panel, F2 liberar FPS, F3 lightmap suave/bloques.
// Uso: build/demo3d [--shot out.png n] [--t0 s] [--trail f] [--quality n]
//                    [--cells n] [--noblackout] [--steady] [--noorb]

#include "../src/rlight3d.h"
#include <rlgl.h>
#include "telemetry.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 960
#define H 540

#define CICLO 24.0f

static const float pilar[4][2] = { { -4, -4 }, { 4, -4 }, { -4, 4 }, { 4, 4 } };

// estilos de fase: efectos de amplitud (entre ~1/3 y maximo), legibles uno a uno
#define F_PULSO   "nopqrstuvwxyzzyxwvuts"
#define F_FLUOR   "mmmamlmmammlamm"
#define F_STROBE  "mzmzmzmmzmz"

static int idLuz, idRojo, idAzul, idEsfera, idTorch;
static Vector3 orbPos; // posicion de la esfera: la luz anclada la sigue

// los 4 muros de la sala (normal hacia dentro: orden A->B que la deje a la izq)
static const float muro[4][6] = {
    // ax, az, bx, bz, altura (el interior queda a la izquierda de A->B)
    { -12.8f, -10.8f, 12.8f, -10.8f, 4.0f }, // norte (normal +z)
    { 12.8f, -10.8f, 12.8f, 10.8f, 4.0f },   // este  (normal -x)
    { 12.8f, 10.8f, -12.8f, 10.8f, 4.0f },   // sur   (normal -z)
    { -12.8f, 10.8f, -12.8f, -10.8f, 4.0f }, // oeste (normal +x)
};
#define TORCH_POS ((Vector3){ 7.0f, 2.4f, -10.1f })  // antorcha estatica (norte)
#define ROJO_POS  ((Vector3){ -11.9f, 2.2f, 0.0f })  // farola roja (oeste)
#define AZUL_POS  ((Vector3){ 11.9f, 2.2f, 0.0f })   // farola azul (este)

static Color hsv(float h, float v)
{
    return ColorFromHSV(fmodf(h, 360.0f), 0.85f, v);
}

static Color mezcla(Color a, Color b, float k)
{
    Color c;
    c.r = (unsigned char)(a.r + (b.r - a.r) * k);
    c.g = (unsigned char)(a.g + (b.g - a.g) * k);
    c.b = (unsigned char)(a.b + (b.b - a.b) * k);
    c.a = 255;
    return c;
}

// el color se MANTIENE ~8 s; cambio suave de 1.2 s al empezar el ciclo
static Color color_emisor(float t)
{
    float ct = fmodf(t, 8.0f);
    float hue = (float)(int)(ct / 8.0f) * 67.0f;
    float k = (ct < 1.2f) ? ct / 1.2f : 1.0f;
    return mezcla(hsv(hue - 67.0f, 1.0f), hsv(hue, 1.0f), k);
}

static void draw_wall(int i)
{
    float ax = muro[i][0], az = muro[i][1], bx = muro[i][2], bz = muro[i][3];
    float h = muro[i][4];
    float mx = (ax + bx) / 2, mz = (az + bz) / 2;
    float len = sqrtf((bx - ax) * (bx - ax) + (bz - az) * (bz - az));
    float ang = atan2f(-(bz - az), bx - ax);
    rlPushMatrix();
        rlTranslatef(mx, h / 2, mz);
        rlRotatef(ang * 57.2958f, 0, 1, 0);
        DrawCube((Vector3){ 0, 0, 0 }, len, h, 0.12f, (Color){ 84, 78, 70, 255 });
    rlPopMatrix();
}

static void draw_scene(void)
{
    DrawPlane((Vector3){ 0, 0, 0 }, (Vector2){ 26, 22 }, (Color){ 96, 92, 88, 255 });
    for (int i = 0; i < 4; i++) {
        Vector3 p = { pilar[i][0], 1.25f, pilar[i][1] };
        DrawCube(p, 1.2f, 2.5f, 1.2f, (Color){ 72, 62, 54, 255 });
        DrawCubeWires(p, 1.2f, 2.5f, 1.2f, (Color){ 44, 38, 32, 255 });
    }
    DrawCylinder((Vector3){ 0, 1.2f, 0 }, 0.45f, 0.55f, 2.4f, 10,
                 (Color){ 64, 58, 52, 255 });
    for (int i = 0; i < 4; i++) draw_wall(i);

    rlPushMatrix(); // farola ROJA (oeste): soporte + llama
        rlTranslatef(ROJO_POS.x, ROJO_POS.y, ROJO_POS.z);
        DrawCube((Vector3){ 0.25f, 0, 0 }, 0.7f, 0.16f, 0.16f, (Color){ 55, 48, 42, 255 });
        DrawCube((Vector3){ 0, -0.15f, 0 }, 0.34f, 0.3f, 0.34f, (Color){ 70, 30, 26, 255 });
        DrawCube((Vector3){ 0, 0.1f, 0 }, 0.26f, 0.18f, 0.26f, (Color){ 230, 70, 50, 255 });
    rlPopMatrix();
    rlPushMatrix(); // farola AZUL (este)
        rlTranslatef(AZUL_POS.x, AZUL_POS.y, AZUL_POS.z);
        DrawCube((Vector3){ -0.25f, 0, 0 }, 0.7f, 0.16f, 0.16f, (Color){ 55, 48, 42, 255 });
        DrawCube((Vector3){ 0, -0.15f, 0 }, 0.34f, 0.3f, 0.34f, (Color){ 26, 40, 70, 255 });
        DrawCube((Vector3){ 0, 0.1f, 0 }, 0.26f, 0.18f, 0.26f, (Color){ 70, 120, 235, 255 });
    rlPopMatrix();
    rlPushMatrix(); // cuerpo de la antorcha estatica (su luz va horneada)
        rlTranslatef(TORCH_POS.x, TORCH_POS.y, TORCH_POS.z);
        DrawCube((Vector3){ 0, -0.35f, 0 }, 0.5f, 0.7f, 0.5f, (Color){ 60, 52, 44, 255 });
        DrawCube((Vector3){ 0, 0.05f, 0 }, 0.34f, 0.2f, 0.34f,
                 (Color){ 190, 120, 40, 255 });
    rlPopMatrix();
}

static void draw_emisor(float t, Color col)
{
    float e = RLC_Effective(RL3D_Get(idLuz), t);
    if (e < 0.02f) return;
    Color c = col;
    c.r = (unsigned char)(c.r * e);
    c.g = (unsigned char)(c.g * e);
    c.b = (unsigned char)(c.b * e);
    DrawCube((Vector3){ 0, 3.0f, 0 }, 0.8f, 0.8f, 0.8f, c);
}

// fase actual del ciclo de efectos (0..5) y su nombre
static int fase_de(float ph)
{
    if (ph < 2.0f)  return 0; // fade-in
    if (ph < 7.0f)  return 1; // pulso
    if (ph < 12.0f) return 2; // fluorescente
    if (ph < 17.0f) return 3; // vela
    if (ph < 20.0f) return 4; // strobe
    return 5;                 // apagon / negro
}

static const char *nombre_fase(int f)
{
    static const char *nombres[] = {
        "fade-in", "PULSO lento", "FLUORESCENTE",
        "VELA (flicker)", "STROBE", "APAGON: solo la horneada"
    };
    return nombres[f];
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 120, quality = 0, cells = 288;
    const char *shotPath = "shot3d.png";
    float trail = 0.0f, t0 = 0.0f;
    int noblackout = 0, steady = 0, noorb = 0;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--quality") && i + 1 < argc) quality = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--cells") && i + 1 < argc) cells = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--trail") && i + 1 < argc) trail = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--t0") && i + 1 < argc) t0 = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--noblackout")) noblackout = 1;
        else if (!strcmp(argv[i], "--steady")) steady = 1;
        else if (!strcmp(argv[i], "--noorb")) noorb = 1;
    }

    InitWindow(W, H, "rlight3d " RLIGHT_VERSION " - la galeria (F1 telemetria)");
    //vsync-off
    SetTargetFPS(shot ? 60 : 0);          // en captura: cap 60 (GetTime real = t de captura)

    // sala oscura; --cells N baja la resolucion en maquinas humildes (p.ej. 144)
    RL3D_Init(-13, -11, 13, 11, cells, (Color){ 0, 0, 0, 255 });
    if (quality > 0) RL3D_SetQuality(quality);
    if (trail > 0.0f) RL3D_SetTrail(trail);
    RL3D_SetVeil(1.0f); // el velo tapa el mundo; la luz se suma ENCIMA (charcos)

    // emisor central blanco: cicla efectos (fases etiquetadas en telemetria)
    idLuz = RL3D_AddTorch((Vector3){ 0, 3.0f, 0 }, 10.0f,
                          (Color){ 255, 255, 255, 255 }, 1.0f, 0.0f);
    RL3D_Get(idLuz)->selfR = 0.5f; // el emisor no se hace sombra a si mismo
    RL3D_SetOwner(idLuz, 1);
    RL3D_PlayStyle(idLuz, RL_STYLE_NORMAL, 12.0f);

    // farolas ROJA y AZUL, fijas: sombras de colores + cruce violeta
    idRojo = RL3D_AddTorch(ROJO_POS, 8.0f, (Color){ 255, 70, 50, 255 }, 0.9f, 0.0f);
    idAzul = RL3D_AddTorch(AZUL_POS, 8.0f, (Color){ 70, 130, 255, 255 }, 0.9f, 0.0f);

    // luz ANCLADA a la esfera: recolocada cada frame en *orbPos (attach)
    idEsfera = RL3D_AddTorch((Vector3){ 0, 1.2f, 0 }, 3.5f,
                             (Color){ 140, 200, 255, 255 }, 0.5f, 0.0f);
    RL3D_Attach(idEsfera, &orbPos, (Vector3){ 0, 0.2f, 0 });

    // paredes de la sala: reciben luz y sombras (charco vertical)
    for (int i = 0; i < 4; i++)
        RL3D_AddWall((Vector3){ muro[i][0], 0, muro[i][1] },
                     (Vector3){ muro[i][2], 0, muro[i][3] }, muro[i][4]);

    // antorcha ESTATICA de esquina: se hornea 1 vez, coste por frame cero
    idTorch = RL3D_AddTorch(TORCH_POS, 5.0f, (Color){ 255, 150, 50, 255 }, 0.9f, 0.0f);
    RL3D_SetStatic(idTorch, true);
    RL3D_BakeStatics(); // hornea suelo + paredes (llamar tras crear todo)

    Camera cam = {
        .position = (Vector3){ 0.0f, 6.4f, 12.6f },
        .target = (Vector3){ 0.0f, 1.3f, -1.2f },
        .up = (Vector3){ 0.0f, 1.0f, 0.0f },
        .fovy = 45.0f,
        .projection = CAMERA_PERSPECTIVE,
    };

    RLTelemetry tl;
    RLT_Init(&tl);
    tl.unlocked = 1; // vsync manda (F2 pone cap de 60)
    snprintf(tl.extra, 160, "roja+azul (sombras de color) + horneada + anclada | F1");

    Color col = { 255, 255, 255, 255 };
    int prevFase = -1, prevSmooth = 1;
    int f = 0;
    while (!WindowShouldClose()) {
        float t = shot ? (float)f / 60.0f + t0 : (float)GetTime() + t0;
        float ph = fmodf(t, CICLO);
        int fase = fase_de(ph);

        col = color_emisor(t);
        RL3D_Get(idLuz)->color = col;

        // transiciones de fase: el estilo cambia una vez; fades en los bordes
        if (fase != prevFase && !steady) {
            switch (fase) {
            case 0: RL3D_PlayStyle(idLuz, RL_STYLE_NORMAL, 12.0f);
                    if (prevFase == 5) {
                        RL3D_Fade(idLuz, 1.0f, 2.0f);
                        RL3D_Fade(idRojo, 0.9f, 1.5f); // las farolas vuelven
                        RL3D_Fade(idAzul, 0.9f, 1.5f);
                        RL3D_Fade(idEsfera, 0.5f, 1.5f);
                    }
                    break;
            case 1: RL3D_PlayStyle(idLuz, F_PULSO, 12.0f); break;
            case 2: RL3D_PlayStyle(idLuz, F_FLUOR, 12.0f); break;
            case 3: RL3D_PlayStyle(idLuz, 0, 12.0f); // vela: flicker analogico
                    RL3D_Get(idLuz)->flicker = 0.25f;
                    break;
            case 4: RL3D_Get(idLuz)->flicker = 0.0f;
                    RL3D_PlayStyle(idLuz, F_STROBE, 12.0f); break;
            case 5: RL3D_PlayStyle(idLuz, RL_STYLE_NORMAL, 12.0f);
                    if (!noblackout) {
                        RL3D_Fade(idLuz, 0.0f, 1.0f);
                        RL3D_Fade(idRojo, 0.0f, 1.0f); // TODO lo dinamico
                        RL3D_Fade(idAzul, 0.0f, 1.0f); // apaga: queda SOLO la
                        RL3D_Fade(idEsfera, 0.0f, 1.0f); // horneada
                    }
                    break;
            }
            prevFase = fase;
        }

        if (tl.smooth != prevSmooth) { RL3D_SetSmooth(tl.smooth); prevSmooth = tl.smooth; }

        // esfera orbitando: su sombra-elipse recorre suelo y muros
        float orb = t * 6.2831f / 12.0f;
        float sx = cosf(orb) * 5.0f, sz = sinf(orb) * 5.0f;
        orbPos = (Vector3){ sx, 1.0f, sz }; // la luz anclada la sigue sola

        // sombras proyectadas (Blinn): los shapes se proyectan desde cada luz
        RL3D_ClearShadows();
        for (int i = 0; i < 4; i++)
            RL3D_AddShadowBox((Vector3){ pilar[i][0], 1.25f, pilar[i][1] },
                              (Vector3){ 0.6f, 1.25f, 0.6f });
        if (!noorb)
            RL3D_AddShadowSphere((Vector3){ sx, 1.0f, sz }, 0.9f);

        BeginDrawing();
            ClearBackground(BLACK);
            BeginMode3D(cam);
                draw_scene(); // queda bajo el velo: sala oscura
            EndMode3D();
            RL3D_ApplyVeil(); // tapa el mundo (ambient 0 -> negro opaco)
            double t0c = GetTime();
            BeginMode3D(cam);
                RL3D_ApplyShadows(cam); // tick de luces del frame
                RL3D_ApplyFloor(); // charco aditivo + bloom + sombras POR LUZ
                RL3D_ApplyWalls(); // charco vertical + sombras en los muros
                if (!noorb) {
                    float es = RLC_Effective(RL3D_Get(idEsfera), t);
                    float k = 0.25f + 0.75f * es;
                    unsigned char cb = (unsigned char)(95 * k);
                    unsigned char cw = (unsigned char)(165 * k);
                    DrawSphere((Vector3){ sx, 1.0f, sz }, 0.9f,
                               (Color){ cb, cb + 6, cb + 16, 255 });
                    DrawSphereWires((Vector3){ sx, 1.0f, sz }, 0.9f, 6, 8,
                                    (Color){ cw, cw + 6, cw + 16, 255 });
                }
                RL3D_ApplyGlows(cam); // neon por capas aditivas
                draw_emisor(t, col);
            EndMode3D();
            float cpuMs = (float)(GetTime() - t0c) * 1000.0f;
            snprintf(tl.extra, 160, "fase: %s  | cpu motor: %.2f ms  | t=%.0f/24 s",
                     nombre_fase(fase), cpuMs, ph);
            RLT_Update(&tl, 1, cells);
            DrawText(RLIGHT_VERSION, W - MeasureText(RLIGHT_VERSION, 16) - 12,
                     H - 24, 16, (Color){ 210, 210, 210, 255 });
        EndDrawing();

        f++;
        if (shot && f >= frames + 30) { TakeScreenshot(shotPath); break; }
    }

    RL3D_Shutdown();
    CloseWindow();
    return 0;
}
