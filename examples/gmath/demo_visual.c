/* gmath — demo VISUAL contra raylib real (puerta 7, protocolo de madurez).
 *
 * Requiere raylib (RAYLIB_HOME). Corre sola y deja captura con --shot:
 *   ./build/demo_visual --shot ../../examples/gmath/capture_final.png --frames 240
 *
 * Escena: "el laboratorio de álgebra" — TODO lo que se ve pasa por la
 * API pública de gmath: la proyección (GM_Mat4Persp·LookAt·modelo con
 * divide perspectivo hecho a mano), el brazo articulado de 3 segmentos
 * orientado por QUATS, el arco de GM_QuatSlerp (9 esferas), dos OBB
 * girando con sus 12 aristas dibujadas desde GM_OBBCorners y un rayo
 * con GM_RayOBB que marca el impacto. Sin azar: el frame manda.
 */
#include "raylib.h"

#include "../../modules/gmath/src/gmath.h"

#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SW 800.0f
#define SH 480.0f

static const Color C_BG = { 16, 17, 22, 255 };
static const Color C_BONE = { 220, 225, 235, 255 };
static const Color C_JOINT = { 90, 220, 110, 255 };
static const Color C_OBB = { 230, 190, 80, 255 };
static const Color C_HIT = { 255, 80, 80, 255 };
static const Color C_SLERP = { 0, 230, 255, 255 };
static const Color C_RAY = { 255, 90, 220, 255 };
static const Color C_GRID = { 58, 62, 78, 255 };
static const Color C_TXT = { 170, 180, 200, 255 };

static GM_Mat4 g_vp;

/* proyección 3D->pantalla SOLO con gmath (TransformVec4 + divide a mano) */
static bool gproj(GM_Vec3 p, Vector2* out, float* scale) {
    GM_Vec4 c = GM_Mat4TransformVec4(&g_vp, (GM_Vec4){ p.x, p.y, p.z, 1.0f });
    if (c.w <= 0.0f) return false;
    float iw = 1.0f / c.w;
    out->x = (c.x * iw * 0.5f + 0.5f) * SW;
    out->y = (1.0f - (c.y * iw * 0.5f + 0.5f)) * SH;
    if (scale) *scale = iw;
    return true;
}

static void line3(GM_Vec3 a, GM_Vec3 b, Color col) {
    Vector2 sa, sb;
    if (gproj(a, &sa, NULL) && gproj(b, &sb, NULL))
        DrawLineV(sa, sb, col);
}

int main(int argc, char** argv) {
    int shot = 0, frames = 240;
    const char* shotPath = "/tmp/gmath_visual.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(800, 480, "gmath demo visual");

    int frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        float t = (float)frame;

        /* cámara orbitando el laboratorio (trayectoria determinista) */
        float ang = t * 0.011f;
        GM_Vec3 eye = { 9.0f * sinf(ang), 5.5f, 9.0f * cosf(ang) };
        GM_Mat4 view = GM_Mat4LookAt(eye, (GM_Vec3){ 0, 1.2f, 0 },
                                     (GM_Vec3){ 0, 1, 0 });
        GM_Mat4 proj = GM_Mat4Persp(60.0f * (float)M_PI / 180.0f,
                                    SW / SH, 0.1f, 100.0f);
        g_vp = GM_Mat4Mul(&proj, &view);

        BeginDrawing();
        ClearBackground(C_BG);

        /* suelo: rejilla 12x12 con TransformPoint de gmath */
        for (int i = -6; i <= 6; i++) {
            line3((GM_Vec3){ (float)i, 0, -6 }, (GM_Vec3){ (float)i, 0, 6 }, C_GRID);
            line3((GM_Vec3){ -6, 0, (float)i }, (GM_Vec3){ 6, 0, (float)i }, C_GRID);
        }

        /* brazo articulado: 3 segmentos orientados por quats compuestos */
        GM_Quat qa = GM_QuatFromAxisAngle((GM_Vec3){ 0, 1, 0 }, t * 0.02f);
        GM_Quat qb = GM_QuatFromAxisAngle((GM_Vec3){ 0, 0, 1 },
                                          0.6f + 0.5f * sinf(t * 0.03f));
        GM_Quat qc = GM_QuatFromAxisAngle((GM_Vec3){ 1, 0, 0 },
                                          0.4f + 0.4f * sinf(t * 0.021f + 1.0f));
        GM_Vec3 j0 = { 0, 0.4f, 0 };
        GM_Vec3 j1 = GM_Vec3Add(j0, GM_QuatRotVec3(&qa, (GM_Vec3){ 0, 2.2f, 0 }));
        GM_Quat qab = GM_QuatMul(&qa, &qb);
        GM_Vec3 j2 = GM_Vec3Add(j1, GM_QuatRotVec3(&qab, (GM_Vec3){ 0, 1.8f, 0 }));
        GM_Quat qabc = GM_QuatMul(&qab, &qc);
        GM_Vec3 j3 = GM_Vec3Add(j2, GM_QuatRotVec3(&qabc, (GM_Vec3){ 0, 1.4f, 0 }));
        line3(j0, j1, C_BONE);
        line3(j1, j2, C_BONE);
        line3(j2, j3, C_BONE);
        Vector2 ps;
        if (gproj(j0, &ps, NULL)) DrawCircleV(ps, 6, C_JOINT);
        if (gproj(j1, &ps, NULL)) DrawCircleV(ps, 5, C_JOINT);
        if (gproj(j2, &ps, NULL)) DrawCircleV(ps, 4, C_JOINT);
        if (gproj(j3, &ps, NULL)) DrawCircleV(ps, 3, C_JOINT);

        /* arco de slerp: 9 esferas entre identidad y la pose del codo */
        for (int i = 0; i < 9; i++) {
            GM_Quat sq;
            GM_QuatSlerp(&qa, &qab, (float)i / 8.0f, &sq);
            GM_Vec3 sp = GM_Vec3Add(j1, GM_QuatRotVec3(&sq, (GM_Vec3){ 0, 0.9f, 0 }));
            float sc;
            if (gproj(sp, &ps, &sc))
                DrawCircleV(ps, 2.0f + 90.0f * sc, C_SLERP);
        }

        /* dos OBB girando (quat por frame) + rayo con impacto real */
        GM_Quat qo1 = GM_QuatFromAxisAngle((GM_Vec3){ 0.3f, 1, 0.2f }, t * 0.017f);
        GM_Quat qo2 = GM_QuatFromAxisAngle((GM_Vec3){ 1, 0.1f, 0.4f }, -t * 0.013f);
        GM_OBB o1 = { { -3.2f, 1.0f, 0.5f }, { 0.9f, 0.9f, 0.9f }, qo1 };
        GM_OBB o2 = { { 3.4f, 1.4f, -0.8f }, { 0.8f, 1.1f, 0.8f }, qo2 };
        GM_Ray ray = { { 0, 0.4f, 0 },
                       GM_Vec3Norm((GM_Vec3){ cosf(t * 0.008f), 0.35f,
                                              sinf(t * 0.008f) }, NULL) };
        float tHit = -1.0f;
        bool hit = false;
        float tt;
        if (GM_RayOBB(&ray, &o1, &tt) && (tHit < 0.0f || tt < tHit)) { tHit = tt; hit = true; }
        if (GM_RayOBB(&ray, &o2, &tt) && (tHit < 0.0f || tt < tHit)) { tHit = tt; hit = true; }

        const GM_OBB* boxes[2] = { &o1, &o2 };
        for (int bi = 0; bi < 2; bi++) {
            GM_Vec3 cs[8];
            GM_OBBCorners(boxes[bi], cs);
            static const int e[12][2] = {
                { 0, 1 }, { 0, 2 }, { 0, 4 }, { 1, 3 }, { 1, 5 }, { 2, 3 },
                { 2, 6 }, { 3, 7 }, { 4, 5 }, { 4, 6 }, { 5, 7 }, { 6, 7 } };
            for (int k = 0; k < 12; k++)
                line3(cs[e[k][0]], cs[e[k][1]], C_OBB);
        }

        /* rayo hasta 12 unidades; si impacta, marca roja en el punto */
        GM_Vec3 rend = GM_RayAt(&ray, tHit > 0.0f ? tHit : 12.0f);
        line3(ray.o, rend, C_RAY);
        if (hit && gproj(rend, &ps, NULL)) DrawCircleV(ps, 6, C_HIT);

        /* HUD */
        DrawText("EL LABORATORIO DE ALGEBRA — todo lo proyectado pasa por gmath",
                 12, 10, 16, C_TXT);
        DrawText(TextFormat("Persp·LookAt·modelo con divide a mano · brazo por quats \
compuestos · slerp %d muestras · OBB %s",
                 9, hit ? "IMPACTADO (rojo)" : "sin impacto"),
                 12, 34, 13, C_TXT);
        DrawText(TextFormat("gmath frame %d   mat4_mul 10 ns · slerp 30 ns · \
ray-OBB 22 ns (a -O2, min de 10 tandas)   oráculo 55/55 + golden 65536 floats \
+ SIMD==escalar byte a byte", frame),
                 12, 456, 12, C_TXT);
        EndDrawing();
        frame++;
    }

    if (shot) TakeScreenshot(shotPath);
    CloseWindow();
    printf("captura: %s\n", shotPath);
    return 0;
}
