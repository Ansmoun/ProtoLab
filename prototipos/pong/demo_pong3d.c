/* demo_pong3d — Pong Neón 3D: la MISMA lógica de pong_core con presentación
 * 3D. Añade respecto a la 2D: tomas 3D de camera (con handheld y blend
 * cenital al anotar), anillo de terreno de representa3d, partículas como
 * billboards-cubo y banner proyectado con el canvas 3D de gui.
 */
#include "raylib.h"
#include "raymath.h"

#include "../src/pong_core.h"
#include "ginput.h"
#include "ginput_raylib.h"
#include "gui.h"
#include "rla.h"
#include "rla_raylib.h"
#include "rlpt.h"
#include "rlc.h"
#include "rlc_raylib.h"
#include "rlp.h"
#include "rlp_raylib.h"
#include "rlt.h"
#include "rlt_raylib.h"
#include "rltx.h"
#include "gui.h"
#include "ganchos.h"
#include "rlia.h"
#include "rlpg.h"
#include "rlr3.h"
#include "rlight_core.h"
#include "rlight3d.h"
#include "garena.h"
#include "garena_raylib.h"
#include "gscene.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ANCHO 1280
#define ALTO 800
#define ESCALA 0.0125f          /* px de mundo 2D -> unidades 3D */

static Sound sonidos[8];
static volatile bool audioListo = false;
static int curW = ANCHO, curH = ALTO;
static const char* const rutasSonido[8] = {
    "assets/pala.wav", "assets/muro.wav", "assets/punto.wav",
    "assets/powerup.wav", "assets/victoria.wav", "assets/obstaculo.wav",
    "assets/portal.wav", "assets/musica.wav"
};

static void nota(const char* linea) { printf("[pong3d] %s\n", linea); }

static void aplicar_sonido(int voz, int idx, float x, float y)
{
    (void)x; (void)y;
    if (voz < 0 || idx < 0 || idx > 7) return;
    if (!audioListo) return;
    RLAB_Bind(voz, sonidos[idx]);
    RLAB_Play(voz);
}

/* 2D del juego -> 3D */
static Vector3 a3(float x, float y, float z)
{
    return (Vector3){ (x - PONG_CAMPO_W * 0.5f) * ESCALA, z,
                      (y - PONG_CAMPO_H * 0.5f) * ESCALA };
}

static GarenaWorld pong_ga_world;
static GARaylibRenderer pong_ga_renderer;
static GSCWorld pong_scene;
static GarenaEntity pong_ball_entity, pong_left_entity, pong_right_entity;
static GSCNodeId pong_ball_node, pong_left_node, pong_right_node;
static bool pong_procedural_ready = false;

static void pong_procedural_init(void)
{
    if (GARENA_Init(&pong_ga_world) != GARENA_OK || GARaylibInit(&pong_ga_renderer) != 0) return;
    GSCConfig config = { 0 };
    if (GSC_Init(&pong_scene, &config) != GSC_OK) return;
    GarenaShapeDef shape;
    memset(&shape, 0, sizeof shape);
    shape.scale = (GM_Vec3){ 1.0f, 1.0f, 1.0f };
    shape.shape = GARENA_SHAPE_SPHERE;
    shape.color = 0xffffffffu;
    pong_ball_entity = GARENA_SpawnShape(&pong_ga_world, &shape);
    shape.shape = GARENA_SHAPE_BOX;
    shape.color = 0x40e0ffffu;
    pong_left_entity = GARENA_SpawnShape(&pong_ga_world, &shape);
    shape.color = 0xff40c0ffu;
    pong_right_entity = GARENA_SpawnShape(&pong_ga_world, &shape);
    if (pong_ball_entity == GARENA_INVALID_ENTITY || pong_left_entity == GARENA_INVALID_ENTITY ||
        pong_right_entity == GARENA_INVALID_ENTITY) return;
    GSCNodeDef node;
    memset(&node, 0, sizeof node);
    node.flags = GSC_NODE_VISIBLE;
    node.local.rot = GM_QuatIdentity();
    node.local.scale = (GM_Vec3){ 1.0f, 1.0f, 1.0f };
    node.name = "pong.bola";
    pong_ball_node = GSC_AddNode(&pong_scene, &node);
    node.name = "pong.pala_izq";
    pong_left_node = GSC_AddNode(&pong_scene, &node);
    node.name = "pong.pala_der";
    pong_right_node = GSC_AddNode(&pong_scene, &node);
    if (pong_ball_node == GSC_INVALID_NODE || pong_left_node == GSC_INVALID_NODE ||
        pong_right_node == GSC_INVALID_NODE) return;
    pong_procedural_ready = GSC_Resolve(&pong_scene) == GSC_OK;
}

static void pong_procedural_node(GSCNodeId node, GarenaEntity entity, Vector3 position,
                                 Vector3 scale)
{
    GSCTransform transform;
    memset(&transform, 0, sizeof transform);
    transform.pos = (GM_Vec3){ position.x, position.y, position.z };
    transform.rot = GM_QuatIdentity();
    transform.scale = (GM_Vec3){ scale.x, scale.y, scale.z };
    (void)GSC_SetLocal(&pong_scene, node, &transform);
    (void)GSC_Resolve(&pong_scene);
    if (GSC_GetWorld(&pong_scene, node, &transform) != GSC_OK) return;
    (void)GARENA_SetTransform(&pong_ga_world, entity, transform.pos, transform.rot, transform.scale);
}

static void pong_procedural_sync(void)
{
    if (!pong_procedural_ready) return;
    pong_procedural_node(pong_ball_node, pong_ball_entity,
                         a3(P.bola.x, P.bola.y, 0.42f),
                         (Vector3){ 0.17f, 0.17f, 0.17f });
    pong_procedural_node(pong_left_node, pong_left_entity,
                         a3(P.izq.x, P.izq.y, 0.42f),
                         (Vector3){ P.izq.w * ESCALA * 0.5f, 0.25f, P.izq.h * ESCALA * 0.5f });
    pong_procedural_node(pong_right_node, pong_right_entity,
                         a3(P.der.x, P.der.y, 0.42f),
                         (Vector3){ P.der.w * ESCALA * 0.5f, 0.25f, P.der.h * ESCALA * 0.5f });
}

static void pong_procedural_draw(void)
{
    if (!pong_procedural_ready) return;
    GARaylibDrawEntity(&pong_ga_renderer, &pong_ga_world, pong_ball_entity);
    GARaylibDrawEntity(&pong_ga_renderer, &pong_ga_world, pong_left_entity);
    GARaylibDrawEntity(&pong_ga_renderer, &pong_ga_world, pong_right_entity);
}

static void pong_procedural_shutdown(void)
{
    GSC_Shutdown(&pong_scene);
    GARaylibShutdown(&pong_ga_renderer);
    GARENA_Shutdown(&pong_ga_world);
    pong_procedural_ready = false;
}

/* --- terreno de representa3d --------------------------------------------- */
static Mesh terrenoMesh;
static bool terrenoListo = false;

static void terreno_init(void)
{
    enum { G = 96 };
    static float heights[G * G];
    float gs = 0.5f, centro = (G - 1) * gs * 0.5f;
    for (int j = 0; j < G; j++) {
        for (int i = 0; i < G; i++) {
            float x = i * gs - centro, z = j * gs - centro;
            float dx = fabsf(x) - 8.5f, dz = fabsf(z) - 5.5f;
            float d = fmaxf(fmaxf(dx, dz), 0.0f);
            float fade = d / 9.0f;
            if (fade > 1.0f) fade = 1.0f;
            fade = fade * fade * (3.0f - 2.0f * fade);
            heights[j * G + i] = RLPG_Fbm2(991u, x * 0.16f, z * 0.16f, 4, 0.5f) * 1.5f * fade;
        }
    }
    RLR3_TerrainCfg cfg = { 1.0f, gs, 1, -centro, -centro };
    int mesh = RLR3_TerrainFromHeight(heights, G, G, &cfg);
    if (mesh < 0) return;

    int nv = 0, ni = 0;
    const float* verts = RLR3_MeshVerts(mesh, &nv);
    const float* norms = RLR3_MeshNormals(mesh);
    const uint32_t* idx = NULL;
    ni = RLR3_MeshIndices(mesh, &idx);
    if (!verts || !norms || ni <= 0 || !idx) return;

    terrenoMesh.vertexCount = nv;
    terrenoMesh.triangleCount = ni / 3;
    terrenoMesh.vertices = malloc((size_t)nv * 3 * sizeof(float));
    terrenoMesh.normals = malloc((size_t)nv * 3 * sizeof(float));
    terrenoMesh.indices = malloc((size_t)ni * sizeof(unsigned short));
    if (!terrenoMesh.vertices || !terrenoMesh.normals || !terrenoMesh.indices) return;
    memcpy(terrenoMesh.vertices, verts, (size_t)nv * 3 * sizeof(float));
    memcpy(terrenoMesh.normals, norms, (size_t)nv * 3 * sizeof(float));
    for (int i = 0; i < ni; i++) terrenoMesh.indices[i] = (unsigned short)idx[i];
    UploadMesh(&terrenoMesh, false);
    terrenoListo = true;
}

/* --- render --------------------------------------------------------------- */
static Color neon(float r, float g, float b, float a)
{
    return (Color){ (unsigned char)(r * 255.0f), (unsigned char)(g * 255.0f),
                    (unsigned char)(b * 255.0f), (unsigned char)(a * 255.0f) };
}

static Color power_color(PongPowerup t)
{
    switch (t) {
        case PONG_PW_CRECER: return neon(0.35f, 1.0f, 0.55f, 1.0f);
        case PONG_PW_RAPIDA: return neon(1.0f, 0.75f, 0.25f, 1.0f);
        case PONG_PW_CURVA: return neon(0.85f, 0.4f, 1.0f, 1.0f);
        default: return WHITE;
    }
}

static Rectangle r2(GUIRect r) { return (Rectangle){ r.x, r.y, r.w, r.h }; }

static void texto_centrado(Rectangle r, const char* s, int tam, Color c)
{
    Vector2 m = MeasureTextEx(GetFontDefault(), s, (float)tam, 1.0f);
    DrawText(s, (int)(r.x + r.width * 0.5f - m.x * 0.5f),
             (int)(r.y + r.height * 0.5f - m.y * 0.5f), tam, c);
}

/* --- estadio con rlight3d (torres + luz de bola + flash por punto) ------- */
static int luzBola = -1, luzPunto = -1;
static Vector3 trackBola;
static float flashT = 0.0f;
static int ultimosPuntos = 0;

static void estadio_init(void)
{
    RL3D_Init(-30.0f, -30.0f, 30.0f, 30.0f, 96, (Color){ 26, 28, 44, 255 });
    RL3D_SetVeil(0.30f);
    RL3D_SetQuality(0);
    /* cuatro torres: dos cian (lado izq) y dos magenta (lado der) */
    static const Vector3 tp[4] = {
        { -10.5f, 0, -6.5f }, { -10.5f, 0, 6.5f },
        {  10.5f, 0, -6.5f }, {  10.5f, 0, 6.5f }
    };
    Color cols[4] = {
        { 80, 200, 255, 255 }, { 80, 200, 255, 255 },
        { 255, 110, 190, 255 }, { 255, 110, 190, 255 }
    };
    for (int i = 0; i < 4; i++) {
        RL3D_CarveColumn(tp[i].x, tp[i].z, 0.5f, 0.5f);
        int id = RL3D_AddLight(tp[i], 8.5f, cols[i], 1.15f);
        RL3D_SetStatic(id, true);
    }
    RL3D_BakeStatics();
    RL3D_BakeAO(0.6f);
    trackBola = (Vector3){ 0.0f, 0.45f, 0.0f };
    luzBola = RL3D_AddLight(trackBola, 4.0f, (Color){ 150, 220, 255, 255 }, 0.85f);
    RL3D_Attach(luzBola, &trackBola, (Vector3){ 0, 0, 0 });
    luzPunto = RL3D_AddLight((Vector3){ 0, 0, 0 }, 18.0f,
                             (Color){ 255, 240, 170, 255 }, 0.0f);
}

static void estadio_frame(void)
{
    trackBola = a3(P.bola.x, P.bola.y, 0.45f);
    int total = P.puntosI + P.puntosD;
    if (total != ultimosPuntos) {
        ultimosPuntos = total;
        flashT = 1.3f;
        RL3D_Fade(luzPunto, 2.6f, 0.06f);
    }
    if (flashT > 0.0f) {
        flashT -= GetFrameTime();
        if (flashT <= 0.0f) RL3D_Fade(luzPunto, 0.0f, 0.9f);
    }
}

static void estadio_occlusor(void)
{
    RL3D_ClearOccluders();
    RL3D_CarveColumn(-10.5f, -6.5f, 0.5f, 0.5f);
    RL3D_CarveColumn(-10.5f,  6.5f, 0.5f, 0.5f);
    RL3D_CarveColumn( 10.5f, -6.5f, 0.5f, 0.5f);
    RL3D_CarveColumn( 10.5f,  6.5f, 0.5f, 0.5f);
    for (int i = 0; i < PONG_MurosN(); i++) {
        float mx, my, mw, mh;
        PONG_Muro(i, &mx, &my, &mw, &mh);
        RL3D_CarveColumn((mx - PONG_CAMPO_W * 0.5f) * ESCALA,
                         (my - PONG_CAMPO_H * 0.5f) * ESCALA,
                         mw * ESCALA, mh * ESCALA);
    }
    for (int i = 0; i < PONG_ObstaculosN(); i++) {
        if (PONG_ObstaculoEstado(i) != PONG_OBS_VIVA) continue;
        float ox, oy, ow, oh, of;
        PONG_ObstaculoN(i, &ox, &oy, &ow, &oh, &of);
        (void)of;
        RL3D_CarveColumn((ox - PONG_CAMPO_W * 0.5f) * ESCALA,
                         (oy - PONG_CAMPO_H * 0.5f) * ESCALA,
                         ow * ESCALA, oh * ESCALA);
    }
}

static Material matTerreno;
static bool matTerrenoListo = false;

static void escena3D(Camera3D* cam, float t)
{
    ClearBackground((Color){ 7, 9, 16, 255 });

    BeginMode3D(*cam);

    if (terrenoListo) {
        if (!matTerrenoListo) {
            matTerreno = LoadMaterialDefault();
            matTerreno.maps[MATERIAL_MAP_DIFFUSE].color = (Color){ 34, 40, 66, 255 };
            matTerrenoListo = true;
        }
        DrawMesh(terrenoMesh, matTerreno, MatrixTranslate(0.0f, -0.55f, 0.0f));
    }

    /* torres del estadio */
    {
        static const Vector3 tp[4] = {
            { -10.5f, 0, -6.5f }, { -10.5f, 0, 6.5f },
            {  10.5f, 0, -6.5f }, {  10.5f, 0, 6.5f }
        };
        Color cols[4] = {
            { 80, 200, 255, 255 }, { 80, 200, 255, 255 },
            { 255, 110, 190, 255 }, { 255, 110, 190, 255 }
        };
        for (int i = 0; i < 4; i++) {
            DrawCylinder(tp[i], 0.22f, 0.30f, 3.1f, 8, (Color){ 30, 34, 52, 255 });
            float pulso = 0.75f + 0.25f * sinf(t * 2.2f + i * 1.6f);
            Vector3 copa = { tp[i].x, 3.35f, tp[i].z };
            DrawSphere(copa, 0.34f, (Color){
                (unsigned char)(cols[i].r * pulso),
                (unsigned char)(cols[i].g * pulso),
                (unsigned char)(cols[i].b * pulso), 255 });
        }
    }

    /* losa de la cancha + bordes de neón */
    DrawCube((Vector3){ 0, -0.12f, 0 }, PONG_CAMPO_W * ESCALA + 0.6f, 0.24f,
             PONG_CAMPO_H * ESCALA + 0.6f, (Color){ 16, 20, 34, 255 });
    float hx = PONG_CAMPO_W * ESCALA * 0.5f, hz = PONG_CAMPO_H * ESCALA * 0.5f;
    DrawLine3D((Vector3){ -hx, 0.01f, -hz }, (Vector3){ hx, 0.01f, -hz }, neon(0.25f, 0.9f, 1.0f, 1.0f));
    DrawLine3D((Vector3){ -hx, 0.01f, hz }, (Vector3){ hx, 0.01f, hz }, neon(0.25f, 0.9f, 1.0f, 1.0f));
    DrawLine3D((Vector3){ -hx, 0.01f, -hz }, (Vector3){ -hx, 0.01f, hz }, neon(0.5f, 0.7f, 1.0f, 1.0f));
    DrawLine3D((Vector3){ hx, 0.01f, -hz }, (Vector3){ hx, 0.01f, hz }, neon(1.0f, 0.5f, 0.8f, 1.0f));
    DrawLine3D((Vector3){ 0, 0.01f, -hz }, (Vector3){ 0, 0.01f, hz }, neon(0.5f, 0.7f, 1.0f, 0.5f));

    /* estadio variable: paredes interiores del set (columnas) */
    for (int i = 0; i < PONG_MurosN(); i++) {
        float mx, my, mw, mh;
        PONG_Muro(i, &mx, &my, &mw, &mh);
        Vector3 mp = a3(mx, my, 0.0f);
        DrawCube((Vector3){ mp.x, 0.35f, mp.z }, mw * ESCALA, 0.7f, mh * ESCALA,
                 neon(0.55f, 0.35f, 1.0f, 0.55f));
        DrawCubeWires((Vector3){ mp.x, 0.35f, mp.z }, mw * ESCALA, 0.7f, mh * ESCALA, WHITE);
    }

    /* portales: anillos-toro simplificados como dos cubos wireframe */
    for (int i = 0; i < PONG_PortalesN(); i++) {
        float ax, ay, bx, by, pr;
        PONG_Portal(i, &ax, &ay, &bx, &by, &pr);
        Vector3 pa = a3(ax, ay, 0.55f), pb = a3(bx, by, 0.55f);
        float s = pr * ESCALA * (1.0f + 0.10f * sinf(t * 4.0f));
        DrawCubeWires(pa, s, s, 0.08f, neon(0.45f, 1.0f, 0.75f, 1.0f));
        DrawCubeWires(pb, s, s, 0.08f, neon(0.45f, 1.0f, 0.75f, 1.0f));
    }

    /* partículas como cubos-billboard (estela + chispas) */
    for (int i = 0; i < RLPT_ParticleCount(); i++) {
        const RLPT_Particle* p = RLPT_GetParticle(i);
        if (!p) continue;
        float size, rgba[4];
        RLPT_ParticleSize(p, &size);
        RLPT_ParticleColor(p, rgba);
        float s = size * 0.0125f;
        if (s < 0.03f) s = 0.03f;
        Color c = { (unsigned char)(rgba[0] * 255), (unsigned char)(rgba[1] * 255),
                    (unsigned char)(rgba[2] * 255), 255 };
        DrawCube(a3(p->pos[0], p->pos[1], 0.10f + rgba[3] * 0.05f), s, s, s, c);
    }

    /* powerup: octaedro girando */
    if (P.power.viva) {
        Color c = power_color(P.power.tipo);
        Vector3 pos = a3(P.power.x, P.power.y, 0.5f);
        float rad = 0.32f + 0.05f * sinf(P.power.fase * 6.0f);
        DrawCube(pos, rad, rad, rad, c);
        DrawCubeWires(pos, rad * 1.4f, rad * 1.4f, rad * 1.4f, WHITE);
    }

    /* obstaculos dinamicos */
    for (int i = 0; i < PONG_ObstaculosN(); i++) {
        int est = PONG_ObstaculoEstado(i);
        if (est == PONG_OBS_NADA) continue;
        float ox, oy, ow, oh, of;
        PONG_ObstaculoN(i, &ox, &oy, &ow, &oh, &of);
        Vector3 op = a3(ox, oy, 0.0f);
        float alto = 0.9f * (est == PONG_OBS_AVISO ? (0.15f + 0.85f * of) : 1.0f);
        bool blinkOut = est == PONG_OBS_MURIENDO && sinf(of * 12.0f) < 0.0f;
        if (!blinkOut) {
            Color c = neon(1.0f, 0.75f, 0.2f, est == PONG_OBS_AVISO ? 0.55f : 1.0f);
            DrawCube((Vector3){ op.x, alto * 0.5f, op.z }, ow * ESCALA, alto, oh * ESCALA, c);
            DrawCubeWires((Vector3){ op.x, alto * 0.5f, op.z },
                          ow * ESCALA, alto, oh * ESCALA, WHITE);
        }
    }

    Vector3 bp = a3(P.bola.x, P.bola.y, 0.42f);
    if (pong_procedural_ready) {
        pong_procedural_sync();
        pong_procedural_draw();
        DrawCubeWires(a3(P.izq.x, P.izq.y, 0.42f), P.izq.w * ESCALA, 0.5f,
                      P.izq.h * ESCALA, neon(0.25f, 0.95f, 1.0f, 1.0f));
        DrawCubeWires(a3(P.der.x, P.der.y, 0.42f), P.der.w * ESCALA, 0.5f,
                      P.der.h * ESCALA, neon(1.0f, 0.45f, 0.75f, 1.0f));
        DrawSphereWires(bp, 0.26f, 6, 6, neon(0.3f, 0.85f, 1.0f, 1.0f));
    } else {
        DrawCube(a3(P.izq.x, P.izq.y, 0.42f), P.izq.w * ESCALA, 0.5f,
                 P.izq.h * ESCALA, neon(0.25f, 0.95f, 1.0f, 1.0f));
        DrawCube(a3(P.der.x, P.der.y, 0.42f), P.der.w * ESCALA, 0.5f,
                 P.der.h * ESCALA, neon(1.0f, 0.45f, 0.75f, 1.0f));
        DrawSphere(bp, 0.17f, WHITE);
        DrawSphereWires(bp, 0.26f, 6, 6, neon(0.3f, 0.85f, 1.0f, 1.0f));
    }

    /* banner proyectado con el canvas 3D de gui (punto -> pantalla) */
    if (P.bannerT > 0.0f && P.banner[0]) {
        GUICanvas3D cv = { 0 };
        cv.origin.x = -3.0f; cv.origin.y = 2.2f; cv.origin.z = 0.0f;
        cv.right.x = 6.0f; cv.up.y = 1.2f;
        cv.w = 640.0f; cv.h = 128.0f;
        GUIVec3 pto = GUI_Canvas3DProject(&cv, 320.0f, 64.0f);
        Vector2 sp = GetWorldToScreen((Vector3){ pto.x, pto.y, pto.z }, *cam);
        float a = P.bannerT > 0.4f ? 1.0f : P.bannerT / 0.4f;
        Vector2 m = MeasureTextEx(GetFontDefault(), P.banner, 30, 1.0f);
        DrawText(P.banner, (int)(sp.x - m.x * 0.5f), (int)(sp.y - m.y * 0.5f), 30,
                 neon(1.0f, 0.9f, 0.4f, a));
    }

    /* iluminacion retro del estadio (rlight3d): sombras planares -> charco
     * de luz -> glows de presencia */
    RL3D_ClearShadows();
    RL3D_AddShadowSphere(a3(P.bola.x, P.bola.y, 0.42f), 0.17f);
    RL3D_AddShadowBox((Vector3){ a3(P.izq.x, P.izq.y, 0.42f).x, 0.25f,
                                 a3(P.izq.x, P.izq.y, 0.42f).z },
                      (Vector3){ P.izq.w * ESCALA * 0.5f, 0.25f, P.izq.h * ESCALA * 0.5f });
    RL3D_AddShadowBox((Vector3){ a3(P.der.x, P.der.y, 0.42f).x, 0.25f,
                                 a3(P.der.x, P.der.y, 0.42f).z },
                      (Vector3){ P.der.w * ESCALA * 0.5f, 0.25f, P.der.h * ESCALA * 0.5f });
    if (PONG_ObstaculoEstado(0) == PONG_OBS_VIVA) {
        float ox, oy, ow, oh, of;
        PONG_ObstaculoN(0, &ox, &oy, &ow, &oh, &of);
        (void)of;
        Vector3 op = a3(ox, oy, 0.0f);
        RL3D_AddShadowBox((Vector3){ op.x, 0.45f, op.z },
                          (Vector3){ ow * ESCALA * 0.5f, 0.45f, oh * ESCALA * 0.5f });
    }
    RL3D_ApplyShadows(*(Camera*)cam);
    RL3D_ApplyFloor();
    RL3D_ApplyGlows(*(Camera*)cam);

    EndMode3D();
    RL3D_ApplyVeil();
    (void)t;
}

static int g_frame;   /* reloj determinista de captura: frame/60 (ver gmotor) */
static int g_shot;

static void hud(void)
{
    char marcador[64];
    snprintf(marcador, sizeof marcador, "%d   -   %d", P.puntosI, P.puntosD);
    texto_centrado(r2(GUI_Rect(GUI_Id("hud.marcador"))), marcador, 46,
                   neon(0.85f, 0.95f, 1.0f, 0.95f));

    char ia[64];
    const char* modos[2] = { "CLASICO", "CAOS" };
    snprintf(ia, sizeof ia, "%s · set %d · IA %d · rally %d (max %d)",
             modos[PONG_Modo()], P.setIdx + 1, PONG_ConfIaNivel(),
             P.rally, P.maxRally);
    Rectangle r = r2(GUI_Rect(GUI_Id("hud.ia")));
    DrawText(ia, (int)r.x, (int)r.y, 18, neon(0.6f, 0.8f, 1.0f, 0.8f));

    Rectangle ay = r2(GUI_Rect(GUI_Id("hud.ayuda")));
    DrawText("W/S o clic mover · ESPACIO sacar · P pausa · F postfx · R reiniciar · F1 telemetria",
             (int)ay.x, (int)ay.y, 16, neon(0.55f, 0.65f, 0.8f, 0.85f));

    if (!g_shot) {
        DrawText(TextFormat("%d FPS", GetFPS()), GetScreenWidth() - 90, 8, 18,
                 GetFPS() >= 55 ? neon(0.4f, 1.0f, 0.6f, 0.9f)
                                : GetFPS() >= 40 ? neon(1.0f, 0.8f, 0.3f, 0.9f)
                                                 : neon(1.0f, 0.35f, 0.35f, 0.9f));
    }

    if (P.estado == PONG_MENU) {
        float t = (float)g_frame / 60.0f;   /* reloj del motor: captura determinista */
        const char* titulo = "PONG NEON";
        int tam = 74;
        Vector2 m = MeasureTextEx(GetFontDefault(), titulo, (float)tam, 2.0f);
        float tx = curW * 0.5f - m.x * 0.5f, ty = curH * 0.17f;
        for (int capa = 4; capa >= 0; capa--) {
            Color c = capa == 0 ? neon(0.9f, 0.98f, 1.0f, 1.0f)
                                : neon(0.25f, 0.9f, 1.0f, 0.10f * (5 - capa));
            DrawText(titulo, (int)(tx + capa * 2.5f + sinf(t * 1.3f) * capa),
                     (int)(ty - capa * 2.0f), tam, c);
        }
        const char* sub = "demo de integracion - ProtoLab";
        Vector2 ms = MeasureTextEx(GetFontDefault(), sub, 20, 1.0f);
        DrawText(sub, (int)(curW * 0.5f - ms.x * 0.5f), (int)(ty + tam + 14), 20,
                 neon(0.5f, 0.7f, 0.9f, 0.8f));
    }

    if (P.estado == PONG_PAUSA || P.estado == PONG_FIN) {
        Rectangle panel = r2(GUI_Rect(GUI_Id("menu.panel")));
        DrawRectangleRec(panel, (Color){ 10, 14, 26, 230 });
        DrawRectangleLinesEx(panel, 2.0f, neon(0.3f, 0.9f, 1.0f, 0.9f));
        const char* filas[4] = { "menu.reanudar", "menu.modo", "menu.ianivel", "menu.salir" };
        static const char* const niveles[3] = { "IA: FACIL", "IA: MEDIA", "IA: DIFICIL" };
        static const char* const modosLbl[2] = { "MODO: CLASICO", "MODO: CAOS (estadios + portales)" };
        for (int i = 0; i < 4; i++) {
            Rectangle b = r2(GUI_Rect(GUI_Id(filas[i])));
            bool hover = GUI_Hover(filas[i]);
            DrawRectangleRec(b, hover ? neon(0.2f, 0.6f, 0.9f, 0.55f)
                                      : neon(0.15f, 0.3f, 0.5f, 0.35f));
            DrawRectangleLinesEx(b, 1.5f, hover ? neon(0.5f, 1, 1, 1) : neon(0.3f, 0.6f, 1, 0.7f));
            const char* etq;
            if (i == 0 && P.estado == PONG_MENU) etq = "JUGAR  (ESPACIO)";
            else if (i == 1) etq = modosLbl[PONG_Modo()];
            else if (i == 2) etq = niveles[PONG_ConfIaNivel()];
            else etq = GUI_Loc(filas[i]);
            texto_centrado(b, etq, 24,
                           hover ? WHITE : neon(0.8f, 0.9f, 1.0f, 0.9f));
        }
    }
}

/* ---- M1-3: fachada gmotor (P-17) — el bucle del pong es el de gmotor ---- */

#include "../../modulos/gmotor/src/gmotor.h"

static Camera3D* g_cam;
static const char* g_shotPath;
static int g_frames;

static double rl_clock(void* ud) { (void)ud; return GetTime(); }

static void rl_sleep(void* ud, double ms) { (void)ud; WaitTime(ms / 1000.0); }

static void cb_update(GMotor* m, double dt, void* ud)
{
    (void)ud;
    if (!g_shot && (WindowShouldClose() || P.salir)) { GM_Quit(m, 0); return; }

    if (!g_shot) {
        GI2_Poll();
    } else {
        float oleada = sinf(g_frame * (1.1f / 60.0f));
        GI_SetButton(gi2_keyboard, 87, oleada > 0.15f);
        GI_SetButton(gi2_keyboard, 83, oleada < -0.15f);
    }
    GI_Update();
    PONG_Pointer((float)GetMouseX(), (float)GetMouseY(),
                 IsMouseButtonDown(MOUSE_BUTTON_LEFT));
    PONG_Update((float)dt);
    RLTO_Hotkeys();
    estadio_frame();
    estadio_occlusor();
}

static void cb_render(GMotor* m, double alpha, void* ud)
{
    (void)m; (void)alpha; (void)ud;
    RLC_Apply3D(g_cam);
    g_cam->up = (Vector3){ 0, 1, 0 };
    g_cam->projection = CAMERA_PERSPECTIVE;

    /* ventana redimensionable: actualizar viewport del núcleo */
    int ww = GetScreenWidth(), wh = GetScreenHeight();
    if (ww != curW || wh != curH) {
        curW = ww; curH = wh;
        PONG_SetViewport((float)curW, (float)curH);
    }

    bool fx = P.fxActivas;
    if (fx) RLPP_BeginScene();
    else BeginDrawing();

    escena3D(g_cam, (float)g_frame / 60.0f);
    hud();
    RLTO_Draw();

    if (fx) RLPP_EndScene();
    else EndDrawing();

    if (g_shot && g_frame == g_frames - 1) TakeScreenshot(g_shotPath);
}


/* ronda 6 admin: ALSA puede tardar varios segundos (i3 sin audio); el
 * dispositivo y los WAV se cargan en un HILO aparte: el juego abre al
 * instante y el sonido entra cuando entra */
#include <pthread.h>
static void *audio_hilo_fn(void *arg)
{
    (void)arg;
    InitAudioDevice();
    audioListo = IsAudioDeviceReady();
    if (audioListo) {
        for (int i = 0; i < 8; i++) {
            sonidos[i] = LoadSound(rutasSonido[i]);
            if (!IsSoundValid(sonidos[i]))
                TraceLog(LOG_WARNING, "no cargo %s (corre desde pong/ tras make assets)",
                         rutasSonido[i]);
        }
    } else {
        printf("[pong3d] sin dispositivo de audio: corre en silencio");
    }
    pthread_detach(pthread_self());
    return NULL;
}

static void audio_arrancar(void)
{
    static pthread_t hilo;
    static volatile int dado = 0;
    if (__sync_bool_compare_and_swap(&dado, 0, 1))
        pthread_create(&hilo, NULL, audio_hilo_fn, NULL);
}

int main(int argc, char** argv)
{
    int shot = 0, frames = 300;
    const char* shotPath = "/tmp/pong3d.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    /* SIN MSAA: 4x en 1280x800 deja una HD 2000 en ~25 fps y el neón no lo
     * necesita. El rendimiento se recupera entero (feedback admin). */
    /* ventana adaptable: 1280x800 base escalada al monitor (capped), redim. */
    int winW = ANCHO, winH = ALTO;
    {
        const char* wenv = getenv("PONG_WIN");
        if (wenv) sscanf(wenv, "%dx%d", &winW, &winH);
        else {
            int mw = GetMonitorWidth(0), mh = GetMonitorHeight(0);
            if (mw > 0 && mh > 0) {
                float esc = (mw - 80.0f) < (mh - 80.0f) * (1280.0f / 800.0f)
                                ? (float)(mw - 80) / 1280.0f
                                : (float)(mh - 80) / 800.0f;
                if (esc > 1.0f) esc = 1.0f;
                if (esc < 0.3f) esc = 0.3f;
                winW = (int)(ANCHO * esc);
                winH = (int)(ALTO * esc);
            }
        }
    }
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(winW, winH, "Pong Neón - ProtoLab (3D)");
    SetTargetFPS(60);

    PONG_SetSonidoHook(aplicar_sonido);
    PONG_SetNotaHook(nota);
    PONG_Init(20261215u, "/tmp/pong3d.save", true);
    GI2_ConnectKeyboard();       /* DESPUÉS de PONG_Init: GI_Init resetea fuentes */
    PONG_SetViewport((float)GetScreenWidth(), (float)GetScreenHeight());
    terreno_init();
    estadio_init();
    if (!getenv("PONG_PROCEDURAL") || strcmp(getenv("PONG_PROCEDURAL"), "0") != 0)
        pong_procedural_init();
    if (getenv("PONG_AUTO")) PONG_NuevaPartida();

    audioListo = false;
    if (!shot) audio_arrancar();   /* hilo: nunca bloquea el arranque */

    RLPP_Load();
    RLTO_SetQuality(0);

    Camera3D cam = { 0 };
    g_cam = &cam;
    g_shot = shot; g_frames = frames; g_frame = 0; g_shotPath = shotPath;

    /* M1-3: el bucle vive en gmotor (P-17); sin while propio.
     * Captura: Tick fijo de 1/60 -> 1 update + 1 render por frame.
     * Live: loop por defecto de gmotor con reloj/sleep de raylib. */
    GMCfg cfg = GM_DefaultCfg();
    cfg.first_dt_zero = false;   /* captura: update desde el primer frame */
    GMCbs cbs = { 0 };
    cbs.update = cb_update;
    cbs.render = cb_render;
    GMotor motor;
    if (GM_Init(&motor, &cfg, &cbs, NULL) != GM_OK) return 1;
    if (shot) {
        for (g_frame = 0; g_frame < g_frames; g_frame++) {
            GM_Tick(&motor, 1.0 / 60.0);
            GM_Draw(&motor);
        }
    } else {
        GM_Run(&motor, rl_clock, NULL, rl_sleep, NULL, 1000.0 / 60.0);
    }

    for (int i = 0; i < 8; i++) {
        if (audioListo && IsSoundValid(sonidos[i])) UnloadSound(sonidos[i]);
    }
    if (audioListo) CloseAudioDevice();
    PONG_Shutdown();
    pong_procedural_shutdown();
    CloseWindow();
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
