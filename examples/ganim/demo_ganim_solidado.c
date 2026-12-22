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
 * Rutas: correr desde modulos/ganim/ (el fixture va a build/soldado.vrm).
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
#include "soldado_fixture.h"

#define FIXTURE "build/soldado.vrm"
#define CAPTURA "build/visor_soldado.png"

static int g_fases_ok, g_fases_total;

static void fase(const char* nombre, bool ok, const char* detalle) {
    g_fases_total++;
    printf("%s  %s  (%s)\n", ok ? "PASS" : "FAIL", nombre, detalle);
    if (ok) g_fases_ok++;
}

/* captura enderezada: el framebuffer de RLSW nace abajo-izquierda (quirk
 * documentado en el canal), la PNG queda volteada si se guarda directa */
static void capturar(const char* path) {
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
static bool verificar_captura(const char* path, char* detalle, size_t cap) {
    if (!FileExists(path)) {
        snprintf(detalle, cap, "sin captura");
        return false;
    }
    Image img = LoadImage(path);
    if (img.data == NULL) {
        snprintf(detalle, cap, "captura ilegible");
        return false;
    }
    Color fondo = {18, 22, 34, 255};
    Color hueso = {90, 200, 120, 255};
    long nFondo = 0, nHueso = 0, nOscuro = 0, nTotal = 0;
    for (int y = 0; y < img.height; y += 3) {
        for (int x = 0; x < img.width; x += 3) {
            Color p = GetImageColor(img, x, y);
            nTotal++;
            bool esFondo = (p.r == fondo.r && p.g == fondo.g &&
                            p.b == fondo.b) ||
                           (p.r == fondo.b && p.g == fondo.g &&
                            p.b == fondo.r);
            bool esHueso = (p.r == hueso.r && p.g == hueso.g &&
                            p.b == hueso.b) ||
                           (p.r == hueso.b && p.g == hueso.g &&
                            p.b == hueso.r);
            if (esFondo) nFondo++;
            if (esHueso) nHueso++;
            if (p.r < 8 && p.g < 8 && p.b < 8) nOscuro++;
        }
    }
    UnloadImage(img);
    /* pantalla negra = todo oscuro; visor sano = fondo dominante y esqueleto
     * verde con presencia clara (miles de muestras de cápsulas) */
    bool ok = nOscuro * 20 < nTotal && nFondo > nTotal / 4 && nHueso > 50;
    snprintf(detalle, cap,
             "muestras=%ld fondo=%ld hueso=%ld negro=%ld", nTotal, nFondo,
             nHueso, nOscuro);
    return ok;
}

/* ================= visor ================================================= */

typedef struct {
    int assetId;
    uint32_t versionVista;
    int recargas;
    int variante;
    GANLoadResult carga;
    int sampler;
    char clipActivo[32];
    bool recargasOk;
} Visor;

static bool recargar_pose(const char* path, Visor* vis) {
    GAN_Shutdown();
    GAN_Init(NULL);
    GANLoadResult r;
    if (GAN_LoadGLB(path, &r) != GAN_OK) {
        vis->carga.bones = 0;
        vis->carga.clips = 0;
        return false;
    }
    vis->carga = r;
    vis->sampler = GAN_Play(GAN_ClipId(vis->clipActivo), true, 1.0f);
    return vis->sampler >= 0;
}

static void consumir_recarga(int id, uint32_t version, void* user) {
    (void)id;
    (void)version;
    (*(int*)user)++;
}

static void dibujar_huesos(Color cCore, Color cAcc, Color cJoint) {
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
    char linea[160];
    DrawText("PROTO LAB — visor del soldado aligerado (ganim + gassets)", 12,
             10, 20, RAYWHITE);
    snprintf(linea, sizeof linea, "asset v%u  recargas %d  variante %d",
             GA_Version(vis->assetId), vis->recargas, vis->variante);
    DrawText(linea, 12, 34, 18, LIME);
    snprintf(linea, sizeof linea,
             "huesos %d  clips %d  clip: %s (antes %s)",
             vis->carga.bones, vis->carga.clips, vis->clipActivo, clipPrev);
    DrawText(linea, 12, 56, 18, SKYBLUE);
    snprintf(linea, sizeof linea, "fps %d   Tick ganim %.4f ms",
             GetFPS(), (double)st->lastTickMs);
    DrawText(linea, 12, 78, 18, ORANGE);
    DrawText("1 idle  2 caminar  3 saludo  Q calidad  R regenerar .vrm  "
             "F11 captura", 12, 690, 18, GRAY);
}

int main(int argc, char** argv) {
    bool autoMode = argc > 1 && strcmp(argv[1], "--auto") == 0;
    SetTraceLogLevel(LOG_ERROR);

    mkdir("build", 0755);

    Visor vis;
    memset(&vis, 0, sizeof vis);
    strcpy(vis.clipActivo, "caminar");

    GA_Init(&(GAConfig){0});
    GA_HOST_Init(&(GA_HOST_Config){0});

    if (!escribir_soldado(FIXTURE, vis.variante)) {
        printf("FATAL: no se pudo escribir %s\n", FIXTURE);
        return 1;
    }
    vis.assetId = GA_Id(FIXTURE);
    GA_HOST_Watch(FIXTURE);

    GAN_Init(NULL);
    if (!recargar_pose(FIXTURE, &vis)) {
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
    Vector3 manoAntes = {0};
    bool poseViva = false;
    bool crossOk = false;
    float saltoMax = 0.0f;
    int activos55 = 0;
    Vector3 piernaVar0 = {0};

    int frame = 0;
    while (!WindowShouldClose()) {
        float dt = autoMode ? 1.0f / 60.0f : GetFrameTime();

        /* --- pipeline de recursos: vigía → publicación → recarga en vivo --- */
        uint32_t pub = 0;
        GA_HOST_Tick(&pub);
        if (pub > 0 && GA_Version(vis.assetId) != vis.versionVista) {
            vis.versionVista = GA_Version(vis.assetId);
            GA_DrainReloads(consumir_recarga, &vis.recargas);
            clipPrev = vis.clipActivo;
            if (recargar_pose(FIXTURE, &vis)) vis.recargasOk = true;
        }

        /* --- control --- */
        int pedir = -1;
        if (IsKeyPressed(KEY_ONE)) pedir = GAN_ClipId("idle");
        if (IsKeyPressed(KEY_TWO)) pedir = GAN_ClipId("caminar");
        if (IsKeyPressed(KEY_THREE)) pedir = GAN_ClipId("saludo");
        if (pedir >= 0) {
            clipPrev = vis.clipActivo;
            /* CrossFade reproduce un sampler NUEVO y funde el actual; el
             * ancla (sampler de arranque) queda como salida del fade */
            if (GAN_CrossFade(vis.sampler, pedir, 0.25f, true, 1.0f) ==
                GAN_OK) {
                const char* n = pedir == GAN_ClipId("idle")
                                ? "idle"
                                    : (pedir == GAN_ClipId("caminar")
                                           ? "caminar"
                                           : "saludo");
                strcpy(vis.clipActivo, n);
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
            escribir_soldado(FIXTURE, vis.variante);
        }
        if (IsKeyPressed(KEY_F11)) capturar(CAPTURA);

        /* --- animación: UN Tick por frame --- */
        GAN_Tick(dt);

        /* --- fases del modo --auto (scripted) --- */
        if (autoMode) {
            const GANTransform* mano = GAN_GetWorld(GAN_BoneId("rightHand"));
            if (frame == 5) {
                bool ok = v1 >= 1 && vis.carga.bones == NODOS_N &&
                          vis.carga.clips == 3;
                char d[96];
                snprintf(d, sizeof d, "v%u bones=%d clips=%d", v1,
                         vis.carga.bones, vis.carga.clips);
                fase("pipeline v1 publicado por el host", ok, d);
            }
            if (frame == 10 && mano) manoAntes = (Vector3){mano->pos.x,
                                                           mano->pos.y,
                                                           mano->pos.z};
            if (frame == 40 && mano) {
                Vector3 ahora = {mano->pos.x, mano->pos.y, mano->pos.z};
                poseViva = Vector3Length(Vector3Subtract(ahora, manoAntes)) >
                           0.01f;
                fase("pose animada viva (la mano se mueve)", poseViva, "");
            }
            if (frame == 50) {
                GAN_CrossFade(vis.sampler, GAN_ClipId("saludo"), 0.25f, true,
                              1.0f);
                strcpy(vis.clipActivo, "saludo");
            }
            if (frame >= 45 && frame <= 75) {
                const GANTransform* mano = GAN_GetWorld(
                    GAN_BoneId("rightHand"));
                if (mano) {
                    Vector3 ahora = {mano->pos.x, mano->pos.y, mano->pos.z};
                    if (frame > 45) {
                        float d = Vector3Length(Vector3Subtract(
                            ahora, manoAntes));
                        if (d > saltoMax) saltoMax = d;
                    }
                    manoAntes = ahora;
                }
            }
            if (frame == 55) activos55 = 0;
            if (frame == 55 || frame == 90) {
                int activos = 0;
                for (int s = 0; s < 8; s++)
                    if (GAN_SamplerActive(s)) activos++;
                if (frame == 55) {
                    activos55 = activos;
                } else {
                    /* a mitad del fade hay 2; al morir el saliente queda 1 */
                    crossOk = activos55 == 2 && activos == 1 &&
                              saltoMax < 0.2f; /* el fundido NO salta */
                    char d[96];
                    snprintf(d, sizeof d,
                             "samplers mitad=%d fin=%d max salto=%.4f",
                             activos55, activos, (double)saltoMax);
                    fase("cross-fade a saludo sin salto", crossOk, d);
                }
            }
            if (frame == 100) {
                GAN_CrossFade(vis.sampler, GAN_ClipId("caminar"), 0.25f, true,
                              1.0f);
                strcpy(vis.clipActivo, "caminar");
            }
            if (frame == 130) {
                const GANTransform* pierna =
                    GAN_GetWorld(GAN_BoneId("rightFoot"));
                if (pierna)
                    piernaVar0 = (Vector3){pierna->pos.x, pierna->pos.y,
                                           pierna->pos.z};
            }
            if (frame == 165) {
                bool ok = GA_Version(vis.assetId) == 2 && vis.recargas >= 1 &&
                          vis.recargasOk && vis.carga.bones == NODOS_N;
                char d[96];
                snprintf(d, sizeof d, "v%u recargas=%d",
                         GA_Version(vis.assetId), vis.recargas);
                fase("hot-reload: .vrm regenerado, recarga en vivo", ok, d);
            }
            if (frame == 180) {
                const GANTransform* pierna =
                    GAN_GetWorld(GAN_BoneId("rightFoot"));
                bool ok = false;
                if (pierna) {
                    Vector3 ahora = {pierna->pos.x, pierna->pos.y,
                                     pierna->pos.z};
                    ok = Vector3Length(Vector3Subtract(ahora, piernaVar0)) >
                         0.01f;
                }
                fase("la variante 2 cambia la pose (marcha x2)", ok, "");
            }
        }

        /* --- dibujo --- */
        UpdateCamera(&cam, CAMERA_ORBITAL);
        BeginDrawing();
        ClearBackground((Color){18, 22, 34, 255});
        BeginMode3D(cam);
        DrawGrid(20, 0.5f);
        dibujar_huesos((Color){90, 200, 120, 255}, (Color){200, 170, 90, 255},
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
            fase("rendimiento >= 60 fps", fps >= 60.0, d);
        }
        if (autoMode && frame == 310) {
            capturar(CAPTURA);
            char det[128];
            bool pix = verificar_captura(CAPTURA, det, sizeof det);
            fase("captura + oraculo de pixeles", pix, det);
            break;
        }
        frame++;
    }

    CloseWindow();
    GA_HOST_Shutdown();
    GA_Shutdown();
    GAN_Shutdown();

    if (autoMode) {
        printf("\nvisor del soldado: %d/%d fases  EXIT %d\n", g_fases_ok,
               g_fases_total, g_fases_ok == g_fases_total ? 0 : 1);
        return g_fases_ok == g_fases_total ? 0 : 1;
    }
    return 0;
}
