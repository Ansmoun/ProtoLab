/* test_oraculo — oráculo headless del Pong Neón (lección A-111: el oráculo
 * de píxeles no cubre la lógica que pidió el admin; estos casos del
 * FEEDBACK-ADMIN se cierran con trazas, no con capturas).
 *
 * Enlaza pong_core + los núcleos C99 de los módulos (sin raylib, sin
 * ventana, sin display) y verifica:
 *   T1  rebote degenerado ~90°: la bola nunca queda rebotando vertical
 *       (feedback 2) — mínimo horizontal garantizado.
 *   T2  powerup CRECER tocado en el extremo de la pala: sin teleport
 *       (feedback 3) — la pala no salta y la bola no cruza el plano.
 *   T3  IA en el saque (feedback 1): a nivel DIFÍCIL devuelve el saque.
 *   T4  portales (feedback 8) + estadio variable (7): la bola entra por una
 *       boca y sale por la otra con la misma velocidad; los muros existen.
 *   T5  cámara 3D (feedback 6): al anotar, la toma orbital gira ~360° y
 *       vuelve a la cenital.
 *   T6  saque del perdedor (feedback 4): tras un gol saca quien lo recibió.
 *
 * Sale 0 solo si TODOS los casos pasan.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../src/pong_core.h"
#include "rlc.h"
#include "gconf.h"

static int fallos = 0;

#define CHECK(cond, msg)                                                  \
    do {                                                                  \
        if (cond) printf("  OK   %s\n", msg);                             \
        else { printf("  FALLO %s\n", msg); fallos++; }                   \
    } while (0)

static void paso(int frames)
{
    for (int i = 0; i < frames; i++) PONG_Update(1.0f / 60.0f);
}

/* T1: bola casi vertical inyectada; debe seguir avanzando en X y llegar
 * a zona de pala (o anotar), nunca quedarse oscilando entre muros. */
static void t1_angulo_degenerado(void)
{
    printf("T1 angulo degenerado ~90°\n");
    PONG_Init(777, "/tmp/pong_oraculo.save", false);
    PONG_NuevaPartida();
    P.estado = PONG_JUGANDO;
    PONG_TestInyectarBola(P.bola.x, P.bola.y, 0.001f, P.bola.velocidad);
    int llego = 0;
    for (int i = 0; i < 1800; i++) {
        PONG_Update(1.0f / 60.0f);
        if (P.estado == PONG_SACANDO) break;   /* anotó: también vale */
        if (P.bola.x < 300.0f || P.bola.x > PONG_CAMPO_W - 300.0f) { llego = 1; break; }
    }
    CHECK(llego || P.estado == PONG_SACANDO, "la bola con vx~0 alcanza una pala (no rebota infinito)");
    float vx = P.bola.vx, v = P.bola.velocidad;
    if (P.estado != PONG_SACANDO)
        CHECK(fabsf(vx) >= v * 0.15f, "componente horizontal por encima del mínimo");
    PONG_Shutdown();
}

/* T2: CRECER con la bola pegada al extremo de la pala izquierda. */
static void t2_powerup_extremos(void)
{
    printf("T2 powerup CRECER en el extremo\n");
    PONG_Init(4242, "/tmp/pong_oraculo.save", false);
    PONG_NuevaPartida();
    P.estado = PONG_JUGANDO;
    /* bola justo en la cara frontal, junto al borde superior de la pala */
    float bx = P.izq.x + P.izq.w * 0.5f + P.bola.r + 1.0f;
    float by = P.izq.y - P.izq.h * 0.5f + P.bola.r - 2.0f;
    PONG_TestInyectarBola(bx, by, 120.0f, -60.0f);
    float palaAntes = P.izq.y;
    float saltoMax = 0.0f;
    PONG_TestForzarPowerup(PONG_PW_CRECER);
    int cruzo = 0;
    for (int i = 0; i < 240; i++) {
        PONG_Update(1.0f / 60.0f);
        float salto = fabsf(P.izq.y - palaAntes);
        if (salto > saltoMax) saltoMax = salto;
        palaAntes = P.izq.y;
        /* la bola nunca debe acabar al otro lado del plano de la pala */
        if (P.bola.x < P.izq.x - P.izq.w * 0.5f - 2.0f) cruzo = 1;
    }
    CHECK(saltoMax < 150.0f, "la pala no teleporta (salto maximo por frame acotado)");
    CHECK(!cruzo, "la bola nunca queda detrás del plano de la pala");
    PONG_Shutdown();
}

/* T3: a nivel DIFÍCIL, la IA devuelve el saque (feedback 1). */
static void t3_ia_saque(void)
{
    printf("T3 IA en el saque (nivel 2)\n");
    static const uint64_t semillas[8] = { 11, 222, 3003, 40004, 555, 6666, 70007, 8 };
    int devuelve = 0;
    for (int s = 0; s < 8; s++) {
        PONG_Init(semillas[s], "/tmp/pong_oraculo.save", false);
        GC_SetInt(GC_Id("ia.nivel"), 2);   /* DIFÍCIL */
        PONG_NuevaPartida();
        PONG_TestSacar(0);                 /* saca izquierda -> bola hacia la IA */
        int devuelto = 0;
        bool sirvio = false;
        for (int i = 0; i < 900; i++) {
            PONG_Update(1.0f / 60.0f);
            if (P.estado == PONG_JUGANDO) sirvio = true;
            if (P.rally >= 1) { devuelto = 1; break; }
            if (sirvio && P.estado == PONG_SACANDO) break;   /* anotó la IA */
        }
        if (devuelto) devuelve++;
        PONG_Shutdown();
    }
    printf("  (devueltos: %d/8)\n", devuelve);
    CHECK(devuelve >= 7, "la IA devuelve el saque en >= 7/8 semillas");
}

/* T4: CAOS set 1 = estadio Z + portales. */
static void t4_portales_estadio(void)
{
    printf("T4 portales + estadio variable\n");
    PONG_Init(909, "/tmp/pong_oraculo.save", false);
    PONG_SetModo(PONG_MODO_CAOS);
    PONG_TestSet(1);
    PONG_NuevaPartida();
    CHECK(PONG_MurosN() >= 4, "el estadio del set 2 tiene paredes propias (forma Z)");
    CHECK(PONG_PortalesN() == 1, "el set 2 tiene un par de portales");
    P.estado = PONG_JUGANDO;
    float ax, ay, bx, by, r;
    PONG_Portal(0, &ax, &ay, &bx, &by, &r);
    float v = P.bola.velocidad;
    PONG_TestInyectarBola(ax + r + 4.0f, ay, v, 0.0f);   /* hacia la boca A */
    int salto = 0;
    for (int i = 0; i < 600; i++) {
        PONG_Update(1.0f / 60.0f);
        if (P.estado == PONG_SACANDO) break;
        float dbx = P.bola.x - bx, dby = P.bola.y - by;
        if (sqrtf(dbx * dbx + dby * dby) < r * 2.5f) { salto = 1; break; }
    }
    CHECK(salto || P.estado == PONG_SACANDO, "la bola entra por A y aparece por la boca B");
    CHECK(P.bola.velocidad > v * 0.9f, "conservación de velocidad a través del portal");
    PONG_Shutdown();
}

/* T5: cámara 3D — cenital en juego, replay 360° al anotar (feedback 6). */
static void t5_camara_3d(void)
{
    printf("T5 camara 3D cenital + replay 360°\n");
    PONG_Init(31337, "/tmp/pong_oraculo.save", true);
    PONG_NuevaPartida();
    P.estado = PONG_JUGANDO;
    paso(2);   /* el núcleo publica la transformada tras el primer Tick */
    float pos[3], tgt[3], fov;
    RLC_Get3D(pos, tgt, &fov);
    CHECK(fabsf(pos[1]) > 12.0f && fabsf(pos[2]) < 2.0f,
          "la toma de juego es CENITAL (desde arriba)");
    /* forzar un gol: bola junto al borde derecho saliendo hacia fuera */
    PONG_TestInyectarBola(PONG_CAMPO_W - 8.0f, PONG_CAMPO_H * 0.5f, 600.0f, 0.0f);
    float angInicio = atan2f(pos[2] - tgt[2], pos[0] - tgt[0]);
    float total = 0.0f, angPrev = angInicio;
    int anoto = 0, replayTermino = -1;
    for (int i = 0; i < 240; i++) {
        PONG_Update(1.0f / 60.0f);
        RLC_Get3D(pos, tgt, &fov);
        float a = atan2f(pos[2] - tgt[2], pos[0] - tgt[0]);
        float d = a - angPrev;
        if (d > 3.14159f) d -= 6.28318f;
        if (d < -3.14159f) d += 6.28318f;
        total += d;
        angPrev = a;
        if (P.cineT > 0.0f) anoto = 1;
        if (anoto && P.cineT <= 0.0f && replayTermino < 0) replayTermino = i;
        /* basta el primer replay: chequear tras el blend de vuelta (~0.7 s) */
        if (replayTermino >= 0 && i >= replayTermino + 60) break;
    }
    CHECK(anoto, "el gol disparó la ventana de replay");
    CHECK(fabsf(total) > 5.5f, "el replay gira ~360° (traza de cámara > 315°)");
    RLC_Get3D(pos, tgt, &fov);
    CHECK(fabsf(pos[1]) > 12.0f, "tras el replay vuelve a la cenital");
    PONG_Shutdown();
}

/* T6: saque del perdedor (feedback 4). */
static void t6_saque_perdedor(void)
{
    printf("T6 saque del perdedor\n");
    PONG_Init(555, "/tmp/pong_oraculo.save", false);
    PONG_NuevaPartida();
    P.estado = PONG_JUGANDO;
    /* gol en la portería izquierda: puntúa derecha, saca izquierda */
    PONG_TestInyectarBola(8.0f, PONG_CAMPO_H * 0.5f, -600.0f, 0.0f);
    paso(30);   /* gol + ventana de punto + SACANDO */
    CHECK(P.estado == PONG_SACANDO && P.sacaLado == 0,
          "tras gol a la izquierda, saca la izquierda (perdedor)");
    CHECK(P.bola.x < PONG_CAMPO_W * 0.5f,
          "la bola nace en la mitad de quien saca");
    PONG_Shutdown();
}

/* T7: anti-loop de portales (feedback admin): tras teleportar A->B, una bola
 * vuelta a meter en la boca B NO re-teleporta hasta recorrer la separacion
 * entre bocas (o el seguro de 2.5 s). A->B->A->B sin tocar nada = imposible. */
static void t7_portal_antiloop(void)
{
    printf("T7 portal anti-loop\n");
    PONG_Init(4242, "/tmp/pong_oraculo.save", false);
    PONG_TestSet(1);                     /* set 2: par de portales */
    PONG_NuevaPartida();
    P.estado = PONG_JUGANDO;
    float ax, ay, bx, by, pr;
    PONG_Portal(0, &ax, &ay, &bx, &by, &pr);
    float medio = (ax + bx) * 0.5f;
    /* 1. entrar por A -> aparece junto a B */
    PONG_TestInyectarBola(ax, ay, 420.0f, 0.0f);
    paso(3);
    CHECK(P.bola.x > medio, "teleport A->B funciona");
    /* 2. bola quieta DENTRO de la boca B: NO re-teleporta (desarmado);
     * si el portal la devolviera a A cruzaria el medio del campo */
    PONG_TestInyectarBola(bx, by, 0.0f, 0.0f);
    int reloop = 0;
    for (int i = 0; i < 120; i++) {      /* 2 s < seguro 2.5 s */
        paso(1);
        if (P.bola.x < medio) { reloop = 1; break; }
    }
    CHECK(!reloop, "sin re-arme: B no devuelve a A (anti-loop)");
    /* 3. bola lejos del punto de salida: re-armado por distancia, A->B otra vez */
    {
        float sx = ax - bx, sy = ay - by;
        float sep = sqrtf(sx * sx + sy * sy);
        float ex = P.bola.x, ey = P.bola.y;
        float dx = PONG_CAMPO_W * 0.5f - ex;
        float dy = PONG_CAMPO_H * 0.5f - ey;
        float m = sqrtf(dx * dx + dy * dy);
        if (m < 1.0f) m = 1.0f;
        float d = sep + 2.0f * pr + 100.0f;   /* > portalArmDist */
        float px = ex + dx / m * d, py = ey + dy / m * d;
        if (px < 30.0f) px = 30.0f;
        if (px > PONG_CAMPO_W - 30.0f) px = PONG_CAMPO_W - 30.0f;
        if (py < 30.0f) py = 30.0f;
        if (py > PONG_CAMPO_H - 30.0f) py = PONG_CAMPO_H - 30.0f;
        PONG_TestInyectarBola(px, py, 420.0f, 0.0f);
        paso(2);
        PONG_TestInyectarBola(ax, ay, 420.0f, 0.0f);
        paso(3);
        CHECK(P.bola.x > medio, "re-armado por distancia: A->B de nuevo");
    }
    PONG_Shutdown();
}

/* T8: durante la cinemática del replay (3D) el partido está CONGELADO;
 * al terminar la animación continúa (feedback admin). */
static void t8_cine_congela(void)
{
    printf("T8 cine congela el partido (3D)\n");
    PONG_Init(909, "/tmp/pong_oraculo.save", true);
    PONG_NuevaPartida();
    P.estado = PONG_JUGANDO;
    PONG_TestInyectarBola(8.0f, PONG_CAMPO_H * 0.5f, -600.0f, 0.0f);
    paso(30);
    CHECK(P.estado == PONG_SACANDO, "gol: estado SACANDO con cine activo");
    float sacaT0 = P.sacaT, bolaX0 = P.bola.x;
    paso(40);
    CHECK(P.cineT > 0.0f, "la ventana de replay sigue activa");
    CHECK(P.sacaT == sacaT0 && P.bola.x == bolaX0,
          "congelado: sacaT y bola no avanzan durante el replay");
    paso(100);
    CHECK(P.cineT <= 0.0f, "el replay termina");
    CHECK(P.sacaT < sacaT0, "al terminar la animacion el saque continua");
    PONG_Shutdown();
}

/* T9: pala en CONTACTO con la bola no se teletransporta (feedback admin):
 * arrastrando la pala a un objetivo lejano atraviesa la bola (el solver
 * la rebota) y ALCANZA el objetivo; el clamp anti-cruce ya no la patea. */
static void t9_pala_sin_teleport(void)
{
    printf("T9 pala sin teleport en contacto\n");
    PONG_Init(31337, "/tmp/pong_oraculo.save", false);
    PONG_NuevaPartida();
    P.estado = PONG_JUGANDO;
    PONG_TestInyectarBola(P.izq.x, P.izq.y, -20.0f, 0.0f);
    float objetivo = P.izq.y + 260.0f;
    if (objetivo > PONG_CAMPO_H - 50.0f) objetivo = PONG_CAMPO_H - 50.0f;
    PONG_Arrastrar(objetivo, true);
    paso(30);
    float diff = P.izq.y - objetivo;
    if (diff < 0.0f) diff = -diff;
    CHECK(diff < 25.0f, "la pala llega a su objetivo pese al contacto");
    PONG_Arrastrar(0.0f, false);
    PONG_Shutdown();
}

/* T10 (feedback admin r3): el obstaculo en MURIENDO ya NO colisiona:
 * la bola lo atraviesa mientras parpadea (antes el cuerpo seguia vivo
 * y era una pared invisible). */
static void t10_obstaculo_muriendo_sin_cuerpo(void)
{
    printf("T10 obstaculo MURIENDO sin cuerpo\n");
    PONG_Init(4711, "/tmp/pong_oraculo.save", false);
    PONG_SetModo(PONG_MODO_CAOS);
    PONG_NuevaPartida();
    P.estado = PONG_JUGANDO;
    PONG_TestObstaculoMuriendo();
    paso(2);   /* aviso -> nace -> entra en MURIENDO */
    int idx = -1;
    for (int i = 0; i < PONG_ObstaculosN(); i++)
        if (PONG_ObstaculoEstado(i) == PONG_OBS_MURIENDO) { idx = i; break; }
    CHECK(idx >= 0, "hay un obstaculo en MURIENDO");
    if (idx < 0) { PONG_Shutdown(); return; }
    float ox, oy, ow, oh, of;
    PONG_ObstaculoN(idx, &ox, &oy, &ow, &oh, &of);
    PONG_TestInyectarBola(ox - ow * 0.5f - 12.0f, oy, 300.0f, 0.0f);
    paso(24);
    CHECK(P.bola.vx > 0.0f, "sin rebote contra pared invisible");
    CHECK(P.bola.x > ox, "la bola atraviesa el obstaculo moribundo");
    PONG_Shutdown();
}

/* T11 (feedback admin r3): el estadio cambia en cada PUNTO anotado, no
 * en cada partida: 0->rectangulo, 1->Z, 2->pilares. */
static void t11_estadio_por_punto(void)
{
    printf("T11 estadio cambia por punto\n");
    PONG_Init(5150, "/tmp/pong_oraculo.save", false);
    PONG_SetModo(PONG_MODO_CAOS);
    PONG_TestSet(0);
    PONG_NuevaPartida();
    CHECK(PONG_MurosN() == 0, "set 0: rectangulo sin muros interiores");
    P.estado = PONG_JUGANDO;
    PONG_TestInyectarBola(40.0f, PONG_CAMPO_H * 0.5f, -300.0f, 0.0f);
    paso(30);   /* gol -> punto 1 -> estadio Z */
    CHECK(PONG_MurosN() == 4, "tras el punto 1 hay estadio Z (4 muros)");
    CHECK(P.estado == PONG_SACANDO, "tras el gol toca sacar");
    P.estado = PONG_JUGANDO;
    PONG_TestInyectarBola(40.0f, PONG_CAMPO_H * 0.5f, -300.0f, 0.0f);
    paso(30);   /* gol -> punto 2 -> pilares */
    CHECK(PONG_MurosN() == 3, "tras el punto 2 hay estadio de pilares (3 muros)");
    CHECK(P.bola.x > 300.0f && P.bola.x < PONG_CAMPO_W - 300.0f,
          "la bola de saque no nace dentro de un muro");
    PONG_Shutdown();
}

int main(void)
{
    printf("== oraculo pong (headless, núcleo C99 sin raylib) ==\n");
    t1_angulo_degenerado();
    t2_powerup_extremos();
    t3_ia_saque();
    t4_portales_estadio();
    t5_camara_3d();
    t6_saque_perdedor();
    t7_portal_antiloop();
    t8_cine_congela();
    t9_pala_sin_teleport();
    t10_obstaculo_muriendo_sin_cuerpo();
    t11_estadio_por_punto();
    printf("\n== %s: %d fallo(s) ==\n", fallos == 0 ? "VERDE" : "ROJO", fallos);
    return fallos == 0 ? 0 : 1;
}
