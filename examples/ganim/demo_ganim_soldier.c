/* ganim + gassets — VISOR DEL SOLDADO ALIGERADO (demo visual, raylib 6).
 *
 * El demo de madurez de ambos módulos: un soldado humanoid (21 huesos con
 * roles VRM) cuyo esqueleto y clips viven en un .vrm del DISCO; gassets
 * vigila el fichero (GA_HOST por mtime) y publica cada versión; el visor
 * recarga en vivo (Shutdown/Init + GAN_LoadGLB) cuando la versión cambia.
 * Render "aligerado": cada hueso es una cápsula padre→hijo colocada con la
 * pose mundial de GAN_GetWorld — sin skinning, sin mallas, la técnica de
 * la era para ver un esqueleto animado (cajas/huesos, no vértices).
 *
 * Modos:
 *   ./build/demo_ganim_solidado          interactivo (teclas en pantalla)
 *   ./build/demo_ganim_solidado --auto   secuencia scripted: fases PASS/FAIL,
 *                                        captura build/visor_soldado.png,
 *                                        EXIT 0/1
 *
 * Teclas (interactivo): 1 idle · 2 caminar · 3 saludo · Q calidad de
 * esqueleto (LOD) · R regenerar el .vrm (hot-reload en vivo) · F11 captura.
 *
 * Rutas: correr desde modules/ganim/ (el fixture va a build/soldado.vrm).
 */
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "raylib.h"
#include "raymath.h"

#include "ganim.h"
#include "ganim_glb.h"
#include "gassets.h"
#include "gassets_host.h"
#include "soldier_fixture.h"

#define FIXTURE "build/soldado.vrm"
#define CAPTURE "build/visor_soldado.png"

static int g_phases_ok, g_phases_total;

static void phase(const char* name, bool ok, const char* detalle) {
    g_phases_total++;
    printf("%s  %s  (%s)\n", ok ? "PASS" : "FAIL", name, detalle);
    if (ok) g_phases_ok++;
}

/* captura enderezada: el framebuffer de RLSW nace abajo-izquierda (quirk
 * documentado en el canal), la PNG queda volteada si se guarda directa */
static void capture(const char* path) {
    TakeScreenshot("__visor_tmp.png");
    Image img = LoadImage("__visor_tmp.png");
    if (img.data != NULL) {
        ImageFlipVertical(&img);
        ExportImage(img, path);
        UnloadImage(img);
    }
    remove("__visor_tmp.png");
}

/* ================= oráculo de píxeles de la captura ====================== */
/* No pantalla negra, fondo visible y huesos verdes presentes (el render
 * esperado EN la imagen). Tolerante al quirk BGRA del framebuffer RLSW:
 * compara cada color esperado en orden RGB y en orden BGR. */
static bool verify_capture(const char* path, char* detalle, size_t cap) {
    if (!FileExists(path)) {
        snprintf(detalle, cap, "sin captura");
        return false;
    }
    Image img = LoadImage(path);
    if (img.data == NULL) {
        snprintf(detalle, cap, "captura ilegible");
        return false;
    }
    Color background = {18, 22, 34, 255};
    Color bone = {90, 200, 120, 255};
    long nBackground = 0, nBone = 0, nDark = 0, nTotal = 0;
    for (int y = 0; y < img.height; y += 3) {
        for (int x = 0; x < img.width; x += 3) {
            Color p = GetImageColor(img, x, y);
            nTotal++;
            bool isBackground = (p.r == background.r && p.g == background.g &&
                            p.b == background.b) ||
                           (p.r == background.b && p.g == background.g &&
                            p.b == background.r);
            bool isBone = (p.r == bone.r && p.g == bone.g &&
                            p.b == bone.b) ||
                           (p.r == bone.b && p.g == bone.g &&
                            p.b == bone.r);
            if (isBackground) nBackground++;
            if (isBone) nBone++;
            if (p.r < 8 && p.g < 8 && p.b < 8) nDark++;
        }
    }
    UnloadImage(img);
    /* pantalla negra = todo oscuro; visor sano = fondo dominante y esqueleto
     * verde con presencia clara (miles de muestras de cápsulas) */
    bool ok = nDark * 20 < nTotal && nBackground > nTotal / 4 && nBone > 50;
    snprintf(detalle, cap,
             "muestras=%ld fondo=%ld hueso=%ld negro=%ld", nTotal, nBackground,
             nBone, nDark);
    return ok;
}

/* ================= visor ================================================= */

typedef struct {
    int assetId;
    uint32_t versionView;
    int reloads;
    int variante;
    GANLoadResult load;
    int sampler;
    char clipActive[32];
    bool reloadsOk;
} Visor;

static bool reload_pose(const char* path, Visor* vis) {
    GAN_Shutdown();
    GAN_Init(NULL);
    GANLoadResult r;
    if (GAN_LoadGLB(path, &r) != GAN_OK) {
        vis->load.bones = 0;
        vis->load.clips = 0;
        return false;
    }
    vis->load = r;
    vis->sampler = GAN_Play(GAN_ClipId(vis->clipActive), true, 1.0f);
    return vis->sampler >= 0;
}

static void consumir_reload(int id, uint32_t version, void* user) {
    (void)id;
    (void)version;
    (*(int*)user)++;
}

static void draw_bones(Color cCore, Color cAcc, Color cJoint) {
    int n = GAN_BoneCount();
    for (int b = 0; b < n; b++) {
        const GANTransform* w = GAN_GetWorld(b);
        if (!w) continue;
        DrawSphereEx((Vector3){w->pos.x, w->pos.y, w->pos.z}, 0.045f, 4, 6,
                     cJoint);
        int p = GAN_BoneParent(b);
        if (p < 0) continue;
        const GANTransform* wp = GAN_GetWorld(p);
        if (!wp) continue;
        Vector3 a = {wp->pos.x, wp->pos.y, wp->pos.z};
        Vector3 c = {w->pos.x, w->pos.y, w->pos.z};
        if (Vector3Length(Vector3Subtract(c, a)) < 1e-4f) continue;
        GANHumanoid rol = GAN_Humanoid(b);
        Color col = rol == GAN_H_NONE ? cAcc : cCore;
        DrawCapsule(a, c, 0.035f, 4, 4, col);
    }
}

static void hud(const Visor* vis, const char* clipPrev) {
    const GANStats* st = GAN_GetStats();
    char line[160];
    DrawText("PROTO LAB — visor del soldado aligerado (ganim + gassets)", 12,
             10, 20, RAYWHITE);
    snprintf(line, sizeof line, "asset v%u  recargas %d  variante %d",
             GA_Version(vis->assetId), vis->reloads, vis->variante);
    DrawText(line, 12, 34, 18, LIME);
    snprintf(line, sizeof line,
             "huesos %d  clips %d  clip: %s (antes %s)",
             vis->load.bones, vis->load.clips, vis->clipActive, clipPrev);
    DrawText(line, 12, 56, 18, SKYBLUE);
    snprintf(line, sizeof line, "fps %d   Tick ganim %.4f ms",
             GetFPS(), (double)st->lastTickMs);
    DrawText(line, 12, 78, 18, ORANGE);
    DrawText("1 idle  2 caminar  3 saludo  Q calidad  R regenerar .vrm  "
             "F11 captura", 12, 690, 18, GRAY);
}

int main(int argc, char** argv) {
    bool autoMode = argc > 1 && strcmp(argv[1], "--auto") == 0;
    SetTraceLogLevel(LOG_ERROR);

    mkdir("build", 0755);

    Visor vis;
    memset(&vis, 0, sizeof vis);
    strcpy(vis.clipActive, "caminar");

    GA_Init(&(GAConfig){0});
    GA_HOST_Init(&(GA_HOST_Config){0});

    if (!write_soldier(FIXTURE, vis.variante)) {
        printf("FATAL: no se pudo escribir %s\n", FIXTURE);
        return 1;
    }
    vis.assetId = GA_Id(FIXTURE);
    GA_HOST_Watch(FIXTURE);

    GAN_Init(NULL);
    if (!reload_pose(FIXTURE, &vis)) {
        printf("FATAL: carga inicial de %s falló\n", FIXTURE);
        return 1;
    }
    GA_HOST_Tick(NULL); /* primera observación del host: publica v1 */
    uint32_t v1 = GA_Version(vis.assetId);

    InitWindow(1280, 720, "ProtoLab — visor del soldado (ganim+gassets)");
    if (autoMode) SetTargetFPS(0); /* sin cap: fps REAL del render */

    Camera cam = {0};
    cam.position = (Vector3){2.6f, 1.9f, 3.4f};
    cam.target = (Vector3){0.0f, 1.0f, 0.0f};
    cam.up = (Vector3){0.0f, 1.0f, 0.0f};
    cam.fovy = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    const char* clipPrev = "-";
    double accMs = 0;
    int framesRend = 0;
    Vector3 handBefore = {0};
    bool poseAlive = false;
    bool crossOk = false;
    float jumpMax = 0.0f;
    int active_count55 = 0;
    Vector3 legVar0 = {0};

    int frame = 0;
    while (!WindowShouldClose()) {
        float dt = autoMode ? 1.0f / 60.0f : GetFrameTime();

        /* --- pipeline de recursos: vigía → publicación → recarga en vivo --- */
        uint32_t pub = 0;
        GA_HOST_Tick(&pub);
        if (pub > 0 && GA_Version(vis.assetId) != vis.versionView) {
            vis.versionView = GA_Version(vis.assetId);
            GA_DrainReloads(consumir_reload, &vis.reloads);
            clipPrev = vis.clipActive;
            if (reload_pose(FIXTURE, &vis)) vis.reloadsOk = true;
        }

        /* --- control --- */
        int pedir = -1;
        if (IsKeyPressed(KEY_ONE)) pedir = GAN_ClipId("idle");
        if (IsKeyPressed(KEY_TWO)) pedir = GAN_ClipId("caminar");
        if (IsKeyPressed(KEY_THREE)) pedir = GAN_ClipId("saludo");
        if (pedir >= 0) {
            clipPrev = vis.clipActive;
            /* CrossFade reproduce un sampler NUEVO y funde el actual; el
             * ancla (sampler de arranque) queda como salida del fade */
            if (GAN_CrossFade(vis.sampler, pedir, 0.25f, true, 1.0f) ==
                GAN_OK) {
                const char* n = pedir == GAN_ClipId("idle")
                                ? "idle"
                                    : (pedir == GAN_ClipId("caminar")
                                           ? "caminar"
                                           : "saludo");
                strcpy(vis.clipActive, n);
            }
        }
        if (IsKeyPressed(KEY_Q)) {
            GANQuality q = GAN_Quality();
            GAN_SetQuality(q == GAN_Q_FULL    ? GAN_Q_NO_FINGERS
                           : q == GAN_Q_NO_FINGERS ? GAN_Q_CORE
                                                   : GAN_Q_FULL);
        }
        if (IsKeyPressed(KEY_R) || (autoMode && frame == 150)) {
            vis.variante ^= 1;
            write_soldier(FIXTURE, vis.variante);
        }
        if (IsKeyPressed(KEY_F11)) capture(CAPTURE);

        /* --- animación: UN Tick por frame --- */
        GAN_Tick(dt);

        /* --- fases del modo --auto (scripted) --- */
        if (autoMode) {
            const GANTransform* hand = GAN_GetWorld(GAN_BoneId("rightHand"));
            if (frame == 5) {
                bool ok = v1 >= 1 && vis.load.bones == NODES_N &&
                          vis.load.clips == 3;
                char d[96];
                snprintf(d, sizeof d, "v%u bones=%d clips=%d", v1,
                         vis.load.bones, vis.load.clips);
                phase("pipeline v1 publicado por el host", ok, d);
            }
            if (frame == 10 && hand) handBefore = (Vector3){hand->pos.x,
                                                           hand->pos.y,
                                                           hand->pos.z};
            if (frame == 40 && hand) {
                Vector3 now = {hand->pos.x, hand->pos.y, hand->pos.z};
                poseAlive = Vector3Length(Vector3Subtract(now, handBefore)) >
                           0.01f;
                phase("pose animada viva (la mano se mueve)", poseAlive, "");
            }
            if (frame == 50) {
                GAN_CrossFade(vis.sampler, GAN_ClipId("saludo"), 0.25f, true,
                              1.0f);
                strcpy(vis.clipActive, "saludo");
            }
            if (frame >= 45 && frame <= 75) {
                const GANTransform* hand = GAN_GetWorld(
                    GAN_BoneId("rightHand"));
                if (hand) {
                    Vector3 now = {hand->pos.x, hand->pos.y, hand->pos.z};
                    if (frame > 45) {
                        float d = Vector3Length(Vector3Subtract(
                            now, handBefore));
                        if (d > jumpMax) jumpMax = d;
                    }
                    handBefore = now;
                }
            }
            if (frame == 55) active_count55 = 0;
            if (frame == 55 || frame == 90) {
                int active_count = 0;
                for (int s = 0; s < 8; s++)
                    if (GAN_SamplerActive(s)) active_count++;
                if (frame == 55) {
                    active_count55 = active_count;
                } else {
                    /* a mitad del fade hay 2; al morir el saliente queda 1 */
                    crossOk = active_count55 == 2 && active_count == 1 &&
                              jumpMax < 0.2f; /* el fundido NO salta */
                    char d[96];
                    snprintf(d, sizeof d,
                             "samplers mitad=%d fin=%d max salto=%.4f",
                             active_count55, active_count, (double)jumpMax);
                    phase("cross-fade a saludo sin salto", crossOk, d);
                }
            }
            if (frame == 100) {
                GAN_CrossFade(vis.sampler, GAN_ClipId("caminar"), 0.25f, true,
                              1.0f);
                strcpy(vis.clipActive, "caminar");
            }
            if (frame == 130) {
                const GANTransform* leg =
                    GAN_GetWorld(GAN_BoneId("rightFoot"));
                if (leg)
                    legVar0 = (Vector3){leg->pos.x, leg->pos.y,
                                           leg->pos.z};
            }
            if (frame == 165) {
                bool ok = GA_Version(vis.assetId) == 2 && vis.reloads >= 1 &&
                          vis.reloadsOk && vis.load.bones == NODES_N;
                char d[96];
                snprintf(d, sizeof d, "v%u recargas=%d",
                         GA_Version(vis.assetId), vis.reloads);
                phase("hot-reload: .vrm regenerado, recarga en vivo", ok, d);
            }
            if (frame == 180) {
                const GANTransform* leg =
                    GAN_GetWorld(GAN_BoneId("rightFoot"));
                bool ok = false;
                if (leg) {
                    Vector3 now = {leg->pos.x, leg->pos.y,
                                     leg->pos.z};
                    ok = Vector3Length(Vector3Subtract(now, legVar0)) >
                         0.01f;
                }
                phase("la variante 2 cambia la pose (marcha x2)", ok, "");
            }
        }

        /* --- dibujo --- */
        UpdateCamera(&cam, CAMERA_ORBITAL);
        BeginDrawing();
        ClearBackground((Color){18, 22, 34, 255});
        BeginMode3D(cam);
        DrawGrid(20, 0.5f);
        draw_bones((Color){90, 200, 120, 255}, (Color){200, 170, 90, 255},
                       (Color){230, 230, 240, 255});
        EndMode3D();
        hud(&vis, clipPrev);
        EndDrawing();

        if (frame >= 20) { /* sin calentamiento: fps REAL sostenido */
            accMs += (double)GetFrameTime() * 1000.0;
            framesRend++;
        }

        if (autoMode && frame == 300) {
            double fps = framesRend > 0 ? 1000.0 / (accMs / framesRend) : 0;
            char d[64];
            snprintf(d, sizeof d, "%.0f fps medidos en %d frames", fps,
                     framesRend);
            phase("rendimiento >= 60 fps", fps >= 60.0, d);
        }
        if (autoMode && frame == 310) {
            capture(CAPTURE);
            char detail[128];
            bool pix = verify_capture(CAPTURE, detail, sizeof detail);
            phase("captura + oracle de pixeles", pix, detail);
            break;
        }
        frame++;
    }

    CloseWindow();
    GA_HOST_Shutdown();
    GA_Shutdown();
    GAN_Shutdown();

    if (autoMode) {
        printf("\nvisor del soldado: %d/%d fases  EXIT %d\n", g_phases_ok,
               g_phases_total, g_phases_ok == g_phases_total ? 0 : 1);
        return g_phases_ok == g_phases_total ? 0 : 1;
    }
    return 0;
}
