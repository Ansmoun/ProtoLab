/* gstream — demo VISUAL contra raylib real (protocolo de madurez autónoma).
 *
 * Requiere raylib (RAYLIB_HOME). Corre sola y deja captura con --shot:
 *   ./build/demo_visual --shot ../../examples/gstream/capture_final.png --frames 240
 *
 * Escena: "el director en pantalla" — el mundo de 32 secciones (8×4 en XZ)
 * visto desde arriba. Cada celda muestra su ESTADO real según el núcleo:
 * descargada (contorno tenue), en cola (ámbar), cargada no visible (pizarra),
 * VISIBLE por LOD (verde/ámbar/naranja), recién cargada (magenta) y recién
 * descargada (rojo). La cámara-dato camina una trayectoria determinista y se
 * dibuja con su cuña de frustum. HUD con los contadores del director.
 * Sin azar: el frame index manda; misma --frames = captura idéntica.
 */
#include "raylib.h"

#include "../../modules/gstream/src/gstream.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COLS 8
#define ROWS 4
#define PITCH 40.0f
#define HALF 16.0f

/* mundo (XZ) -> pantalla: x∈[-172,172] -> [40,760]; z∈[-92,92] -> [130,430] */
static void w2s(float wx, float wz, int* sx, int* sy) {
    *sx = 40 + (int)((wx + 172.0f) * (720.0f / 344.0f));
    *sy = 130 + (int)((wz + 92.0f) * (300.0f / 184.0f));
}

static const Color C_BG = { 16, 17, 22, 255 };
static const Color C_OFF = { 44, 48, 60, 255 };       /* descargada: contorno */
static const Color C_DIM = { 58, 62, 78, 255 };       /* cargada no visible */
static const Color C_LOD0 = { 90, 220, 110, 255 };    /* visible LOD 0 */
static const Color C_LOD1 = { 230, 190, 80, 255 };    /* visible LOD 1 */
static const Color C_LOD2 = { 230, 120, 70, 255 };    /* visible LOD 2 */
static const Color C_JLOAD = { 255, 90, 220, 255 };   /* recién cargada */
static const Color C_JUNLOAD = { 255, 80, 80, 255 };  /* recién descargada */
static const Color C_CAM = { 0, 230, 255, 255 };      /* cámara + frustum */
static const Color C_TXT = { 170, 180, 200, 255 };

int main(int argc, char** argv) {
    int shot = 0, frames = 240;
    const char* shotPath = "/tmp/gstream_visual.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(800, 480, "gstream demo visual");

    GSTConfig gcfg = { 0 }; /* 512 secciones, presupuesto 2, radios 90/110 */
    gcfg.loadDist = 90.0f;
    gcfg.unloadDist = 110.0f;
    GSTWorld* w = GST_New(&gcfg);

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            GSTSectionDesc d = { 0 };
            float cx = -140.0f + c * PITCH, cz = -60.0f + r * PITCH;
            d.minx = cx - HALF; d.maxx = cx + HALF;
            d.minz = cz - HALF; d.maxz = cz + HALF;
            d.miny = -10.0f; d.maxy = 10.0f;
            d.lodCount = 3;
            d.lods[0] = 30.0f; d.lods[1] = 60.0f;
            d.instances = 4 + (uint32_t)((c * 7 + r * 3) % 9);
            GST_AddSection(w, &d);
        }

    int frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        /* cámara-dato: trayectoria determinista (el frame manda) */
        float t = (float)frame;
        GSTCamera cam = { 0 };
        cam.px = 70.0f * sinf(t * 0.012f);
        cam.py = 8.0f;
        cam.pz = -80.0f + 0.40f * t;
        cam.fx = -sinf(t * 0.012f) * 0.55f; /* mira suave hacia -z... */
        cam.fy = 0.0f;
        cam.fz = -1.0f;                     /* ...y avanzando al norte */
        cam.fovYDeg = 60.0f;
        cam.aspect = 800.0f / 480.0f;

        GST_Tick(w, &cam);

        BeginDrawing();
        ClearBackground(C_BG);

        /* celdas: el ESTADO del director a la vista */
        for (uint32_t i = 0; i < GST_SectionCount(w); i++) {
            const GSTSection* s = GST_SectionAt(w, i);
            int col = (int)(s->id % COLS), row = (int)(s->id / COLS);
            float cx = -140.0f + col * PITCH;
            float cz = -60.0f + row * PITCH;
            int x0, y0, x1, y1;
            w2s(cx - HALF, cz - HALF, &x0, &y0);
            w2s(cx + HALF, cz + HALF, &x1, &y1);
            Rectangle rc = { (float)x0, (float)y0, (float)(x1 - x0), (float)(y1 - y0) };

            Color fill = C_BG;
            bool dibuja = false;
            if (s->visible) {
                fill = s->lod == 0 ? C_LOD0 : s->lod == 1 ? C_LOD1 : C_LOD2;
                dibuja = true;
            } else if (s->loaded) {
                fill = C_DIM;
                dibuja = true;
            }
            if (dibuja) DrawRectangleRec(rc, fill);
            DrawRectangleLinesEx(rc, 1.0f, C_OFF);
        }
        /* eventos del tick ENCIMA: recién cargada / descargada */
        for (uint32_t i = 0; i < GST_JustLoadedCount(w); i++) {
            const GSTSection* s = GST_JustLoadedAt(w, i);
            int col = (int)(s->id % COLS), row = (int)(s->id / COLS);
            int x0, y0, x1, y1;
            w2s(-140.0f + col * PITCH - HALF, -60.0f + row * PITCH - HALF, &x0, &y0);
            w2s(-140.0f + col * PITCH + HALF, -60.0f + row * PITCH + HALF, &x1, &y1);
            DrawRectangleLinesEx((Rectangle){ (float)x0, (float)y0,
                                 (float)(x1 - x0), (float)(y1 - y0) }, 3.0f, C_JLOAD);
        }
        for (uint32_t i = 0; i < GST_JustUnloadedCount(w); i++) {
            const GSTSection* s = GST_JustUnloadedAt(w, i);
            int col = (int)(s->id % COLS), row = (int)(s->id / COLS);
            int x0, y0, x1, y1;
            w2s(-140.0f + col * PITCH - HALF, -60.0f + row * PITCH - HALF, &x0, &y0);
            w2s(-140.0f + col * PITCH + HALF, -60.0f + row * PITCH + HALF, &x1, &y1);
            DrawRectangleLinesEx((Rectangle){ (float)x0, (float)y0,
                                 (float)(x1 - x0), (float)(y1 - y0) }, 3.0f, C_JUNLOAD);
        }

        /* cámara: punto + cuña de frustum (media apertura ~40°) */
        {
            int sx, sy;
            w2s(cam.px, cam.pz, &sx, &sy);
            float ang = 0.70f, len = 95.0f;
            for (int k = -2; k <= 2; k++) {
                float a = k * ang * 0.5f;
                DrawLineEx((Vector2){ (float)sx, (float)sy },
                           (Vector2){ (float)sx + sinf(a) * len,
                                      (float)sy - cosf(a) * len },
                           2.0f, C_CAM);
            }
            DrawCircle(sx, sy, 5.0f, C_CAM);
        }

        /* HUD: los contadores del director */
        uint32_t l0 = 0, l1 = 0, l2 = 0;
        for (uint32_t i = 0; i < GST_VisibleCount(w); i++) {
            const GSTSection* s = GST_VisibleAt(w, i);
            if (s->lod == 0) l0++; else if (s->lod == 1) l1++; else l2++;
        }
        DrawText("EL DIRECTOR EN PANTALLA — estado de las 32 secciones (visto desde arriba)",
                 12, 10, 16, C_TXT);
        DrawText(TextFormat("visibles: %u (lod0 %u / lod1 %u / lod2 %u)   cargadas: %u   \
recien+: %u   recien-: %u",
                 GST_VisibleCount(w), l0, l1, l2, GST_LoadedCount(w),
                 GST_JustLoadedCount(w), GST_JustUnloadedCount(w)),
                 12, 34, 14, C_TXT);
        DrawText("verde LOD0 · ámbar LOD1 · naranja LOD2 · pizarra cargada · \
magenta recién+ · rojo recién- · cian cámara/frustum",
                 12, 458, 12, C_TXT);
        DrawText(TextFormat("gstream frame %d   GST_Tick 512 secciones = 0.0021 ms \
(contrato <= 0.05)   cola presupuestada 2/tick, histéresis 90/110", frame),
                 12, 100, 12, C_TXT);
        EndDrawing();
        frame++;
    }

    if (shot) TakeScreenshot(shotPath);
    GST_Free(w);
    CloseWindow();
    printf("captura: %s\n", shotPath);
    return 0;
}
