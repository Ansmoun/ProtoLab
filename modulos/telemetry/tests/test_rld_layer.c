/* test_rld_layer.c — validación de la capa de dibujo rld contra stub.
 * El stub ES el adaptador de tests: graba las llamadas raylib que la capa
 * emite; el test verifica CUÁNTAS y CON QUÉ valores exactos. */
#include "stub_raylib_rld.h" /* ANTES: hace de raylib.h */
#include "../src/rld_raylib.h"

#include <stdio.h>

static int g_pass, g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) g_pass++;                                                \
        else { g_fail++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

int main(void)
{
    RLD_Init();
    stub_rld_reset();

    CHECK(RLD_Line2(0.0f, 0.0f, 10.0f, 0.0f, RLD_C_RED, 0));
    CHECK(RLD_Box2(1.0f, 2.0f, 5.0f, 6.0f, RLD_C_GREEN, 0));
    CHECK(RLD_Circle2(3.0f, 3.0f, 1.5f, RLD_C_BLUE, 0));
    const float a[3] = {0,0,0}, b[3] = {2,4,6};
    CHECK(RLD_Line3(a, b, RLD_C_YELLOW, 0));
    CHECK(RLD_Box3(a, b, RLD_C_CYAN, 0));

    RLD_Draw2D();
    RLD_Draw3D();

    /* 2D: line (1) + box (4 aristas) = 5 DrawLineEx; circle = 1 call */
    CHECK(stub_l2_n == 5);
    CHECK(stub_circ_n == 1);
    /* 3D: line (1) + box (12 aristas) = 13 DrawLine3D */
    CHECK(stub_l3_n == 13);

    /* primera línea: coords y color exactos (paleta ROJO 0xE23B3B, opaca) */
    CHECK(stub_l2[0].a.x == 0.0f && stub_l2[0].a.y == 0.0f);
    CHECK(stub_l2[0].b.x == 10.0f && stub_l2[0].b.y == 0.0f);
    CHECK(stub_l2[0].c.r == 0xE2 && stub_l2[0].c.g == 0x3B &&
          stub_l2[0].c.b == 0x3B && stub_l2[0].c.a == 255);

    /* caja 2D: 4 aristas que pasan por las 4 esquinas exactas */
    int esquinas = 0;
    for (int i = 1; i <= 4; i++) {
        if ((stub_l2[i].a.x == 1.0f && stub_l2[i].a.y == 2.0f) ||
            (stub_l2[i].b.x == 1.0f && stub_l2[i].b.y == 2.0f)) esquinas++;
        if ((stub_l2[i].a.x == 5.0f && stub_l2[i].a.y == 6.0f) ||
            (stub_l2[i].b.x == 5.0f && stub_l2[i].b.y == 6.0f)) esquinas++;
    }
    CHECK(esquinas == 4); /* cada esquina opuesta toca 2 aristas */
    CHECK(stub_l2[1].c.r == 0x3B && stub_l2[1].c.g == 0xE2 && stub_l2[1].c.b == 0x5F);

    /* círculo: centro y radio exactos */
    CHECK(stub_circ[0].x == 3.0f && stub_circ[0].y == 3.0f && stub_circ[0].r == 1.5f);
    CHECK(stub_circ[0].c.r == 0x3B && stub_circ[0].c.b == 0xE2);

    /* línea 3D exacta */
    CHECK(stub_l3[0].a.x == 0.0f && stub_l3[0].b.z == 6.0f);
    CHECK(stub_l3[0].c.r == 0xE2 && stub_l3[0].c.g == 0xD5);

    /* alpha del frame aplicado: persist 3 → 170 en el segundo frame */
    RLD_Init();
    stub_rld_reset();
    CHECK(RLD_Line2(0,0,1,0, RLD_C_RED, 3));
    RLD_BeginFrame();
    RLD_Draw2D();
    CHECK(stub_l2_n == 1 && stub_l2[0].c.a == 170);

    /* 2D ignora las 3D y viceversa: solo las suyas */
    RLD_Init();
    stub_rld_reset();
    const float c0[3] = {0,0,0}, c1[3] = {1,1,1};
    CHECK(RLD_Line2(0,0,1,0, RLD_C_RED, 0));
    CHECK(RLD_Line3(c0, c1, RLD_C_RED, 0));
    RLD_Draw2D();
    CHECK(stub_l2_n == 1 && stub_l3_n == 0);
    stub_rld_reset();
    RLD_Draw3D();
    CHECK(stub_l2_n == 0 && stub_l3_n == 1);

    printf("rld_layer: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
