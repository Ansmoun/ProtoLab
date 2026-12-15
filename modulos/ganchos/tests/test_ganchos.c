/* ganchos — oráculo del módulo 20. Sin ventana, sin dependencias.
 *
 * Cubre: composición jerárquica (padre→hijo→nieto), declaración en datos
 * con tabla completa, padres antes que hijos (error honesto), hospedadores
 * alimentados por frame (y el contrato de resetearse), slots múltiples por
 * ancla, acoplamiento rígido exacto, modo SMOOTH con damp (converge y
 * salta el primer frame), compensación de escala anti-skew, detach (swap),
 * presupuestos FULL, duplicados, salida 2D del mismo núcleo, idempotencia
 * del reloj (dt=0 no mueve nada) y coste: Resolve de 128+128 ≤ 0.05 ms.
 */
#define _POSIX_C_SOURCE 199309L

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "ganchos.h"

static int g_pass;
static int g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) {                                                        \
            g_pass++;                                                      \
        } else {                                                           \
            g_fail++;                                                      \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);         \
        }                                                                  \
    } while (0)

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static GAVec3 v3(float x, float y, float z) {
    GAVec3 v = {x, y, z};
    return v;
}

static GAVec3 v3s(float s) {
    return v3(s, s, s);
}

static GATransform tr(GAVec3 pos, float zrot, GAVec3 scale) {
    GATransform t;
    t.pos = pos;
    t.rot = GA_QuatFromZRot(zrot);
    t.scale = scale;
    return t;
}

static bool nearf(float a, float b, float eps) {
    return fabsf(a - b) <= eps;
}

static bool nearv(GAVec3 a, GAVec3 b, float eps) {
    return nearf(a.x, b.x, eps) && nearf(a.y, b.y, eps) &&
           nearf(a.z, b.z, eps);
}

/* ---------------- tests ------------------------------------------------- */

static void test_composicion_jerarquia(void) {
    CHECK(GA_Init(NULL) == GA_OK);

    /* coche: chasis (hospedador) -> eje delantero -> rueda FL */
    GADef chasis = {"chasis", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GADef eje = {"eje_fl", 0, v3(1.2f, 0, -0.8f), {0, 0, 0, 1}, v3s(1)};
    GADef rueda = {"rueda_fl", 1, v3(0, 0, -0.4f), {0, 0, 0, 1}, v3s(1)};
    CHECK(GA_Define(&chasis) == 0);
    CHECK(GA_Define(&eje) == 1);
    CHECK(GA_Define(&rueda) == 2);
    CHECK(GA_Count() == 3);
    CHECK(GA_Parent(2) == 1 && GA_Parent(1) == 0 && GA_Parent(0) == -1);

    /* el motor mueve el chasis: la rueda viaja pegada, dos niveles */
    GA_SetHostTransform(0, &(GATransform){v3(10, 5, 0), {0, 0, 0, 1}, v3s(1)});
    GA_Resolve(1.0f / 60.0f);
    const GATransform* wR = GA_GetWorld(2);
    CHECK(wR && nearv(wR->pos, v3(11.2f, 5.0f, -1.2f), 1e-5f));

    /* chasis girado 90° Z: el offset local rota con el padre */
    GA_SetHostTransform(0, &(GATransform){v3(0, 0, 0),
                                          GA_QuatFromZRot(1.5707963f),
                                          v3s(1)});
    GA_Resolve(1.0f / 60.0f);
    wR = GA_GetWorld(1);
    CHECK(wR && nearv(wR->pos, v3(0, 1.2f, -0.8f), 1e-4f));

    /* definición con padre no declarado antes: error honesto */
    GADef huerrfano = {"x", 99, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    CHECK(GA_Define(&huerrfano) == -1 && GA_GetError() == GA_ERR_ARG);

    /* duplicado */
    CHECK(GA_Define(&chasis) == -1 && GA_GetError() == GA_ERR_ARG);

    /* nombre inválido */
    GADef sinNombre = {"", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    CHECK(GA_Define(&sinNombre) == -1);

    GA_Shutdown();
}

static void test_tabla_datos(void) {
    CHECK(GA_Init(NULL) == GA_OK);

    /* declaración en datos: la tabla viaja con el modelo, no con el código */
    GADef tabla[] = {
        {"cuerpo", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)},
        {"torso", 0, v3(0, 0, 1.0f), {0, 0, 0, 1}, v3s(1)},
        {"cabeza", 1, v3(0, 0, 0.5f), {0, 0, 0, 1}, v3s(1)},
        {"mano_d", 1, v3(0.6f, 0, 0), {0, 0, 0, 1}, v3s(1)},
    };
    int first = GA_DefineAll(tabla, 4);
    CHECK(first == 0 && GA_Count() == 4);
    CHECK(GA_Id("cabeza") == 2 && GA_Id("mano_d") == 3);
    CHECK(strcmp(GA_Name(3), "mano_d") == 0);
    CHECK(GA_Id("fantasma") == -1);
    CHECK(GA_Name(99) == NULL);
    CHECK(GA_GetLocal(99) == NULL);
    CHECK(GA_GetWorld(-1) == NULL);

    /* SetLocal en caliente: el ancla se reacomoda en la próxima Resolve */
    GATransform nueva = tr(v3(0, 0, 2.0f), 0, v3s(1));
    CHECK(GA_SetLocal(1, &nueva) == GA_OK);
    GA_Resolve(0.0f);
    const GATransform* wC = GA_GetWorld(2);
    CHECK(wC && nearv(wC->pos, v3(0, 0, 2.5f), 1e-5f));
    CHECK(GA_SetLocal(99, &nueva) == GA_ERR_ARG);

    GA_Shutdown();
}

static void test_hosts_y_contrato(void) {
    CHECK(GA_Init(NULL) == GA_OK);
    GADef a = {"raiz", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GADef b = {"hijo", 0, v3(1, 0, 0), {0, 0, 0, 1}, v3s(1)};
    CHECK(GA_DefineAll(&a, 1) == 0);
    CHECK(GA_Define(&b) == 1);

    /* sin alimentar: hospedador en identidad */
    GA_Resolve(0.016f);
    const GATransform* w = GA_GetWorld(1);
    CHECK(w && nearv(w->pos, v3(1, 0, 0), 1e-6f));

    /* SetHostTransform solo en raíces */
    CHECK(GA_SetHostTransform(1, &(GATransform){v3(9, 9, 9), {0, 0, 0, 1},
                                                v3s(1)}) == GA_ERR_ARG);
    CHECK(GA_SetHostTransform(99, NULL) == GA_ERR_ARG);

    /* el contrato: alimentar CADA frame; sin llamada vuelve a identidad */
    CHECK(GA_SetHostTransform(0, &(GATransform){v3(5, 0, 0), {0, 0, 0, 1},
                                                v3s(1)}) == GA_OK);
    GA_Resolve(0.016f);
    CHECK(nearv(GA_GetWorld(1)->pos, v3(6, 0, 0), 1e-6f));
    GA_Resolve(0.016f);
    CHECK(nearv(GA_GetWorld(1)->pos, v3(1, 0, 0), 1e-6f));

    GA_Shutdown();
}

static void test_slots_y_rigido(void) {
    CHECK(GA_Init(NULL) == GA_OK);
    GADef torso = {"torso", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    CHECK(GA_DefineAll(&torso, 1) == 0);

    /* un ancla, varios slots: mochila + hombrera en el mismo torso */
    GAAttachDef mochila = {"mochila", 0, v3(0, 0, 0.3f), {0, 0, 0, 1},
                           v3s(1), GA_RIGID, 0, GA_SCALE_INHERIT};
    GAAttachDef hombrera = {"hombrera", 0, v3(0.4f, 0, 0.4f), {0, 0, 0, 1},
                            v3s(2), GA_RIGID, 0, GA_SCALE_INHERIT};
    int m = GA_Attach(&mochila);
    int h = GA_Attach(&hombrera);
    CHECK(m == 0 && h == 1);

    int ids[4];
    CHECK(GA_AttachmentsOf(0, ids, 4) == 2);
    CHECK(GA_AttachmentsOf(99, ids, 4) == -1);
    CHECK(GA_AttachmentsOf(0, ids, 1) == 1); /* cap respeta el presupuesto */

    /* rígido: la transformada mundial del acoplamiento es EXACTA */
    GA_SetHostTransform(0, &(GATransform){v3(1, 2, 3),
                                          GA_QuatFromZRot(1.5707963f),
                                          v3s(1)});
    GA_Resolve(0.0f);
    const GATransform* wH = GA_GetAttachWorld(h);
    CHECK(wH && nearv(wH->pos, v3(1, 2.4f, 3.4f), 1e-4f));
    CHECK(nearv(wH->scale, v3s(2), 1e-6f)); /* hereda escala 1 * local 2 */

    /* detach con lápidas: ids estables, el otro slot sobrevive */
    CHECK(GA_Detach(m) == GA_OK);
    CHECK(GA_Detach(m) == GA_ERR_NOT_FOUND);
    CHECK(GA_AttachmentsOf(0, ids, 4) == 1);
    CHECK(ids[0] == h); /* el id del superviviente NO cambió */
    CHECK(GA_GetAttachWorld(h) != NULL);
    CHECK(strcmp(GA_Name(0), "torso") == 0);

    /* acoplar a ancla inexistente */
    GAAttachDef mal = {"mal", 99, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1), GA_RIGID,
                       0, GA_SCALE_INHERIT};
    CHECK(GA_Attach(&mal) == -1 && GA_GetError() == GA_ERR_NOT_FOUND);
    /* modo desconocido */
    GAAttachDef modo = {"modo", 0, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1), 7, 0,
                        GA_SCALE_INHERIT};
    CHECK(GA_Attach(&modo) == -1 && GA_GetError() == GA_ERR_TYPE);
    /* el nombre de un acoplamiento desmontado queda LIBRE (lápida) */
    GAAttachDef dup = {"mochila", 0, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1),
                       GA_RIGID, 0, GA_SCALE_INHERIT};
    int reuso = GA_Attach(&dup);
    CHECK(reuso == m); /* reutilizó el slot de la lápida */
    CHECK(GA_Detach(reuso) == GA_OK);
    GAAttachDef dup2 = {"hombrera", 0, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1),
                        GA_RIGID, 0, GA_SCALE_INHERIT};
    CHECK(GA_Attach(&dup2) == -1 && GA_GetError() == GA_ERR_ARG);

    GA_Shutdown();
}

static void test_smooth_damp(void) {
    CHECK(GA_Init(NULL) == GA_OK);
    GADef base = {"base", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    CHECK(GA_DefineAll(&base, 1) == 0);

    GAAttachDef bufanda = {"bufanda", 0, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1),
                           GA_SMOOTH, 8.0f, GA_SCALE_INHERIT};
    int b = GA_Attach(&bufanda);
    CHECK(b == 0);

    /* primer frame: salto directo al objetivo (sin arrastre desde el
     * origen — el acoplamiento nace donde su ancla, no en (0,0,0)) */
    GA_Resolve(1.0f / 60.0f);
    const GATransform* wB = GA_GetAttachWorld(b);
    CHECK(nearf(wB->pos.x, 0.0f, 1e-6f));

    /* la base salta 10 unidades; la bufanda va con retardo */
    GA_SetHostTransform(0, &(GATransform){v3(10, 0, 0), {0, 0, 0, 1}, v3s(1)});
    GA_Resolve(1.0f / 60.0f);
    CHECK(wB->pos.x > 0.5f && wB->pos.x < 9.5f); /* avanzó, no llegó */
    float anterior = wB->pos.x;

    /* converge por frames (el hospedador se alimenta CADA frame) */
    for (int i = 0; i < 200; i++) {
        GA_SetHostTransform(0, &(GATransform){v3(10, 0, 0), {0, 0, 0, 1},
                                              v3s(1)});
        GA_Resolve(1.0f / 60.0f);
    }
    CHECK(nearf(wB->pos.x, 10.0f, 0.05f));
    CHECK(wB->pos.x >= anterior);

    /* dt=0 no mueve nada (idempotencia del reloj) */
    float congelado = wB->pos.x;
    GA_SetHostTransform(0, &(GATransform){v3(10, 0, 0), {0, 0, 0, 1}, v3s(1)});
    GA_Resolve(0.0f);
    CHECK(nearf(wB->pos.x, congelado, 1e-7f));

    /* rotación con nlerp: gira hacia 90° Z y converge */
    for (int i = 0; i < 200; i++) {
        GA_SetHostTransform(0, &(GATransform){v3(10, 0, 0),
                                              GA_QuatFromZRot(1.5707963f),
                                              v3s(1)});
        GA_Resolve(1.0f / 60.0f);
    }
    CHECK(nearf(GA_QuatToZRot(wB->rot), 1.5707963f, 0.01f));

    /* primera vez: salto directo al objetivo, sin arrastrar (0,0,0) */
    GAAttachDef capa = {"capa", 0, v3(3, 0, 0), {0, 0, 0, 1}, v3s(1),
                        GA_SMOOTH, 1.0f, GA_SCALE_INHERIT};
    int c = GA_Attach(&capa);
    GA_SetHostTransform(0, &(GATransform){v3(10, 0, 0), {0, 0, 0, 1}, v3s(1)});
    GA_Resolve(1.0f / 60.0f);
    CHECK(nearf(GA_GetAttachWorld(c)->pos.x, 10.0f + 3.0f, 1e-5f));

    GA_Shutdown();
}

static void test_compensacion_escala(void) {
    CHECK(GA_Init(NULL) == GA_OK);
    GADef gigante = {"gigante", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3(2, 2, 2)};
    CHECK(GA_DefineAll(&gigante, 1) == 0);
    /* el hospedador es raíz: su transformada se alimenta por frame */
    GA_SetHostTransform(0, &(GATransform){v3(0, 0, 0), {0, 0, 0, 1}, v3s(2)});

    /* INHERIT: la escala del padre multiplica (el niño doble de grande) */
    GAAttachDef hereda = {"hereda", 0, v3(1, 0, 0), {0, 0, 0, 1}, v3(1, 1, 1),
                          GA_RIGID, 0, GA_SCALE_INHERIT};
    int h = GA_Attach(&hereda);
    /* COMPENSATE: el hijo mantiene SU escala; la posición sigue escalada */
    GAAttachDef compensa = {"compensa", 0, v3(1, 0, 0), {0, 0, 0, 1},
                            v3(1, 1, 1), GA_RIGID, 0, GA_SCALE_COMPENSATE};
    int c = GA_Attach(&compensa);

    GA_Resolve(0.0f);
    CHECK(nearv(GA_GetAttachWorld(h)->scale, v3s(2), 1e-6f));
    CHECK(nearv(GA_GetAttachWorld(h)->pos, v3(2, 0, 0), 1e-6f));
    CHECK(nearv(GA_GetAttachWorld(c)->scale, v3s(1), 1e-6f)); /* anti-skew */
    CHECK(nearv(GA_GetAttachWorld(c)->pos, v3(2, 0, 0), 1e-6f));

    /* escala NO uniforme del padre: la compensación se nota */
    GA_SetHostTransform(0, &(GATransform){v3(0, 0, 0), {0, 0, 0, 1},
                                          v3(3, 1, 1)});
    GA_Resolve(0.0f);
    CHECK(nearv(GA_GetAttachWorld(c)->scale, v3s(1), 1e-6f));
    CHECK(nearv(GA_GetAttachWorld(c)->pos, v3(3, 0, 0), 1e-6f));
    CHECK(nearv(GA_GetAttachWorld(h)->scale, v3(3, 1, 1), 1e-6f));

    GA_Shutdown();
}

static void test_presupuestos(void) {
    GAConfig cfg;
    cfg.maxAnchors = 4;
    cfg.maxAttachments = 3;
    cfg.smoothDefaultRate = 0;
    CHECK(GA_Init(&cfg) == GA_OK);

    GADef d = {"a", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    for (int i = 0; i < 4; i++) {
        d.nombre = (i == 0) ? "a" : (i == 1) ? "b" : (i == 2) ? "c" : "e";
        CHECK(GA_Define(&d) == i);
    }
    CHECK(GA_Define(&d) == -1 && GA_GetError() == GA_ERR_FULL);

    GAAttachDef ad = {"s1", 0, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1), GA_RIGID, 0,
                      GA_SCALE_INHERIT};
    CHECK(GA_Attach(&ad) == 0);
    ad.nombre = "s2";
    CHECK(GA_Attach(&ad) == 1);
    ad.nombre = "s3";
    CHECK(GA_Attach(&ad) == 2);
    ad.nombre = "s4";
    CHECK(GA_Attach(&ad) == -1 && GA_GetError() == GA_ERR_FULL);

    /* stats coherentes */
    CHECK(GA_GetStats()->anchors == 4);
    CHECK(GA_GetStats()->attachments == 3);

    GA_Shutdown();
}

static void test_salida_2d(void) {
    CHECK(GA_Init(NULL) == GA_OK);
    /* sprite raíz girado 90° y escalado 2; hijo a (1,0): 2D queda (100,52) */
    GADef sprite = {"sprite", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GADef cannon = {"cannon", 0, v3(1, 0, 0), {0, 0, 0, 1}, v3s(1)};
    CHECK(GA_DefineAll(NULL, 0) == -1); /* tabla vacía: error honesto */
    CHECK(GA_Define(&sprite) == 0);
    CHECK(GA_Define(&cannon) == 1);
    GA_SetHostTransform(0, &(GATransform){v3(100, 50, 0),
                                          GA_QuatFromZRot(1.5707963f),
                                          v3s(2)});
    GA_Resolve(0.0f);

    float x, y, rot, sxy;
    GA_Get2D(1, &x, &y, &rot, &sxy);
    CHECK(nearf(x, 100.0f, 1e-3f)); /* (1,0) rotado 90° y escalado 2 */
    CHECK(nearf(y, 52.0f, 1e-3f));
    CHECK(nearf(rot, 1.5707963f, 1e-4f));
    CHECK(nearf(sxy, 2.0f, 1e-5f));

    GA_Get2D(99, &x, &y, &rot, &sxy); /* id malo: no toca salidas */
    CHECK(nearf(x, 100.0f, 1e-3f));

    GA_Shutdown();
}

static void test_coste(void) {
    GAConfig cfg;
    cfg.maxAnchors = 256;
    cfg.maxAttachments = 256;
    cfg.smoothDefaultRate = 0;
    CHECK(GA_Init(&cfg) == GA_OK);

    char nombre[32];
    GADef d;
    d.nombre = nombre;
    d.pos = v3(0.5f, 0, 0);
    d.rot = GA_QuatFromZRot(0.01f);
    d.scale = v3s(1);
    for (int i = 0; i < 128; i++) {
        snprintf(nombre, sizeof nombre, "a%03d", i);
        d.parent = i == 0 ? -1 : i - 1; /* cadena de 128 niveles */
        CHECK(GA_Define(&d) == i);
    }
    GAAttachDef ad;
    ad.pos = v3(0.1f, 0.1f, 0);
    ad.rot = GA_QuatFromZRot(0.02f);
    ad.scale = v3s(1);
    ad.smooth = GA_RIGID;
    ad.rate = 0;
    ad.scaleMode = GA_SCALE_INHERIT;
    for (int i = 0; i < 128; i++) {
        snprintf(nombre, sizeof nombre, "s%03d", i);
        ad.nombre = nombre;
        ad.anchor = i;
        CHECK(GA_Attach(&ad) == i);
    }

    /* alimenta la raíz y mide la pasada completa */
    GA_SetHostTransform(0, &(GATransform){v3(1, 2, 3), {0, 0, 0, 1}, v3s(1)});
    const int REPS = 2000;
    double t0 = now_ms();
    for (int i = 0; i < REPS; i++) GA_Resolve(1.0f / 60.0f);
    double ms = (now_ms() - t0) / REPS;
    printf("coste Resolve (128 anclas en cadena + 128 acoplamientos) = "
           "%.4f ms\n",
           ms);
    CHECK(ms <= 0.05);

    GA_Shutdown();
}

static void test_reinit_limpio(void) {
    CHECK(GA_Init(NULL) == GA_OK);
    GADef a = {"x", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    CHECK(GA_Define(&a) == 0);
    GA_Init(NULL); /* re-init: presupuesto de nuevo, sin estado viejo */
    CHECK(GA_Count() == 0);
    CHECK(GA_Id("x") == -1);
    GA_Shutdown();
    CHECK(GA_Define(&a) == -1);
}

int main(void) {
    test_composicion_jerarquia();
    test_tabla_datos();
    test_hosts_y_contrato();
    test_slots_y_rigido();
    test_smooth_damp();
    test_compensacion_escala();
    test_presupuestos();
    test_salida_2d();
    test_coste();
    test_reinit_limpio();

    printf("\nganchos oráculo: %d pasan, %d fallan\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
