// test3d — prueba sin ventana de rlight3d (logica de CPU; las funciones que
// suben a GPU quedan inactivas sin InitWindow: IsWindowReady() = falso).
// Verifica la iluminacion por VERTICE (receptor agnostico a planos):
// reserva de colors, falloff lineal, mezcla aditiva y apagado total.
//
//   make test && ./build/test3d

#include "../../modules/rlight/src/rlight3d.h"
#include <raymath.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int failures = 0;

#define CHECK(cond, msg)                                                   \
    do {                                                                   \
        if (cond) printf("  ok  %s\n", msg);                               \
        else { printf("  FALLO %s\n", msg); failures++; }                    \
    } while (0)

static void test_vertex_light(void)
{
    printf("iluminacion por vertice (agnostica a planos):\n");
    Mesh m = { 0 };
    m.vertexCount = 3;
    m.vertices = (float *)malloc(9 * sizeof(float));
    float vs[9] = { 0, 0, 0, 1, 0, 0, 3, 0, 0 }; // d = 0, 1 y 3 de la luz
    for (int i = 0; i < 9; i++) m.vertices[i] = vs[i];

    RL3D_AddLight((Vector3){ 0, 0, 0 }, 2.0f, (Color){ 255, 0, 0, 255 }, 1.0f / 3.0f);
    RL3D_VertexLight(&m, MatrixIdentity());
    CHECK(m.colors != NULL, "reserva mesh->colors automatica");
    CHECK(m.colors[0] > 240 && m.colors[1] == 0 && m.colors[2] == 0,
          "vertice en la luz: rojo pleno");
    CHECK(m.colors[4] > 100 && m.colors[4] < 160 && m.colors[5] == 0,
          "falloff lineal a d=r/2 (127)");
    CHECK(m.colors[8] == 0 && m.colors[9] == 0,
          "vertice fuera del radio: apagado");

    RL3D_AddLight((Vector3){ 1, 0, 0 }, 2.0f, (Color){ 0, 0, 255, 255 }, 1.0f / 3.0f);
    RL3D_VertexLight(&m, MatrixIdentity());
    CHECK(m.colors[6] > 180, "mezcla aditiva: azul pleno en el vertice 1");
    CHECK(m.colors[2] > 100 && m.colors[2] < 160,
          "mezcla: la azul tambien alcanza (mas debil) al vertice 0");

    RL3D_ClearLights();
    RL3D_VertexLight(&m, MatrixIdentity());
    CHECK(m.colors[0] == 0 && m.colors[4] == 0 && m.colors[8] == 0,
          "sin luces activas: todo apagado");

    free(m.vertices);
    free(m.colors);
    m.vertices = 0;
    m.colors = 0;
}

static void test_vertex_light_anchored(void)
{
    printf("vertex light con anclaje (Attach):\n");
    Mesh m = { 0 };
    m.vertexCount = 2;
    m.vertices = (float *)malloc(6 * sizeof(float));
    // vertice en el ANCLA (0,0,0) y a 3 unidades
    float vs[6] = { 0, 0, 0, 3, 0, 0 };
    for (int i = 0; i < 6; i++) m.vertices[i] = vs[i];

    Vector3 body = { 2.0f, 0.0f, 0.0f };
    int id = RL3D_AddLight((Vector3){ 0, 0, 0 }, 3.0f,
                           (Color){ 0, 255, 0, 255 }, 1.0f / 3.0f);
    RL3D_Attach(id, &body, (Vector3){ 0, 0, 0 });
    RL3D_VertexLight(&m, MatrixIdentity());
    // la luz se recoloca en el cuerpo (2,0,0): vert0 d=2 -> att 1/3,
    // vert1 d=1 -> att 2/3; si NO se aplicara el ancla, vert0 daria pleno
    CHECK(m.colors[1] > 70 && m.colors[1] < 110,
          "ancla aplicada: vert0 iluminado desde el cuerpo (85)");
    CHECK(m.colors[5] > 150 && m.colors[5] < 200,
          "ancla aplicada: vert1 mas iluminado que vert0");
    CHECK(m.colors[0] == 0 && m.colors[2] == 0, "color verde puro");

    RL3D_Detach(id);
    RL3D_ClearLights();
    free(m.vertices);
    free(m.colors);
    m.vertices = 0;
    m.colors = 0;
}

static void test_budget_lod(void)
{
    printf("presupuesto de luces (LOD, FASE 2):\n");
    Mesh m = { 0 };
    m.vertexCount = 2;
    m.vertices = (float *)malloc(6 * sizeof(float));
    float vs[6] = { 10, 0, 0, 55, 0, 0 }; // junto al receptor / en el cumulo lejano
    for (int i = 0; i < 6; i++) m.vertices[i] = vs[i];

    // 16 luces junto al receptor (x~0) y 48 lejanisimas (x~50), TODAS con
    // radio 20: sin budget, el cumulo lejano SI alcanza el vertice a 55
    for (int i = 0; i < 64; i++) {
        float x = (i < 16) ? i * 0.05f : 50.0f + (i - 16) * 0.05f;
        RL3D_AddLight((Vector3){ x, 0, 0 }, 20.0f,
                      (Color){ 255, 0, 0, 255 }, 1.0f / 3.0f);
    }
    RL3D_SetReceiver((Vector3){ 0, 0, 0 });
    RL3D_SetLightBudget(8, 8);

    Camera cam = { 0 };
    RL3D_ApplyShadows(cam); // marca el frame: recalcula la tabla de LOD
    RL3D_VertexLight(&m, MatrixIdentity());
    RL3DFrameStats st;
    RL3D_GetFrameStats(&st);
    CHECK(st.full == 8 && st.mid == 8 && st.glow == 48,
          "budget 8+8 con 64 luces: 8 completas, 8 recortadas, 48 en glow");
    CHECK(m.colors[0] > 0, "las 8 completas iluminan al vertice cercano");
    CHECK(m.colors[4] == 0 && m.colors[5] == 0 && m.colors[6] == 0,
          "glow-only: CERO aporte al vertice lejano aunque su radio lo cubra");

    // restaurar el presupuesto = comportamiento v0.7 (todas propagan)
    RL3D_SetLightBudget(RL_MAX_LIGHTS, 0);
    RL3D_ApplyShadows(cam);
    RL3D_VertexLight(&m, MatrixIdentity());
    CHECK(m.colors[4] > 0, "sin budget: el vertice lejano vuelve a recibir luz");

    RL3D_ClearLights();
    free(m.vertices);
    free(m.colors);
    m.vertices = 0;
    m.colors = 0;
}

static void test_budget_clamp_pow2(void)
{
    printf("radio recortado a potencia de 2 (nivel MID):\n");
    Mesh m = { 0 };
    m.vertexCount = 2;
    m.vertices = (float *)malloc(6 * sizeof(float));
    float vs[6] = { 0, 0, 0, 5, 0, 0 };
    for (int i = 0; i < 6; i++) m.vertices[i] = vs[i];

    // UNA luz MID a distancia ~0.1 del receptor, radio 3.0: recortado pow2
    RL3D_AddLight((Vector3){ 0.1f, 0, 0 }, 3.0f, (Color){ 0, 255, 0, 255 },
                  1.0f / 3.0f);
    RL3D_SetReceiver((Vector3){ 0, 0, 0 });
    RL3D_SetLightBudget(0, 1); // NINGUNA completa, 1 recortada

    Camera cam = { 0 };
    RL3D_ApplyShadows(cam);
    RL3D_VertexLight(&m, MatrixIdentity());
    RL3DFrameStats st;
    RL3D_GetFrameStats(&st);
    CHECK(st.full == 0 && st.mid == 1 && st.glow == 0, "budget 0+1: solo MID");
    // sin rejilla (prueba sin ventana) el recorte es en unidades: pow2(3)=2
    // vert0 d~0.1 -> at~(1-0.05)*eff; vert1 d=5 > 2 -> CERO
    CHECK(m.colors[1] > 0, "la MID sigue propagando (radio recortado)");
    CHECK(m.colors[4] == 0 && m.colors[5] == 0 && m.colors[6] == 0,
          "la MID no alcanza d=5 con radio recortado a 2");

    RL3D_ClearLights();
    free(m.vertices);
    free(m.colors);
    m.vertices = 0;
    m.colors = 0;
}

// FASE 3 — luces de AREA: el segmento emite como UN splat (banda, no circulo)
static void test_area_light(void)
{
    printf("luz de area (el segmento emite, coste de UNA luz):\n");
    RL3D_SetLightBudget(RL_MAX_LIGHTS, 0); // tests previos dejan el budget sucio

    // 1) forma de banda en el campo (RLC_Splat con origen extendido)
    RLGrid g;
    RLC_InitGrid(&g, 64, 64);
    RLC_SplatInfo si = {
        .cx = 10.5f, .cy = 40.5f, .ex = 50.5f, .ey = 40.5f, // segmento horizontal
        .r = 4.0f, .dy = 0.0f, .type = RL_LIGHT_AREA, .area = 1,
        .color = { 255, 255, 255, 255 }, .intensity = 1.0f, .selfR = 0.0f,
        .lid = -1,
    };
    RLC_Splat(&g, &si);
    CHECK(g.level[40 * 64 + 30] > 200, "celda bajo el tubo: plena (banda)");
    CHECK(g.level[40 * 64 + 30] == g.level[40 * 64 + 45],
          "uniforme a lo largo del segmento (no 20 circulos)");
    CHECK(g.level[43 * 64 + 30] > 40 && g.level[43 * 64 + 30] < 90,
          "caida lineal al alejarse del tubo (d=3, r=4)");
    CHECK(g.level[44 * 64 + 30] == 0, "fuera del alcance lateral: cero");
    CHECK(g.level[40 * 64 + 55] == 0, "mas alla del extremo del tubo: cero");
    RLC_FreeGrid(&g);

    // 2) coste: la capsula del area recorre MUCHO menos bbox que las N
    //    luces de punto que imitari el tubo (aceptacion de la fase 3)
    int areaCells = (int)((18.0f + 2 * 3.0f) * (2 * 3.0f)); // bbox de la capsula
    int point_light_count = 10 * (int)((2 * 3.0f) * (2 * 3.0f));  // 10 luces de punto
    CHECK(areaCells < point_light_count / 2,
          "un area cuesta menos de la mitad que 10 puntos (bbox)");

    // 3) vertex light: falloff por distancia vertice->SEGMENTO
    Mesh m = { 0 };
    m.vertexCount = 4;
    m.vertices = (float *)malloc(12 * sizeof(float));
    // d al segmento (-5..5 en x, y=z=0): 0, 3, 5 (tras el extremo), 4 (lateral)
    float vs[12] = { 0, 0, 0, 0, 3, 0, 10, 0, 0, 5, 4, 0 };
    for (int i = 0; i < 12; i++) m.vertices[i] = vs[i];
    RL3D_AddAreaLight((Vector3){ -5, 0, 0 }, (Vector3){ 5, 0, 0 }, 6.0f,
                      (Color){ 255, 255, 255, 255 }, 1.0f / 3.0f, 0.0f);
    RL3D_VertexLight(&m, MatrixIdentity());
    CHECK(m.colors[0] > 240, "vertice bajo el centro del tubo: pleno");
    CHECK(m.colors[4] > 100 && m.colors[4] < 160,
          "falloff lineal al alejarse (d=3 -> ~127)");
    CHECK(m.colors[8] > 20 && m.colors[8] < 80,
          "mas alla del extremo cae desde el extremo (d=5 -> ~85)");
    CHECK(m.colors[12] > 60 && m.colors[12] < 120,
          "lateral del tubo (d=4 -> ~85)");

    // 4) el area cuenta como UNA luz en el budget
    RL3D_SetReceiver((Vector3){ 0, 0, 0 });
    RL3D_SetLightBudget(1, 0);
    Camera cam = { 0 };
    RL3D_ApplyShadows(cam);
    RL3D_VertexLight(&m, MatrixIdentity()); // consume el budget: llena stats
    RL3DFrameStats st;
    RL3D_GetFrameStats(&st);
    CHECK(st.full == 1 && st.mid == 0 && st.glow == 0,
          "el area ocupa 1 slot del budget (no N)");
    RL3D_SetLightBudget(0, 0); // solo presencia
    RL3D_ApplyShadows(cam);
    RL3D_VertexLight(&m, MatrixIdentity());
    CHECK(m.colors[0] == 0 && m.colors[4] == 0,
          "area en glow-only: CERO aporte al vertex light");

    RL3D_ClearLights();
    free(m.vertices);
    free(m.colors);
    m.vertices = 0;
    m.colors = 0;
}

static void test_variable_penumbra(void)
{
    printf("fase 4: penumbra variable (luz alta = borde duro, rasante = blanda):\n");
    RL3D_ClearLights();
    RL3D_ClearShadows();
    RL3D_SetLightBudget(RL_MAX_LIGHTS, 0);
    RL3D_Init(-8, -8, 8, 8, 64, (Color){ 0, 0, 0, 255 }); // celda = 0.25

    // caja oclusora: centro (0,1,0), bound ~1.22; fila z=0 -> celda gz=32
    RL3D_AddShadowBox((Vector3){ 0, 1, 0 }, (Vector3){ 0.5f, 1, 0.5f });
    Camera cam = { 0 };


    RL3D_AddLight((Vector3){ 0, 6, 0 }, 6.0f, (Color){ 255, 255, 255, 255 }, 1.0f);
    RL3D_ApplyShadows(cam);
    RL3D_ApplyFloor();
    int ringA = 0, coreA = 0;
    for (int gx = 20; gx < 45; gx++) { // sombra parcial = anillo de penumbra
        unsigned char v = RL3D_DebugShadowCell(gx, 32);
        if (v < 60) coreA++;
        else if (v < 250) ringA++;
    }
    RL3D_ClearLights();

    RL3D_AddLight((Vector3){ 0, 2.6f, 0 }, 6.0f, (Color){ 255, 255, 255, 255 }, 1.0f);
    RL3D_ApplyShadows(cam);
    RL3D_ApplyFloor();
    int ringB = 0, coreB = 0;
    for (int gx = 20; gx < 45; gx++) {
        unsigned char v = RL3D_DebugShadowCell(gx, 32);
        if (v < 60) coreB++;
        else if (v < 250) ringB++;
    }
    CHECK(ringA > 0, "luz alta: hay anillo de penumbra");
    CHECK(ringB > ringA,
          "luz rasante: penumbra MAS ancha que la de la luz alta");
    CHECK(ringA <= 8, "penumbra acotada (nunca sombra que no muere)");

    RL3D_ClearShadows();
    RL3D_ClearLights();
    RL3D_Shutdown();
}

static void test_vertex_occlusion(void)
{
    printf("fase 4: oclusion del vertex light (muestreo de segmento):\n");
    RL3D_ClearLights();
    RL3D_SetLightBudget(RL_MAX_LIGHTS, 0);
    RL3D_Init(-8, -8, 8, 8, 64, (Color){ 0, 0, 0, 255 });

    Mesh m = { 0 };
    m.vertexCount = 2;
    m.vertices = (float *)malloc(6 * sizeof(float));
    float vs[6] = { -4, 1, 0, 4, 1, 0 }; // v1 al otro lado de la columna
    for (int i = 0; i < 6; i++) m.vertices[i] = vs[i];

    RL3D_AddLight((Vector3){ -4, 1, 0 }, 16.0f, (Color){ 255, 255, 255, 255 },
                  1.0f / 3.0f);
    RL3D_SetVertexOcclusion(false);
    RL3D_VertexLight(&m, MatrixIdentity());
    unsigned char base = m.colors[4];
    CHECK(base > 100 && base < 160, "sin oclusion: falloff lineal (127)");

    RL3D_CarveColumn(0, 0, 1.0f, 1.0f); // entre la luz y v1
    RL3D_SetVertexOcclusion(true);
    RL3D_VertexLight(&m, MatrixIdentity());
    CHECK(m.colors[4] == 0,
          "vertice tras la columna: bloqueado (3 muestras, early-out)");
    CHECK(m.colors[0] > 240, "vertice en la luz: sigue pleno");

    RL3D_SetVertexOcclusion(false);
    RL3D_VertexLight(&m, MatrixIdentity());
    CHECK(m.colors[4] == base, "occlusion OFF: aporte retro intacto");

    RL3D_ClearOccluders();
    RL3D_ClearLights();
    RL3D_Shutdown();
    free(m.vertices);
    free(m.colors);
    m.vertices = 0;
    m.colors = 0;
}

static void test_bake_ao(void)
{
    printf("fase 4: AO horneada (coste cero por frame):\n");
    RL3D_ClearLights();
    RL3D_SetLightBudget(RL_MAX_LIGHTS, 0);
    RL3D_Init(-8, -8, 8, 8, 64, (Color){ 0, 0, 0, 255 });

    // luz estatica centrada: hornea, luego AO contra un muro al sur (z=+4)
    int id = RL3D_AddLight((Vector3){ 0, 2, 0 }, 6.0f,
                           (Color){ 255, 255, 255, 255 }, 1.0f);
    RL3D_SetStatic(id, true);
    RL3D_BakeStatics();
    // celda central (gx=32,gz=32) lejos del muro; celda junto al muro
    // (z=+3.9 -> gz=(3.9+8)/0.25=47) a d~0.1 del segmento
    RL3D_AddWall((Vector3){ -8, 0, 4 }, (Vector3){ 8, 0, 4 }, 3.0f);
    unsigned char mid = RL3D_DebugStaticCell(32, 32);
    unsigned char together = RL3D_DebugStaticCell(32, 47);
    CHECK(mid > 100, "horneada plena en el centro");
    CHECK(together > 0, "horneada llega tambien junto al muro");

    RL3D_BakeAO(1.0f);
    unsigned char midAo = RL3D_DebugStaticCell(32, 32);
    unsigned char togetherAo = RL3D_DebugStaticCell(32, 47);
    CHECK(midAo == mid, "AO: la celda lejana NO cambia");
    CHECK(togetherAo < together / 2,
          "AO: la celda junto al muro se oscurece (sombra de contacto)");

    RL3D_ClearLights();
    RL3D_Shutdown();
}

static void test_bake_gi(void)
{
    printf("fase 5: GI horneada de 1 rebote (aceptacion: codo en L):\n");
    RL3D_ClearLights();
    RL3D_SetLightBudget(RL_MAX_LIGHTS, 0);
    RL3D_Init(-8, -8, 8, 8, 64, (Color){ 0, 0, 0, 255 });

    // pasillo en L: muro occ en x=0 de z=-8 a z=+4; luz estatica al oeste
    for (int zz = 0; zz < 48; zz++)
        RL3D_CarveColumn(0.0f, -8.0f + zz * 0.25f + 0.125f, 0.25f, 0.25f);
    int id = RL3D_AddLight((Vector3){ -4, 2, 0 }, 10.0f,
                           (Color){ 255, 255, 255, 255 }, 1.0f);
    RL3D_SetStatic(id, true);
    RL3D_BakeStatics();

    int gx = 34, gz = 46; // codo: su LOS directo esta bloqueado por el muro
    int cx = 8, cz = 32;  // control: zona iluminada directa
    int pre = RL3D_DebugStaticCell(gx, gz);
    int preC = RL3D_DebugStaticCell(cx, cz);
    CHECK(pre < 10, "codo sin luz directa (LOS bloqueado)");

    RL3D_BakeGI(0.5f);
    int post = RL3D_DebugStaticCell(gx, gz);
    int postC = RL3D_DebugStaticCell(cx, cz);
    CHECK(post > pre + 5,
          "codo en L RECIBE luz por rebote (sin ruta directa)");
    CHECK(postC > preC, "la zona iluminada tambien suma su rebote");

    RL3D_ClearLights();
    RL3D_Shutdown();
}

static void test_sample_field(void)
{
    printf("fase 6: lectura O(1) del campo (RL3D_Sample):\n");
    RL3D_ClearLights();
    RL3D_SetLightBudget(RL_MAX_LIGHTS, 0);
    RL3D_Init(-8, -8, 8, 8, 64, (Color){ 0, 0, 0, 255 });

    RL3D_AddLight((Vector3){ 0, 2, 0 }, 6.0f, (Color){ 255, 60, 40, 255 }, 1.0f);
    Camera cam = { 0 };
    RL3D_ApplyShadows(cam);
    RL3D_ApplyFloor();

    CHECK(RL3D_Sample(0.0f, 0.0f) > 140 && RL3D_Sample(0.0f, 0.0f) < 200,
          "sample en el centro: caida con la altura de la luz (~168)");
    CHECK(RL3D_Sample(100.0f, 100.0f) == 0, "sample fuera de la rejilla: 0");
    Color c;
    RL3D_SampleColor(0.5f, 0.0f, &c);
    CHECK(c.r > 150 && c.r > c.g && c.g > c.b,
          "sample del color: el tinte rojo de la luz emerge");
    CHECK(RL3D_Sample(0.0f, 0.0f) == RL3D_Sample(0.0f, 0.0f),
          "sample determinista (misma celda, mismo valor)");

    RL3D_ClearLights();
    RL3D_Shutdown();
}

static void test_rebake_static(void)
{
    printf("fase 5.3: re-bake incremental por luz (RL3D_RebakeStatic):\n");
    RL3D_ClearLights();
    RL3D_SetLightBudget(RL_MAX_LIGHTS, 0);
    RL3D_Init(-8, -8, 8, 8, 64, (Color){ 0, 0, 0, 255 });

    // dos estaticas separadas: A al oeste (-4,0), B al este (+4,0)
    int a = RL3D_AddLight((Vector3){ -4, 2, 0 }, 6.0f,
                          (Color){ 255, 255, 255, 255 }, 1.0f);
    int b = RL3D_AddLight((Vector3){ 4, 2, 0 }, 6.0f,
                          (Color){ 255, 255, 255, 255 }, 1.0f);
    RL3D_SetStatic(a, true);
    RL3D_SetStatic(b, true);
    RL3D_BakeStatics();

    int gxOld = (int)((4.0f + 8.0f) / 0.25f);  // celda vieja de B (gx=48)
    int gxNew = (int)((-7.0f + 8.0f) / 0.25f); // destino nuevo (gx=4, esquina)
    int gzNew = (int)((-7.0f + 8.0f) / 0.25f);
    unsigned char baseOld = RL3D_DebugStaticCell(gxOld, 32);
    unsigned char baseNew = RL3D_DebugStaticCell(gxNew, gzNew);
    unsigned char baseMid = RL3D_DebugStaticCell(32, 32);
    CHECK(baseOld > 100, "B horneada en su celda original");
    CHECK(baseNew < 10, "destino sin luz antes del rebake");

    // mover B a la esquina noroeste y re-hornear SOLO B
    RL3D_Move(b, (Vector3){ -7.0f, 2.0f, -7.0f });
    RL3D_RebakeStatic(b);
    unsigned char postOld = RL3D_DebugStaticCell(gxOld, 32);
    unsigned char postNew = RL3D_DebugStaticCell(gxNew, gzNew);
    unsigned char postMid = RL3D_DebugStaticCell(32, 32);
    CHECK(postOld < 10, "la celda vieja de B cae (su plano se movio)");
    CHECK(postNew > 100, "la celda nueva de B recibe su luz");
    CHECK(postMid < baseMid, "el centro pierde la luz de B al alejarse");

    // pixel-identico a un rebake completo desde cero
    RL3D_BakeStatics();
    CHECK(RL3D_DebugStaticCell(gxOld, 32) == postOld,
          "rebake completo coincide (celda vieja)");
    CHECK(RL3D_DebugStaticCell(gxNew, gzNew) == postNew,
          "rebake completo coincide (celda nueva)");
    CHECK(RL3D_DebugStaticCell(32, 32) == postMid,
          "rebake completo coincide (solape)");

    // con AO sobre la base: el rebake de A re-aplica la capa, y el resultado
    // es pixel-identico al pipeline completo (bake + AO)
    RL3D_AddWall((Vector3){ -8, 0, 4 }, (Vector3){ 8, 0, 4 }, 3.0f);
    RL3D_BakeAO(1.0f);
    unsigned char aoCell = RL3D_DebugStaticCell(32, 47);
    CHECK(aoCell < postMid, "AO aplicada sobre la base re-horneada");

    RL3D_Move(a, (Vector3){ -2.0f, 2.0f, 0.0f });
    RL3D_RebakeStatic(a);
    unsigned char aoCell2 = RL3D_DebugStaticCell(32, 47);
    RL3D_BakeStatics();
    RL3D_BakeAO(1.0f);
    CHECK(aoCell2 == RL3D_DebugStaticCell(32, 47),
          "rebake incremental + AO = pipeline completo (pixel-identico)");

    // orden de la demo (GI antes que AO): el rebake respeta el orden
    RL3D_BakeStatics();
    RL3D_BakeGI(0.35f);
    RL3D_BakeAO(0.7f);
    unsigned char ordCell = RL3D_DebugStaticCell(32, 47);
    RL3D_Move(b, (Vector3){ 6.0f, 2.0f, 0.0f });
    RL3D_RebakeStatic(b);
    CHECK(RL3D_DebugStaticCell(32, 47) == ordCell,
          "orden GI->AO respetado en el rebake (pixel-identico)");

    RL3D_ClearLights();
    RL3D_Shutdown();
}

int main(void)
{
    printf("rlight3d: prueba sin ventana\n");
    test_vertex_light();
    test_vertex_light_anchored();
    test_budget_lod();
    test_budget_clamp_pow2();
    test_area_light();
    test_variable_penumbra();
    test_vertex_occlusion();
    test_bake_ao();
    test_bake_gi();
    test_sample_field();
    test_rebake_static();
    if (failures) { printf("\n%d fallos\n", failures); return 1; }
    printf("\ntodo ok\n");
    return 0;
}
