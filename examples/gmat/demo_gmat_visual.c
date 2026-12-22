/* demo_gmat_visual.c — demo VISUAL autónoma de gmat (protocolo de
 * madurez): el orden de dibujo que emite la cola (sort key de 64 bits +
 * radix estable) se PINTA con raylib y la captura se verifica con
 * ../../test/gmat/pixel_oracle.py. Lo que la imagen prueba:
 *
 *   1. Los OPACOS se emiten por secuencia de envío: el muro (seq 0) va
 *      primero y la caja naranja (seq 1) pinta ENCIMA.
 *   2. Los TRANSLÚCIDOS se emiten lejos→cerca (depth invertido en la
 *      key): rojo (d=0.8) → verde (d=0.5) → azul (d=0.2). El píxel del
 *      centro, donde los tres se solapan, SOLO sale azul-encima si el
 *      orden es correcto (si el orden fuera cercano→lejano el centro
 *      sería rojizo).
 *   3. next_pass (G2): el marco blanco se dibuja INMEDIATAMENTE tras su
 *      material base sin ocupar hueco de cola.
 *
 * Uso: demo_gmat_visual [--shot ruta.png]
 */
#include "raylib.h"

#include "../../modules/gmat/src/gmat.h"

#include <stdio.h>
#include <string.h>

#define W 480
#define H 270

/* colores de escena (el oráculo los espera) */
static Color cMuro = { 60, 60, 70, 255 };
static Color cCaja = { 230, 120, 30, 255 };
static Color cRojo = { 200, 40, 40, 128 };
static Color cVerde = { 40, 200, 40, 128 };
static Color cAzul = { 40, 40, 200, 128 };
static Color cMarco = { 255, 255, 255, 255 };

int main(int argc, char **argv)
{
    const char *shotPath = "glshot.png";
    for (int i = 1; i < argc; i++)
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) shotPath = argv[++i];

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(W, H, "ProtoLab gmat — demo visual (cola = orden de dibujo)");
    SetTargetFPS(60);

    /* sistema del host: cero malloc */
    GMatDef mats[16];
    char names[16 * (GMAT_MAX_NAME + 1)];
    int next[16];
    uint64_t keys[64], tmp_keys[64];
    uint16_t idx[64], tmp_idx[64];
    GMatSystem s;
    GMAT_Init(&s, mats, 16, names, sizeof names, next);
    GMAT_QueueInit(&s, keys, idx, tmp_keys, tmp_idx, 64);

    /* v0.3 (pase F0): instancias de material resueltas a color */
    GMatInst insts[8];
    GMAT_InstInit(&s, insts, 8);

    int mMuro, mCaja, mRojo, mVerde, mAzul, mMarco;
    GMatDef d = { 0 };
    d.name = "muro"; d.cls = GMAT_CL_OPAQUE; d.state.depth_write = true;
    GMAT_Register(&s, &d, &mMuro);
    d.name = "caja"; GMAT_Register(&s, &d, &mCaja);
    d.name = "rojo"; d.state.blend = true; d.state.depth_write = false;
    GMAT_Register(&s, &d, &mRojo);
    d.name = "verde"; GMAT_Register(&s, &d, &mVerde);
    d.name = "azul"; GMAT_Register(&s, &d, &mAzul);
    d.name = "marco"; d.state.blend = false; d.state.depth_write = true;
    GMAT_Register(&s, &d, &mMarco);
    GMAT_SetNextPass(&s, mRojo, mMarco); /* el marco sigue al rojo */

    /* envío DESORDENADO: translúcidos antes que opacos, lejos después que
     * cerca — la cola tiene que devolver el orden correcto */
    GMAT_Submit(&s, mAzul, 0.2f, GMAT_SORT_DEPTH, 10);
    GMAT_Submit(&s, mCaja, 0.5f, GMAT_SORT_SEQ, 11);
    GMAT_Submit(&s, mRojo, 0.8f, GMAT_SORT_DEPTH, 12);
    GMAT_Submit(&s, mVerde, 0.5f, GMAT_SORT_DEPTH, 13);
    GMAT_Submit(&s, mMuro, 0.1f, GMAT_SORT_SEQ, 14);
    GMAT_Sort(&s);

    /* v0.3: dos materiales con distinto shading + dos instancias; el
     * color de cada cuadrado SALE DEL BLOQUE RESUELTO (uniforms como
     * datos: base_color*tint → pantalla) */
    int mLat, mMetal;
    GMatDef sh = { 0 };
    sh.name = "lambert"; sh.cls = GMAT_CL_OPAQUE; sh.shading = GMAT_SH_LAMBERT;
    sh.state.depth_write = true;
    GMAT_Register(&s, &sh, &mLat);
    sh.name = "metal"; sh.shading = GMAT_SH_PHONG;
    GMAT_Register(&s, &sh, &mMetal);
    float cLat[4] = { 0.9f, 0.55f, 0.15f, 1.0f };
    GMAT_SetUniform(&s, mLat, "base_color", cLat, 4);
    float cMet[4] = { 0.25f, 0.35f, 0.85f, 1.0f };
    GMAT_SetUniform(&s, mMetal, "base_color", cMet, 4);
    int iLatA, iLatB, iMetA, iMetB;
    GMAT_InstCreate(&s, mLat, &iLatA);
    GMAT_InstCreate(&s, mLat, &iLatB);
    GMAT_InstCreate(&s, mMetal, &iMetA);
    GMAT_InstCreate(&s, mMetal, &iMetB);
    float tinta[3] = { 0.2f, 1.0f, 0.4f };
    GMAT_InstSet(&s, iLatB, "tint", tinta, 3);
    float tmet[3] = { 1.0f, 0.9f, 0.2f };
    GMAT_InstSet(&s, iMetB, "tint", tmet, 3);
    float bLat[16], bLatB[16], bMet[16], bMetB[16];
    GMAT_InstResolve(&s, iLatA, bLat);
    GMAT_InstResolve(&s, iLatB, bLatB);
    GMAT_InstResolve(&s, iMetA, bMet);
    GMAT_InstResolve(&s, iMetB, bMetB);

    /* invariante: opacos front-to-back por profundidad (muro d=0.1 primero,
     * caja d=0.5 después: la caja pinta ENCIMA del muro) y luego
     * translúcidos lejos→cerca (rojo, verde, azul). Salida != 0 si el
     * sort se rompe. */
    int esperado[5];
    esperado[0] = mMuro; esperado[1] = mCaja;
    esperado[2] = mRojo; esperado[3] = mVerde; esperado[4] = mAzul;
    int fails = 0;
    if (GMAT_QueueCount(&s) != 5) fails++;
    for (int i = 0; i < 5 && i < GMAT_QueueCount(&s); i++)
        if (GMAT_QueueMat(&s, i) != esperado[i]) fails++;
    printf("orden emitido:");
    for (int i = 0; i < GMAT_QueueCount(&s); i++)
        printf(" %s", GMAT_Get(&s, GMAT_QueueMat(&s, i))->name);
    printf(" | draws=%d cambios=%d fallos_orden=%d\n", GMAT_Walk(&s),
           GMAT_Stats(&s)->state_changes, fails);

    long frame = 0;
    while (!WindowShouldClose() && frame < 30) {
        BeginDrawing();
        /* la escena se pinta RECORRIENDO LA COLA ordenada: el orden de las
         * llamadas de dibujo ES el orden que gmat emitió */
        for (int i = 0; i < GMAT_QueueCount(&s); i++) {
            int id = GMAT_QueueMat(&s, i);
            if (id == mMuro) DrawRectangle(0, 0, W, H, cMuro);
            else if (id == mCaja) DrawRectangle(20, 60, 120, 140, cCaja);
            else if (id == mRojo) {
                DrawRectangle(180, 95, 120, 80, cRojo);
                int nx = GMAT_NextPass(&s, id);
                if (nx == mMarco) DrawRectangle(180, 60, 120, 8, cMarco);
            } else if (id == mVerde) DrawRectangle(180, 95, 120, 80, cVerde);
            else if (id == mAzul) DrawRectangle(180, 95, 120, 80, cAzul);
        }
        /* fila v0.3: base vs instancia (el override se VE en pantalla) */
        Color q0 = { (unsigned char)(bLat[0] * 255), (unsigned char)(bLat[1] * 255),
                     (unsigned char)(bLat[2] * 255), 255 };
        Color q1 = { (unsigned char)(bLatB[0] * bLatB[4] * 255),
                     (unsigned char)(bLatB[1] * bLatB[5] * 255),
                     (unsigned char)(bLatB[2] * bLatB[6] * 255), 255 };
        Color q2 = { (unsigned char)(bMet[0] * 255), (unsigned char)(bMet[1] * 255),
                     (unsigned char)(bMet[2] * 255), 255 };
        Color q3 = { (unsigned char)(bMetB[0] * bMetB[8] * 255),
                     (unsigned char)(bMetB[1] * bMetB[9] * 255),
                     (unsigned char)(bMetB[2] * bMetB[10] * 255), 255 };
        DrawRectangle(20, 210, 90, 45, q0);
        DrawRectangle(140, 210, 90, 45, q1);
        DrawRectangle(260, 210, 90, 45, q2);
        DrawRectangle(380, 210, 90, 45, q3);
        EndDrawing();
        if (frame == 29) TakeScreenshot(shotPath);
        frame++;
    }

    printf("gmat demo visual: %s%s\n", fails == 0 ? "OK" : "FALLO",
           " (captura lista)");
    CloseWindow();
    return fails == 0 ? 0 : 1;
}
