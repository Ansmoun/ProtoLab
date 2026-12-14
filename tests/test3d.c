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

int main(void)
{
    printf("rlight3d: prueba sin ventana\n");
    test_vertex_light();
    test_vertex_light_anchored();
    if (fallos) { printf("\n%d fallos\n", fallos); return 1; }
    printf("\ntodo ok\n");
    return 0;
}
