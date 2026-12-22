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
// FASE 2: [--lights n] anade n luces dim (prueba de carga del budget),
//         [--budget f,m] presupuesto de luces (f completas, m recortadas),
//         [--room 0|1] activa media sala como sala de culling.
// En modo --shot fija el reloj del motor (RL3D_SetFixedTime) y al salir
// imprime en stderr una linea STATS con la telemetria del ultimo frame.

#include "../../modules/rlight/src/rlight3d.h"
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

static int idLight, idRed, idBlue, idSphere, idTorch;
static int idNeon = -1; // FASE 3: tubo de neon (luz de AREA), F8 lo conmuta
static Vector3 orbPos; // posicion de la esfera: la luz anclada la sigue

// geometria receptora: meshes low-poly iluminados por VERTICE. Los meshes
// reutilizables (pilar, piezas de farola/antorcha) se light-ean y dibujan
// POR INSTANCIA (light+dibujar comparte mesh->colors). Cada pieza tiene su
// ALBEDO propio: el shader multiplica albedo x vertexColor (color original
// mezclado con la luz segun distancia).
static Mesh mWall[4], mPilar, mPed, mFarola[3], mTorch[2], mSphere;
static Material matWall, matPilar, matPed, matFarR[3], matFarB[3],
                matTorch[2], matSphere;
static Matrix xfWall[4], xfPilar[4], xfPed, xfRed[3], xfBlue[3], xfTorch[2];

static Material mat_albedo(unsigned char r, unsigned char g, unsigned char b)
{
    Material m = LoadMaterialDefault();
    m.maps[MATERIAL_MAP_DIFFUSE].color = (Color){ r, g, b, 255 };
    return m;
}

// los 4 muros de la sala (normal hacia dentro: orden A->B que la deje a la izq)
static const float wall[4][6] = {
    // ax, az, bx, bz, altura (el interior queda a la izquierda de A->B)
    { -12.8f, -10.8f, 12.8f, -10.8f, 4.0f }, // norte (normal +z)
    { 12.8f, -10.8f, 12.8f, 10.8f, 4.0f },   // este  (normal -x)
    { 12.8f, 10.8f, -12.8f, 10.8f, 4.0f },   // sur   (normal -z)
    { -12.8f, 10.8f, -12.8f, -10.8f, 4.0f }, // oeste (normal +x)
};
#define TORCH_POS ((Vector3){ 7.0f, 2.4f, -10.1f })  // antorcha estatica (norte)
#define TORCH_ALT ((Vector3){ 7.0f, 2.4f, 10.1f })   // F10: pared sur (re-bake)
#define RED_POS  ((Vector3){ -11.9f, 2.2f, 0.0f })  // farola roja (oeste)
#define BLUE_POS  ((Vector3){ 11.9f, 2.2f, 0.0f })   // farola azul (este)

static Vector3 torchPos = TORCH_POS; // FASE 5.3: la antorcha horneada se MUEVE (F10)

// matrices del cuerpo de la antorcha (F10 las re-coloca con la luz)
static void torch_xf(void)
{
    xfTorch[0] = MatrixTranslate(torchPos.x, torchPos.y - 0.35f, torchPos.z);
    xfTorch[1] = MatrixTranslate(torchPos.x, torchPos.y + 0.05f, torchPos.z);
}

static Color hsv(float h, float v)
{
    return ColorFromHSV(fmodf(h, 360.0f), 0.85f, v);
}

static Color blend(Color a, Color b, float k)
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
    return blend(hsv(hue - 67.0f, 1.0f), hsv(hue, 1.0f), k);
}

// crea la geometria receptora (llamar 1 vez tras InitWindow)
static void build_scene(void)
{
    matWall = mat_albedo(120, 112, 100);
    matPilar = mat_albedo(105, 92, 80);
    matPed = mat_albedo(95, 86, 76);
    matFarR[0] = mat_albedo(85, 75, 66);   // brazo
    matFarR[1] = mat_albedo(110, 48, 42);  // base
    matFarR[2] = mat_albedo(255, 110, 70); // llama (albedo claro: albedo x luz)
    matFarB[0] = mat_albedo(85, 75, 66);
    matFarB[1] = mat_albedo(42, 64, 110);
    matFarB[2] = mat_albedo(110, 150, 255);
    matTorch[0] = mat_albedo(95, 82, 70);
    matTorch[1] = mat_albedo(255, 150, 60);
    matSphere = mat_albedo(110, 120, 140);

    // MUROS TESELADOS (~1 vertice por unidad): el vertex lighting es por
    // VERTICE — un cubo largo de 8 esquinas queda fuera del radio de la
    // lampara y no recibe NADA (por eso la pared no se iluminaba)
    for (int i = 0; i < 4; i++) {
        float ax = wall[i][0], az = wall[i][1], bx = wall[i][2], bz = wall[i][3];
        float h = wall[i][4];
        float len = sqrtf((bx - ax) * (bx - ax) + (bz - az) * (bz - az));
        float ang = atan2f(-(bz - az), bx - ax);
        mWall[i] = GenMeshPlane(len, h, (int)(len + 0.5f), (int)h);
        // el plano XZ de GenMeshPlane se pone VERTICAL en su sitio. OJO: el
        // orden de MatrixMultiply en raylib 6 aplica el ULTIMO argumento
        // primero: t queda al final (trasladar al final)
        Matrix t = MatrixTranslate((ax + bx) / 2, h / 2, (az + bz) / 2);
        Matrix ry = MatrixRotateY(ang);
        Matrix rx = MatrixRotateX(90.0f * DEG2RAD);
        xfWall[i] = MatrixMultiply(rx, MatrixMultiply(ry, t));
    }
    mPilar = GenMeshCube(1.2f, 2.5f, 1.2f);
    for (int i = 0; i < 4; i++)
        xfPilar[i] = MatrixTranslate(pilar[i][0], 1.25f, pilar[i][1]);
    mPed = GenMeshCylinder(0.5f, 2.4f, 10);
    xfPed = MatrixTranslate(0, 1.2f, 0);

    mFarola[0] = GenMeshCube(0.7f, 0.16f, 0.16f);  // brazo
    mFarola[1] = GenMeshCube(0.34f, 0.3f, 0.34f);  // base
    mFarola[2] = GenMeshCube(0.26f, 0.18f, 0.26f); // llama
    xfRed[0] = MatrixTranslate(RED_POS.x + 0.25f, RED_POS.y, RED_POS.z);
    xfRed[1] = MatrixTranslate(RED_POS.x, RED_POS.y - 0.15f, RED_POS.z);
    xfRed[2] = MatrixTranslate(RED_POS.x, RED_POS.y + 0.1f, RED_POS.z);
    xfBlue[0] = MatrixTranslate(BLUE_POS.x - 0.25f, BLUE_POS.y, BLUE_POS.z);
    xfBlue[1] = MatrixTranslate(BLUE_POS.x, BLUE_POS.y - 0.15f, BLUE_POS.z);
    xfBlue[2] = MatrixTranslate(BLUE_POS.x, BLUE_POS.y + 0.1f, BLUE_POS.z);

    mTorch[0] = GenMeshCube(0.5f, 0.7f, 0.5f);  // cuerpo
    mTorch[1] = GenMeshCube(0.34f, 0.2f, 0.34f); // brasa
    torch_xf();

    mSphere = GenMeshSphere(0.9f, 16, 12);
}

static void draw_lit(Mesh *m, Material *mat, Matrix xf)
{
    RL3D_VertexLight(m, xf);
    DrawMesh(*m, *mat, xf);
}

static void draw_scene(void)
{
    for (int i = 0; i < 4; i++) draw_lit(&mWall[i], &matWall, xfWall[i]);
    for (int i = 0; i < 4; i++) draw_lit(&mPilar, &matPilar, xfPilar[i]);
    draw_lit(&mPed, &matPed, xfPed);
    for (int i = 0; i < 3; i++) draw_lit(&mFarola[i], &matFarR[i], xfRed[i]);
    for (int i = 0; i < 3; i++) draw_lit(&mFarola[i], &matFarB[i], xfBlue[i]);
    draw_lit(&mTorch[0], &matTorch[0], xfTorch[0]);
    draw_lit(&mTorch[1], &matTorch[1], xfTorch[1]);
}

static void draw_emisor(float t, Color col)
{
    float e = RLC_Effective(RL3D_Get(idLight), t);
    if (e < 0.02f) return;
    Color c = col;
    c.r = (unsigned char)(c.r * e);
    c.g = (unsigned char)(c.g * e);
    c.b = (unsigned char)(c.b * e);
    DrawCube((Vector3){ 0, 3.0f, 0 }, 0.8f, 0.8f, 0.8f, c);
}

// fase actual del ciclo de efectos (0..5) y su nombre
static int phase_of(float ph)
{
    if (ph < 2.0f)  return 0; // fade-in
    if (ph < 7.0f)  return 1; // pulso
    if (ph < 12.0f) return 2; // fluorescente
    if (ph < 17.0f) return 3; // vela
    if (ph < 20.0f) return 4; // strobe
    return 5;                 // apagon / negro
}

static const char *name_phase(int f)
{
    static const char *names[] = {
        "fade-in", "PULSO lento", "FLUORESCENTE",
        "VELA (flicker)", "STROBE", "APAGON: solo la horneada"
    };
    return names[f];
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 120, quality = 0, cells = 288;
    const char *shotPath = "shot3d.png";
    float trail = 0.0f, t0 = 0.0f;
    int noblackout = 0, steady = 0, noorb = 0, neon = 0;
    int nExtra = 0, roomSel = -1, bFull = -1, bMid = 0, quiet = 0, noglows = 0;
    int extraIds[64], nExtraIds = 0; // carga F7 (alta/baja en vivo con teclas)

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
        else if (!strcmp(argv[i], "--lights") && i + 1 < argc) nExtra = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--budget") && i + 1 < argc &&
                 sscanf(argv[++i], "%d,%d", &bFull, &bMid) == 2) { }
        else if (!strcmp(argv[i], "--room") && i + 1 < argc) roomSel = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--quiet")) quiet = 1; // sin panel F1 (capturas)
        else if (!strcmp(argv[i], "--noglows")) noglows = 1; // A/B del coste GPU
        else if (!strcmp(argv[i], "--neon")) neon = 1; // FASE 3: tubo de neon (goldens)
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

    // FASE 4: los pilares son oclusores XZ (LOS del campo + vertex light F9)
    for (int i = 0; i < 4; i++)
        RL3D_CarveColumn(pilar[i][0], pilar[i][1], 1.2f, 1.2f);

    // emisor central blanco: cicla efectos (fases etiquetadas en telemetria)
    idLight = RL3D_AddTorch((Vector3){ 0, 3.0f, 0 }, 10.0f,
                          (Color){ 255, 255, 255, 255 }, 1.0f, 0.0f);
    RL3D_Get(idLight)->selfR = 0.5f; // el emisor no se hace sombra a si mismo
    RL3D_SetOwner(idLight, 1);
    RL3D_PlayStyle(idLight, RL_STYLE_NORMAL, 12.0f);

    // farolas ROJA y AZUL, fijas: sombras de colores + cruce violeta
    idRed = RL3D_AddTorch(RED_POS, 8.0f, (Color){ 255, 70, 50, 255 }, 0.9f, 0.0f);
    idBlue = RL3D_AddTorch(BLUE_POS, 8.0f, (Color){ 70, 130, 255, 255 }, 0.9f, 0.0f);

    // luz ANCLADA a la esfera: recolocada cada frame en *orbPos (attach)
    idSphere = RL3D_AddTorch((Vector3){ 0, 1.2f, 0 }, 3.5f,
                             (Color){ 140, 200, 255, 255 }, 0.5f, 0.0f);
    RL3D_Attach(idSphere, &orbPos, (Vector3){ 0, 0.2f, 0 });

    // paredes de la sala: reciben luz y sombras (charco vertical)
    for (int i = 0; i < 4; i++)
        RL3D_AddWall((Vector3){ wall[i][0], 0, wall[i][1] },
                     (Vector3){ wall[i][2], 0, wall[i][3] }, wall[i][4]);

    // antorcha ESTATICA de esquina: se hornea 1 vez, coste por frame cero
    if (neon) // FASE 3: el tubo de neon del techo (F8 lo conmuta en vivo)
        idNeon = RL3D_AddAreaLight((Vector3){ -6.0f, 3.7f, -5.5f },
                                   (Vector3){ 6.0f, 3.7f, -5.5f }, 4.5f,
                                   (Color){ 90, 220, 255, 255 }, 0.9f, 0.0f);
    idTorch = RL3D_AddTorch(torchPos, 5.0f, (Color){ 255, 150, 50, 255 }, 0.9f, 0.0f);
    RL3D_SetStatic(idTorch, true);
    RL3D_BakeStatics(); // hornea suelo + paredes (llamar tras crear todo)
    RL3D_BakeGI(0.35f); // FASE 5: 1 rebote con color horneado (coste 0/frame)
    RL3D_BakeAO(0.7f);  // FASE 4: sombras de contacto horneadas (coste 0/frame)

    // FASE 2 — prueba de carga: n luces dim repartidas por la sala (posiciones
    // deterministas; el budget decide cuales se propagan)
    for (int i = 0; i < nExtra && i < RL_MAX_LIGHTS - 4; i++) {
        Vector3 p = { -10.4f + (i % 8) * 2.95f, 2.5f, -8.0f + (i / 8) * 2.15f };
        extraIds[nExtraIds++] = RL3D_AddTorch(p, 3.0f,
                                              (Color){ 255, 220, 180, 255 }, 0.2f, 0.0f);
    }
    if (bFull >= 0) RL3D_SetLightBudget(bFull, bMid);
    if (roomSel == 0) RL3D_Room(-13.0f, -11.0f, 0.0f, 11.0f); // mitad oeste
    if (roomSel == 1) RL3D_Room(0.0f, -11.0f, 13.0f, 11.0f);  // mitad este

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
    tl.visible = !quiet; // --quiet: sin panel (capturas de oro deterministas)
    tl.unlocked = 1; // vsync manda (F2 pone cap de 60)
    snprintf(tl.extra[0], 160, "roja+azul (sombras de color) + horneada + anclada | F1");
    snprintf(tl.help, 160, "F4 glow | F5 budget | F6 sala | F7 carga | F8 neon | F9 oclu | F10 re-bake");

    Color col = { 255, 255, 255, 255 };
    int prevPhase = -1, prevSmooth = 1;
    int vtxOn = 0; // F9: oclusion del vertex light (FASE 4)
    int budgetOn = (bFull >= 0); // F5
    int neonKey = neon; // F8: 0/1
    int roomKey = (roomSel == 0) ? 1 : (roomSel == 1 ? 2 : 0); // F6: 0 -/1 O/2 E
    int f = 0;
    while (!WindowShouldClose()) {
        float t = shot ? (float)f / 60.0f + t0 : (float)GetTime() + t0;
        if (shot) RL3D_SetFixedTime(t); // captura determinista (hook de verif.)
        float ph = fmodf(t, CICLO);
        int phase = phase_of(ph);

        col = color_emisor(t);
        RL3D_Get(idLight)->color = col;

        // transiciones de fase: el estilo cambia una vez; fades en los bordes
        if (phase != prevPhase && !steady) {
            switch (phase) {
            case 0: RL3D_PlayStyle(idLight, RL_STYLE_NORMAL, 12.0f);
                    if (prevPhase == 5) {
                        RL3D_Fade(idLight, 1.0f, 2.0f);
                        RL3D_Fade(idRed, 0.9f, 1.5f); // las farolas vuelven
                        RL3D_Fade(idBlue, 0.9f, 1.5f);
                        RL3D_Fade(idSphere, 0.5f, 1.5f);
                    }
                    break;
            case 1: RL3D_PlayStyle(idLight, F_PULSO, 12.0f); break;
            case 2: RL3D_PlayStyle(idLight, F_FLUOR, 12.0f); break;
            case 3: RL3D_PlayStyle(idLight, 0, 12.0f); // vela: flicker analogico
                    RL3D_Get(idLight)->flicker = 0.25f;
                    break;
            case 4: RL3D_Get(idLight)->flicker = 0.0f;
                    RL3D_PlayStyle(idLight, F_STROBE, 12.0f); break;
            case 5: RL3D_PlayStyle(idLight, RL_STYLE_NORMAL, 12.0f);
                    if (!noblackout) {
                        RL3D_Fade(idLight, 0.0f, 1.0f);
                        RL3D_Fade(idRed, 0.0f, 1.0f); // TODO lo dinamico
                        RL3D_Fade(idBlue, 0.0f, 1.0f); // apaga: queda SOLO la
                        RL3D_Fade(idSphere, 0.0f, 1.0f); // horneada
                    }
                    break;
            }
            prevPhase = phase;
        }

        if (tl.smooth != prevSmooth) { RL3D_SetSmooth(tl.smooth); prevSmooth = tl.smooth; }

        // laboratorio en vivo (sin recompilar ni pasar parametros):
        //   F4 glows ON/OFF   F5 budget 8+8 ON/OFF   F6 sala -/oeste/este
        //   F7 carga de 60 luces ON/OFF
        if (IsKeyPressed(KEY_F4)) noglows = !noglows;
        if (IsKeyPressed(KEY_F9)) { // FASE 4: oclusion del vertex light
            vtxOn = !vtxOn;
            RL3D_SetVertexOcclusion(vtxOn);
        }
        if (IsKeyPressed(KEY_F10)) { // FASE 5.3: re-bake incremental en vivo
            torchPos = (torchPos.z < 0.0f) ? TORCH_ALT : TORCH_POS;
            RL3D_Move(idTorch, torchPos);
            RL3D_RebakeStatic(idTorch); // re-hornea SOLO la antorcha
            torch_xf();
        }
        if (IsKeyPressed(KEY_F5)) {
            budgetOn = !budgetOn;
            if (budgetOn) RL3D_SetLightBudget(8, 8);
            else RL3D_SetLightBudget(RL_MAX_LIGHTS, 0);
        }
        if (IsKeyPressed(KEY_F8)) {
            neonKey = !neonKey;
            if (neonKey && idNeon < 0)
                idNeon = RL3D_AddAreaLight((Vector3){ -6.0f, 3.7f, -5.5f },
                                           (Vector3){ 6.0f, 3.7f, -5.5f }, 4.5f,
                                           (Color){ 90, 220, 255, 255 }, 0.9f, 0.0f);
            else if (!neonKey && idNeon >= 0) {
                RL3D_RemoveLight(idNeon);
                idNeon = -1;
            }
        }
        if (IsKeyPressed(KEY_F6)) {
            roomKey = (roomKey + 1) % 3; // 0 sin sala, 1 oeste, 2 este
            if (roomKey == 1) RL3D_Room(-13.0f, -11.0f, 0.0f, 11.0f);
            else if (roomKey == 2) RL3D_Room(0.0f, -11.0f, 13.0f, 11.0f);
            else RL3D_ClearRoom();
        }
        if (IsKeyPressed(KEY_F7)) {
            if (nExtraIds > 0) {
                for (int i = 0; i < nExtraIds; i++) RL3D_RemoveLight(extraIds[i]);
                nExtraIds = 0;
            } else {
                for (int i = 0; i < 60 && nExtraIds < RL_MAX_LIGHTS - 4; i++) {
                    Vector3 p = { -10.4f + (i % 8) * 2.95f, 2.5f,
                                  -8.0f + (i / 8) * 2.15f };
                    extraIds[nExtraIds++] = RL3D_AddTorch(p, 3.0f,
                        (Color){ 255, 220, 180, 255 }, 0.2f, 0.0f);
                }
            }
        }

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
                    draw_lit(&mSphere, &matSphere, MatrixTranslate(sx, 1.0f, sz));
                if (!noglows)
                    RL3D_ApplyGlows(cam); // neon por capas aditivas
                draw_emisor(t, col);
                if (neonKey) { // el tubo de neon se ve (FASE 3)
                    Vector3 na = { -6.0f, 3.7f, -5.5f }, nb = { 6.0f, 3.7f, -5.5f };
                    DrawCylinderEx(na, nb, 0.09f, 0.09f, 8,
                                   (Color){ 190, 240, 255, 255 });
                }
            EndMode3D();
            float cpuMs = (float)(GetTime() - t0c) * 1000.0f;
            RL3DFrameStats st;
            RL3D_GetFrameStats(&st);
            float frameMs = GetFrameTime() * 1000.0f;
            snprintf(tl.extra[0], 160,
                     "fase: %s | LOD %d/%d/%d sala+%d celdas=%d",
                     name_phase(phase), st.full, st.mid, st.glow,
                     st.skippedRoom, st.splatCells);
            // desglose completo del frame en el tablon: motor por subsistema
            // y "resto" (GPU, swap/vsync). Si el resto domina, el cuello NO
            // es el motor.
            snprintf(tl.extra[1], 160,
                     "motor %.2f ms | spl %.2f som %.2f pk %.2f",
                     cpuMs, st.splatMs, st.shadowMs, st.packMs);
            snprintf(tl.extra[2], 160,
                     "sub %.2f mur %.2f glo %.2f vtx %.2f",
                     st.uploadMs, st.wallMs, st.glowMs, st.vertexMs);
            snprintf(tl.extra[3], 160,
                     "resto (GPU+vsync): %.2f ms", frameMs - cpuMs);
            snprintf(tl.extra[4], 160,
                     "F4 glow:%s F5 bud:%s F6 sala:%s F7 luz:%s F8 neon:%s F9 oclu:%s",
                     noglows ? "OFF" : "ON", budgetOn ? "8+8" : "off",
                     roomKey == 1 ? "O" : (roomKey == 2 ? "E" : "-"),
                     nExtraIds ? "60" : "off", neonKey ? "ON" : "off",
                     vtxOn ? "ON" : "off");
            RLT_Update(&tl, 1, cells);
            if (!quiet) // la version en pantalla ensucia las capturas de oro
                DrawText(RLIGHT_VERSION, W - MeasureText(RLIGHT_VERSION, 16) - 12,
                         H - 24, 16, (Color){ 210, 210, 210, 255 });
        EndDrawing();

        f++;
        if (shot && f >= frames + 30) { TakeScreenshot(shotPath); break; }
    }

    if (shot) { // telemetria del ULTIMO frame (pruebas de aceptacion FASE 2)
        RL3DFrameStats st;
        RL3D_GetFrameStats(&st);
        fprintf(stderr,
                "STATS full=%d mid=%d glow=%d roomSkip=%d cells=%d "
                "base=%.2f splat=%.2f shadow=%.2f pack=%.2f upload=%.2f "
                "wall=%.2f glow=%.2f vertex=%.2f\n",
                st.full, st.mid, st.glow, st.skippedRoom, st.splatCells,
                st.baseMs, st.splatMs, st.shadowMs, st.packMs, st.uploadMs,
                st.wallMs, st.glowMs, st.vertexMs);
    }

    RL3D_Shutdown();
    CloseWindow();
    return 0;
}
