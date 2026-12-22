// demo.c — demo de Deformacion (19): "la chapa".
// Una chapa metalica en 3D: CLIC deforma (abolladura con falloff), la
// abolladura QUEDA (plasticidad) o VUELVE (goma) segun el material.
//   CLIC      impacto en el punto bajo el cursor (rayo -> plano)
//   1/2/3     material: metal / goma / plastilina (surface types)
//   ESPACIO   aplastar la chapa (squash estilizado)
//   R         restaurar la chapa
//   F2/F3/F4  escalones de calidad
// Camara con trauma de Camara (3) por API; medicion con Telemetria (14).

#include "rldf.h"
#include "rldf_raylib.h"
#include "rlt.h"
#include "rlt_raylib.h"
#include "rlc.h"
#include "rlc_raylib.h"
#include "raylib.h"
#include "raymath.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define DEMO_VERSION "deform v0.5.0"
#define GW 40
#define GH 40

/* GetMouseRay no esta expuesto en esta build: misma matematica que rcore */
static Ray ScreenRay(Camera3D cam, Vector2 mousePos, int width, int height)
{
    Vector2 ndc = { (2.0f*mousePos.x)/width - 1.0f,
                    1.0f - (2.0f*mousePos.y)/height };
    Matrix view = MatrixLookAt(cam.position, cam.target, cam.up);
    Matrix proj = MatrixPerspective(cam.fovy*DEG2RAD,
                                    (double)width/(double)height, 0.01, 100.0);
    Vector3 nearP = Vector3Unproject((Vector3){ ndc.x, ndc.y, 0.0f }, proj, view);
    Vector3 farP  = Vector3Unproject((Vector3){ ndc.x, ndc.y, 1.0f }, proj, view);
    Vector3 dir = Vector3Normalize(Vector3Subtract(farP, nearP));
    return (Ray){ cam.position, dir };
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 240, opArg = 0, pbdArg = 0;
    const char *shotPath = "/tmp/deform_shot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--op") && i + 1 < argc) opArg = atoi(argv[++i]) & 3;
        else if (!strcmp(argv[i], "--pbd")) pbdArg = 1;
    }

    RLDF_Init(20261215u);
    RLDF_SetQuality(3);

    // la chapa: rejilla 40x40 en el plano XZ, sep 0.1 (4x4 metros)
    float verts[GW*GH][3];
    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++) {
            verts[y*GW+x][0] = (x - GW/2) * 0.1f;
            verts[y*GW+x][1] = 0.0f;
            verts[y*GW+x][2] = (y - GH/2) * 0.1f;
        }
    RLDF_Material metal = RLDF_Metal();
    int plate = RLDF_AddMesh(&verts[0][0], GW*GH, &metal);
    int pbdOn = 0;
    if (pbdArg) { RLDF_SetPBD(plate, 0.6f, 4); pbdOn = 1; }

    // camara del laboratorio: toma 3D fija con trauma en el golpe
    RLC_Init();
    RLC_SetShake(1.5f, 0.05f, 0.0f);
    float cpos[3] = { 0.0f, 2.2f, 3.2f }, ctgt[3] = { 0, 0, 0 };
    int camId = RLC_AddShot3D("chapa", cpos, ctgt, 50.0f);
    RLC_Go(camId, 0);

    RLT_Init(16.6);
    RLT_Budget("rldf_impact", 0.05f);

    InitWindow(960, 540, "ProtoLab deform — " DEMO_VERSION " (la chapa)");
    SetTargetFPS(60);
    RLTO_SetQuality(shot ? 0 : 2);

    const char *matNames[3] = { "METAL", "GOMA", "PLASTILINA" };
    int matSel = 0;
    int opSel = 0;   /* 0 none, 1 bend, 2 twist, 3 wave */
    int morphOn = 0;
    int windOn = 0;
    float lastHit[3] = { 0, 0, 0 };
    float markT = 0.0f;

    long frame = 0;
    if (opArg) {
        RLDF_OpCfg oc = { 0 };
        oc.axis = 0;
        if (opArg == 1) { oc.op = RLDF_OP_BEND;  oc.amp = 0.25f; }
        if (opArg == 2) { oc.op = RLDF_OP_TWIST; oc.amp = 0.35f; }
        if (opArg == 3) { oc.op = RLDF_OP_WAVE;  oc.amp = 0.18f;
                          oc.freq = 2.0f; oc.phase = 0.9f; }
        RLDF_SetOperator(plate, &oc);
        opSel = opArg;
    }

    Camera3D camera = { 0 };
    camera.up = (Vector3){ 0, 1, 0 };
    camera.projection = CAMERA_PERSPECTIVE;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        RLTO_Hotkeys();

        // materiales (surface types) en caliente
        if (IsKeyPressed(KEY_ONE))   { RLDF_Material m = RLDF_Metal();  RLDF_SetMaterial(plate, &m); matSel = 0; }
        if (IsKeyPressed(KEY_TWO))   { RLDF_Material m = RLDF_Rubber(); RLDF_SetMaterial(plate, &m); matSel = 1; }
        if (IsKeyPressed(KEY_THREE)) { RLDF_Material m = RLDF_Clay();   RLDF_SetMaterial(plate, &m); matSel = 2; }
        if (IsKeyPressed(KEY_SPACE)) RLDF_Squash(plate, 1, 0.6f);
        if (IsKeyPressed(KEY_B)) {
            pbdOn = !pbdOn;
            RLDF_SetPBD(plate, pbdOn ? 0.6f : 0.0f, pbdOn ? 4 : 0);
        }
        if (IsKeyPressed(KEY_R)) {
            RLDF_Shutdown();
            RLDF_Init(20261215u);
            RLDF_SetQuality(3);
            plate = RLDF_AddMesh(&verts[0][0], GW*GH, &metal);
            opSel = 0;
            RLDF_SetOperator(plate, 0);
            if (pbdOn) RLDF_SetPBD(plate, 0.6f, 4);
        }
        // operadores estilizados: C cicla NONE->BEND->TWIST->WAVE
        if (IsKeyPressed(KEY_C)) {
            opSel = (opSel + 1) & 3;
            RLDF_OpCfg oc = { 0 };
            oc.axis = 0;
            if (opSel == 1) { oc.op = RLDF_OP_BEND;  oc.amp = 0.25f; }
            if (opSel == 2) { oc.op = RLDF_OP_TWIST; oc.amp = 0.35f; }
            if (opSel == 3) { oc.op = RLDF_OP_WAVE;  oc.amp = 0.18f;
                              oc.freq = 2.0f; oc.phase = 0.0f; }
            RLDF_SetOperator(plate, opSel ? &oc : 0);
        }
        if (opSel == 3) {   // la bandera vive: fase por frame
            RLDF_OpCfg oc = { RLDF_OP_WAVE, 0, 0.18f, 2.0f, 0.0f };
            oc.phase = 3.0f * (float)frame * GetFrameTime();
            RLDF_SetOperator(plate, &oc);
        }
        // viento: V alterna calma/brisa con rafaga
        if (IsKeyPressed(KEY_V)) {
            windOn = !windOn;
            float wdir[3] = { 1.0f, 0.0f, 0.0f };
            if (windOn) RLDF_SetWind(wdir, 200.0f, 3.0f);
            else        RLDF_SetWind(0, 0.0f, 0.0f);
        }
        // morph: M alterna target (ola congelada) con peso oscilante
        if (IsKeyPressed(KEY_M)) {
            morphOn = !morphOn;
            if (morphOn) {
                static float target[GW*GH][3];
                for (int i = 0; i < GW*GH; i++) {
                    int gx = i % GW, gz = i / GW;
                    target[i][0] = verts[i][0];
                    target[i][1] = 0.8f * sinf((float)gx * 0.3f);
                    target[i][2] = verts[i][2];
                }
                RLDF_SetMorph(plate, &target[0][0], GW*GH);
            } else {
                RLDF_SetMorph(plate, 0, GW*GH);
            }
        }
        if (morphOn) RLDF_MorphWeight(plate,
            0.5f + 0.5f * sinf((float)frame * GetFrameTime() * 2.0f));
        if (IsKeyPressed(KEY_F2)) RLDF_SetQuality(0);
        if (IsKeyPressed(KEY_F3)) RLDF_SetQuality(2);
        if (IsKeyPressed(KEY_F4)) RLDF_SetQuality(3);

        // clic = impacto: rayo del raton contra el plano y=0
        if ((IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || (shot && frame == 60))) {
            Ray ray = ScreenRay(camera,
                (shot ? (Vector2){ 480, 280 } : GetMousePosition()),
                GetScreenWidth(), GetScreenHeight());
            if (fabsf(ray.direction.y) > 1e-4f) {
                float t = -ray.position.y / ray.direction.y;
                if (t > 0) {
                    lastHit[0] = ray.position.x + ray.direction.x*t;
                    lastHit[1] = 0.0f;
                    lastHit[2] = ray.position.z + ray.direction.z*t;
                    if (fabsf(lastHit[0]) < 2.2f && fabsf(lastHit[2]) < 2.2f) {
                        float dir[3] = { 0, -1, 0 };
                        { RLT_SCOPE(z, "rldf_impact");
                            RLDF_Impact(plate, lastHit, dir, 1.0f, 0.45f);
                        RLT_ENDZ(z); }
                        RLC_Trauma(0.35f);
                        markT = 0.5f;
                    }
                }
            }
        }
        markT -= GetFrameTime();

        RLT_FrameBegin();
        { RLT_SCOPE(z, "rldf_tick");
            RLDF_Tick(GetFrameTime());
            RLC_Tick(GetFrameTime());
        RLT_ENDZ(z); }

        RLT_Begin("render");
        // la capa raylib copia la transformada FINAL del nucleo de Camara
        float p[3], tg[3], fov;
        RLC_Get3D(p, tg, &fov);
        camera.position = (Vector3){ p[0], p[1], p[2] };
        camera.target   = (Vector3){ tg[0], tg[1], tg[2] };
        camera.fovy     = fov;
        BeginMode3D(camera);
            ClearBackground((Color){ 14, 13, 18, 255 });
            DrawGrid(20, 1.0f);
            Color wire = matSel == 0 ? (Color){ 150, 170, 200, 255 }
                       : matSel == 1 ? (Color){ 120, 220, 150, 255 }
                                     : (Color){ 230, 160, 90, 255 };
            RLDF_DrawGridLines3D(plate, GW, GH, wire);
            if (markT > 0)
                RLDF_DrawImpactMark(lastHit, 0.45f,
                                    (Color){ 255, 90, 70, (unsigned char)(markT*510) });
        EndMode3D();

        int cnt = 0;
        RLDF_GetVertices(plate, &cnt);
        const char *opName = opSel == 1 ? "BEND" : opSel == 2 ? "TWIST"
                           : opSel == 3 ? "WAVE" : "NINGUNO";
        DrawText(TextFormat("material: %s   op: %s (C)   viento: %s   morph: %s   verts: %d   calidad: %d   hundimiento: %.3f",
                 matNames[matSel], opName, windOn ? "ON" : "calma", morphOn ? "M" : "-", cnt, 3, RLDF_MaxDisplacement(plate)),
                 12, 12, 18, (Color){ 200, 220, 255, 255 });
        DrawText("CLIC impacto  1/2/3 material  C op  V viento  M morph  B pbd  ESPACIO aplastar  R restaurar",
                 12, 34, 16, (Color){ 150, 160, 190, 255 });
        RLTO_Draw();
        EndDrawing();
        RLT_End();

        RLT_Gauge("hundimiento_max", (double)RLDF_MaxDisplacement(plate));
        RLT_FrameEnd();
        if (shot && frame == frames - 1) TakeScreenshot(shotPath);
        frame++;
    }

    RLDF_Shutdown();
    RLC_Shutdown();
    RLT_Shutdown();
    CloseWindow();
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
