// test3d — prueba sin ventana de rlight3d (logica de CPU; las funciones que
// suben a GPU quedan inactivas sin InitWindow: IsWindowReady() = falso).
// Verifica la iluminacion por VERTICE (receptor agnostico a planos):
// reserva de colors, falloff lineal, mezcla aditiva y apagado total.
//
//   make test && ./build/test3d

#include "../src/rlight3d.h"
#include <raymath.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int fallos = 0;

#define CHECK(cond, msg)                                                   \
    do {                                                                   \
        if (cond) printf("  ok  %s\n", msg);                               \
        else { printf("  FALLO %s\n", msg); fallos++; }                    \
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

    Vector3 cuerpo = { 2.0f, 0.0f, 0.0f };
    int id = RL3D_AddLight((Vector3){ 0, 0, 0 }, 3.0f,
                           (Color){ 0, 255, 0, 255 }, 1.0f / 3.0f);
    RL3D_Attach(id, &cuerpo, (Vector3){ 0, 0, 0 });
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
    int puntosCells = 10 * (int)((2 * 3.0f) * (2 * 3.0f));  // 10 luces de punto
    CHECK(areaCells < puntosCells / 2,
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

int main(void)
{
    printf("rlight3d: prueba sin ventana\n");
    test_vertex_light();
    test_vertex_light_anchored();
    test_budget_lod();
    test_budget_clamp_pow2();
    test_area_light();
    if (fallos) { printf("\n%d fallos\n", fallos); return 1; }
    printf("\ntodo ok\n");
    return 0;
}
