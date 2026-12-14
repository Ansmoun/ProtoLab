// demo 3D de rlight3d — "la galeria" v0.7: RECEPCION DE LUZ AGNOSTICA A
// PLANOS en una sala COMPLETAMENTE oscura. TODA la geometria solida son
// meshes low-poly iluminados por VERTICE (RL3D_VertexLight, via PS2/GCN):
// muros, pilares, pedestal, farolas y esfera reciben las luces activas sin
// declarar receptores; los charcos (suelo/paredes) siguen como lightmap
// suave encima:
//   - LUZ ROJA (oeste) y LUZ AZUL (este), fijas: entre ambas, cada pilar
//     proyecta DOS sombras y cada una la pinta la luz CONTRARIA (sombras de
//     colores); cada farola ilumina su propio cuerpo (auto-emision emergente)
//   - donde rojo y azul se cruzan, la suma aditiva da VIOLETA
//   - emisor central blanco sobre pedestal: cicla sus efectos en fases
//     largas y etiquetadas (fade-in, pulso, fluorescente, vela, strobe,
//     apagon) — en el APAGON se apagan TAMBIEN roja y azul
//   - LUZ ESTATICA: una antorcha de esquina se HORNEA una vez (BakeStatics)
//     y es lo UNICO que sobrevive al apagon: coste por frame cero
//   - LUZ ANCLADA: la esfera LLEVA su luz (RL3D_Attach) y su elipse de
//     sombra recorre suelo y muros; ademas la esfera RECIBE luz (vertex)
// Sin sistemas especiales: AddTorch + Fade/PlayStyle + Attach + SetStatic +
// BakeStatics + AddShadow* + AddWall + VertexLight.
//
// Telemetria: F1 panel, F2 liberar FPS, F3 lightmap suave/bloques.
// Uso: build/demo3d [--shot out.png n] [--t0 s] [--trail f] [--quality n]
//                    [--cells n] [--noblackout] [--steady] [--noorb]

#include "../src/rlight3d.h"
#include <rlgl.h>
#include <raymath.h>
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

// geometria receptora: meshes low-poly iluminados por VERTICE. Los meshes
// reutilizables (pilar, piezas de farola/antorcha) se light-ean y dibujan
// POR INSTANCIA (light+dibujar comparte mesh->colors).
static Mesh mWall[4], mPilar, mPed, mFarola[3], mTorch[2], mEsfera;
static Material matLit;
static Matrix xfWall[4], xfPilar[4], xfPed, xfRojo[3], xfAzul[3], xfTorch[2];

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

// crea la geometria receptora (llamar 1 vez tras InitWindow)
static void build_scene(void)
{
    matLit = LoadMaterialDefault();
    matLit.maps[MATERIAL_MAP_DIFFUSE].color = (Color){ 185, 178, 168, 255 };

    for (int i = 0; i < 4; i++) {
        float ax = muro[i][0], az = muro[i][1], bx = muro[i][2], bz = muro[i][3];
        float h = muro[i][4];
        float len = sqrtf((bx - ax) * (bx - ax) + (bz - az) * (bz - az));
        float ang = atan2f(-(bz - az), bx - ax);
        mWall[i] = GenMeshCube(len, h, 0.1f);
        xfWall[i] = MatrixMultiply(MatrixRotateY(ang),
                                   MatrixTranslate((ax + bx) / 2, h / 2,
                                                   (az + bz) / 2));
    }
    mPilar = GenMeshCube(1.2f, 2.5f, 1.2f);
    for (int i = 0; i < 4; i++)
        xfPilar[i] = MatrixTranslate(pilar[i][0], 1.25f, pilar[i][1]);
    mPed = GenMeshCylinder(0.5f, 2.4f, 10);
    xfPed = MatrixTranslate(0, 1.2f, 0);

    mFarola[0] = GenMeshCube(0.7f, 0.16f, 0.16f);  // brazo
    mFarola[1] = GenMeshCube(0.34f, 0.3f, 0.34f);  // base
    mFarola[2] = GenMeshCube(0.26f, 0.18f, 0.26f); // llama
    xfRojo[0] = MatrixTranslate(ROJO_POS.x + 0.25f, ROJO_POS.y, ROJO_POS.z);
    xfRojo[1] = MatrixTranslate(ROJO_POS.x, ROJO_POS.y - 0.15f, ROJO_POS.z);
    xfRojo[2] = MatrixTranslate(ROJO_POS.x, ROJO_POS.y + 0.1f, ROJO_POS.z);
    xfAzul[0] = MatrixTranslate(AZUL_POS.x - 0.25f, AZUL_POS.y, AZUL_POS.z);
    xfAzul[1] = MatrixTranslate(AZUL_POS.x, AZUL_POS.y - 0.15f, AZUL_POS.z);
    xfAzul[2] = MatrixTranslate(AZUL_POS.x, AZUL_POS.y + 0.1f, AZUL_POS.z);

    mTorch[0] = GenMeshCube(0.5f, 0.7f, 0.5f);  // cuerpo
    mTorch[1] = GenMeshCube(0.34f, 0.2f, 0.34f); // brasa
    xfTorch[0] = MatrixTranslate(TORCH_POS.x, TORCH_POS.y - 0.35f, TORCH_POS.z);
    xfTorch[1] = MatrixTranslate(TORCH_POS.x, TORCH_POS.y + 0.05f, TORCH_POS.z);

    mEsfera = GenMeshSphere(0.9f, 16, 12);
}

static void draw_lit(Mesh *m, Matrix xf)
{
    RL3D_VertexLight(m, xf);
    DrawMesh(*m, matLit, xf);
}

static void draw_scene(void)
{
    for (int i = 0; i < 4; i++) draw_lit(&mWall[i], xfWall[i]);
    for (int i = 0; i < 4; i++) draw_lit(&mPilar, xfPilar[i]);
    draw_lit(&mPed, xfPed);
    for (int i = 0; i < 3; i++) draw_lit(&mFarola[i], xfRojo[i]);
    for (int i = 0; i < 3; i++) draw_lit(&mFarola[i], xfAzul[i]);
    draw_lit(&mTorch[0], xfTorch[0]);
    draw_lit(&mTorch[1], xfTorch[1]);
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
    // sin velo: la sala es el fondo negro; TODA la geometria solida se
    // ilumina por vertice (v0.7) y los charcos se suman encima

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
    build_scene(); // meshes receptores (vertex lighting) + material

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
            ClearBackground(BLACK); // la sala oscura ES el fondo
            double t0c = GetTime();
            BeginMode3D(cam);
                RL3D_ApplyShadows(cam); // tick de luces del frame
                draw_scene(); // geometria vertex-lit: recibe TODAS las luces
                RL3D_ApplyFloor(); // charco aditivo + bloom + sombras POR LUZ
                RL3D_ApplyWalls(); // charco vertical + sombras en los muros
                if (!noorb)
                    draw_lit(&mEsfera, MatrixTranslate(sx, 1.0f, sz));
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
