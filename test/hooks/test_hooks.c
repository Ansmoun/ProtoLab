/* test_ganchos.c — ORÁCULO del módulo 20 sobre gtest (framework de la casa).
 *
 * Migración F0: mismos escenarios y checks que el oráculo clásico (353),
 * ahora contabilizados por GTTester (un fallo jamás aborta; GT_ExitCode
 * decide). Nuevo: golden byte a byte del estado final de una escena
 * determinista (../../test/ganchos/golden/determinismo_v1.bin) y presupuesto de Resolve
 * como límite duro (GT_Budget).
 *
 * Cubre: composición jerárquica (padre→hijo→nieto), declaración en datos
 * con tabla completa, padres antes que hijos (error honesto), hospedadores
 * alimentados por frame (y el contrato de resetearse), slots múltiples por
 * ancla, acoplamiento rígido exacto, modo SMOOTH con damp (converge y
 * salta el primer frame), compensación de escala anti-skew, detach (swap),
 * presupuestos FULL, duplicados, salida 2D del mismo núcleo, idempotencia
 * del reloj (dt=0 no mueve nada) y coste: Resolve de 128+128 ≤ 0.05 ms.
 */
#include "ganchos.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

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

static void test_composicion_jerarquia(GTTester* t) {
    GT_CheckEqI64(t, GA_Init(NULL), GA_OK, "init por defecto");

    /* coche: chasis (hospedador) -> eje delantero -> rueda FL */
    GADef chasis = {"chasis", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GADef eje = {"eje_fl", 0, v3(1.2f, 0, -0.8f), {0, 0, 0, 1}, v3s(1)};
    GADef rueda = {"rueda_fl", 1, v3(0, 0, -0.4f), {0, 0, 0, 1}, v3s(1)};
    GT_CheckEqI64(t, GA_Define(&chasis), 0, "id chasis");
    GT_CheckEqI64(t, GA_Define(&eje), 1, "id eje_fl");
    GT_CheckEqI64(t, GA_Define(&rueda), 2, "id rueda_fl");
    GT_CheckEqI64(t, GA_Count(), 3, "3 anclas declaradas");
    GT_Check(t, GA_Parent(2) == 1 && GA_Parent(1) == 0 && GA_Parent(0) == -1,
             "cadena de padres 2->1->0->raiz");

    /* el motor mueve el chasis: la rueda viaja pegada, dos niveles */
    GA_SetHostTransform(0, &(GATransform){v3(10, 5, 0), {0, 0, 0, 1}, v3s(1)});
    GA_Resolve(1.0f / 60.0f);
    const GATransform* wR = GA_GetWorld(2);
    GT_Check(t, wR && nearv(wR->pos, v3(11.2f, 5.0f, -1.2f), 1e-5f),
             "rueda viaja pegada dos niveles (10+1.2, 5, -0.8-0.4)");

    /* chasis girado 90° Z: el offset local rota con el padre */
    GA_SetHostTransform(0, &(GATransform){v3(0, 0, 0),
                                          GA_QuatFromZRot(1.5707963f),
                                          v3s(1)});
    GA_Resolve(1.0f / 60.0f);
    wR = GA_GetWorld(1);
    GT_Check(t, wR && nearv(wR->pos, v3(0, 1.2f, -0.8f), 1e-4f),
             "offset local (1.2,0,-0.8) rota con el padre 90 Z");

    /* definición con padre no declarado antes: error honesto */
    GADef huerrfano = {"x", 99, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GT_Check(t, GA_Define(&huerrfano) == -1 && GA_GetError() == GA_ERR_ARG,
             "padre no declarado antes: GA_ERR_ARG");

    /* duplicado */
    GT_Check(t, GA_Define(&chasis) == -1 && GA_GetError() == GA_ERR_ARG,
             "nombre duplicado: GA_ERR_ARG");

    /* nombre inválido */
    GADef sinNombre = {"", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GT_CheckEqI64(t, GA_Define(&sinNombre), -1, "nombre vacío rechazado");

    GA_Shutdown();
}

static void test_tabla_datos(GTTester* t) {
    GT_CheckEqI64(t, GA_Init(NULL), GA_OK, "init por defecto");

    /* declaración en datos: la tabla viaja con el modelo, no con el código */
    GADef tabla[] = {
        {"cuerpo", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)},
        {"torso", 0, v3(0, 0, 1.0f), {0, 0, 0, 1}, v3s(1)},
        {"cabeza", 1, v3(0, 0, 0.5f), {0, 0, 0, 1}, v3s(1)},
        {"mano_d", 1, v3(0.6f, 0, 0), {0, 0, 0, 1}, v3s(1)},
    };
    int first = GA_DefineAll(tabla, 4);
    GT_Check(t, first == 0 && GA_Count() == 4,
             "DefineAll: primer id 0 y 4 anclas");
    GT_Check(t, GA_Id("cabeza") == 2 && GA_Id("mano_d") == 3,
             "ids por nombre: cabeza=2, mano_d=3");
    GT_Check(t, strcmp(GA_Name(3), "mano_d") == 0, "Name(3) = mano_d");
    GT_CheckEqI64(t, GA_Id("fantasma"), -1, "nombre no declarado: -1");
    GT_Check(t, GA_Name(99) == NULL, "id fuera de rango: Name NULL");
    GT_Check(t, GA_GetLocal(99) == NULL, "id fuera de rango: GetLocal NULL");
    GT_Check(t, GA_GetWorld(-1) == NULL, "id negativo: GetWorld NULL");

    /* SetLocal en caliente: el ancla se reacomoda en la próxima Resolve */
    GATransform nueva = tr(v3(0, 0, 2.0f), 0, v3s(1));
    GT_CheckEqI64(t, GA_SetLocal(1, &nueva), GA_OK, "SetLocal en caliente");
    GA_Resolve(0.0f);
    const GATransform* wC = GA_GetWorld(2);
    GT_Check(t, wC && nearv(wC->pos, v3(0, 0, 2.5f), 1e-5f),
             "cabeza recomuesta tras SetLocal del torso (2.0+0.5)");
    GT_CheckEqI64(t, GA_SetLocal(99, &nueva), GA_ERR_ARG,
                  "SetLocal de id malo: GA_ERR_ARG");

    GA_Shutdown();
}

static void test_hosts_y_contrato(GTTester* t) {
    GT_CheckEqI64(t, GA_Init(NULL), GA_OK, "init por defecto");
    GADef a = {"raiz", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GADef b = {"hijo", 0, v3(1, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GT_CheckEqI64(t, GA_DefineAll(&a, 1), 0, "raiz declarada");
    GT_CheckEqI64(t, GA_Define(&b), 1, "hijo declarado");

    /* sin alimentar: hospedador en identidad */
    GA_Resolve(0.016f);
    const GATransform* w = GA_GetWorld(1);
    GT_Check(t, w && nearv(w->pos, v3(1, 0, 0), 1e-6f),
             "sin alimentar: hospedador en identidad");

    /* SetHostTransform solo en raíces */
    GT_Check(t, GA_SetHostTransform(1, &(GATransform){v3(9, 9, 9), {0, 0, 0, 1},
                                                      v3s(1)}) == GA_ERR_ARG,
             "SetHostTransform en no-raíz: GA_ERR_ARG");
    GT_CheckEqI64(t, GA_SetHostTransform(99, NULL), GA_ERR_ARG,
                  "SetHostTransform de id malo: GA_ERR_ARG");

    /* el contrato: alimentar CADA frame; sin llamada vuelve a identidad */
    GT_Check(t, GA_SetHostTransform(0, &(GATransform){v3(5, 0, 0), {0, 0, 0, 1},
                                                      v3s(1)}) == GA_OK,
             "SetHostTransform de raíz: OK");
    GA_Resolve(0.016f);
    GT_Check(t, nearv(GA_GetWorld(1)->pos, v3(6, 0, 0), 1e-6f),
             "hijo sigue al hospedador alimentado (5+1)");
    GA_Resolve(0.016f);
    GT_Check(t, nearv(GA_GetWorld(1)->pos, v3(1, 0, 0), 1e-6f),
             "sin re-alimentar vuelve a identidad (contrato)");

    GA_Shutdown();
}

static void test_slots_y_rigido(GTTester* t) {
    GT_CheckEqI64(t, GA_Init(NULL), GA_OK, "init por defecto");
    GADef torso = {"torso", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GT_CheckEqI64(t, GA_DefineAll(&torso, 1), 0, "torso declarado");

    /* un ancla, varios slots: mochila + hombrera en el mismo torso */
    GAAttachDef mochila = {"mochila", 0, v3(0, 0, 0.3f), {0, 0, 0, 1},
                           v3s(1), GA_RIGID, 0, GA_SCALE_INHERIT};
    GAAttachDef hombrera = {"hombrera", 0, v3(0.4f, 0, 0.4f), {0, 0, 0, 1},
                            v3s(2), GA_RIGID, 0, GA_SCALE_INHERIT};
    int m = GA_Attach(&mochila);
    int h = GA_Attach(&hombrera);
    GT_Check(t, m == 0 && h == 1, "dos slots: ids 0 y 1");

    int ids[4];
    GT_CheckEqI64(t, GA_AttachmentsOf(0, ids, 4), 2, "2 acoplamientos vivos");
    GT_CheckEqI64(t, GA_AttachmentsOf(99, ids, 4), -1,
                  "ancla inexistente: -1");
    GT_CheckEqI64(t, GA_AttachmentsOf(0, ids, 1), 1,
                  "cap respeta el presupuesto");

    /* rígido: la transformada mundial del acoplamiento es EXACTA */
    GA_SetHostTransform(0, &(GATransform){v3(1, 2, 3),
                                          GA_QuatFromZRot(1.5707963f),
                                          v3s(1)});
    GA_Resolve(0.0f);
    const GATransform* wH = GA_GetAttachWorld(h);
    GT_Check(t, wH && nearv(wH->pos, v3(1, 2.4f, 3.4f), 1e-4f),
             "rígido exacto: (0.4,0,0.4) rotado 90 Z desde (1,2,3)");
    GT_Check(t, nearv(wH->scale, v3s(2), 1e-6f),
             "hereda escala 1 * local 2");

    /* detach con lápidas: ids estables, el otro slot sobrevive */
    GT_CheckEqI64(t, GA_Detach(m), GA_OK, "detach del primer slot");
    GT_CheckEqI64(t, GA_Detach(m), GA_ERR_NOT_FOUND, "doble detach: lápida");
    GT_CheckEqI64(t, GA_AttachmentsOf(0, ids, 4), 1, "queda 1 tras detach");
    GT_CheckEqI64(t, ids[0], h, "el id del superviviente NO cambió");
    GT_Check(t, GA_GetAttachWorld(h) != NULL,
             "superviviente sigue consultable");
    GT_Check(t, strcmp(GA_Name(0), "torso") == 0, "el ancla sigue intacta");

    /* acoplar a ancla inexistente */
    GAAttachDef mal = {"mal", 99, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1), GA_RIGID,
                       0, GA_SCALE_INHERIT};
    GT_Check(t, GA_Attach(&mal) == -1 && GA_GetError() == GA_ERR_NOT_FOUND,
             "acoplar a ancla inexistente: GA_ERR_NOT_FOUND");
    /* modo desconocido */
    GAAttachDef modo = {"modo", 0, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1), 7, 0,
                        GA_SCALE_INHERIT};
    GT_Check(t, GA_Attach(&modo) == -1 && GA_GetError() == GA_ERR_TYPE,
             "modo desconocido: GA_ERR_TYPE");
    /* el nombre de un acoplamiento desmontado queda LIBRE (lápida) */
    GAAttachDef dup = {"mochila", 0, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1),
                       GA_RIGID, 0, GA_SCALE_INHERIT};
    int reuso = GA_Attach(&dup);
    GT_CheckEqI64(t, reuso, m, "el slot de la lápida se reutilizó");
    GT_CheckEqI64(t, GA_Detach(reuso), GA_OK, "detach del slot reutilizado");
    GAAttachDef dup2 = {"hombrera", 0, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1),
                        GA_RIGID, 0, GA_SCALE_INHERIT};
    GT_Check(t, GA_Attach(&dup2) == -1 && GA_GetError() == GA_ERR_ARG,
             "nombre de acoplamiento VIVO duplicado: GA_ERR_ARG");

    GA_Shutdown();
}

static void test_smooth_damp(GTTester* t) {
    GT_CheckEqI64(t, GA_Init(NULL), GA_OK, "init por defecto");
    GADef base = {"base", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GT_CheckEqI64(t, GA_DefineAll(&base, 1), 0, "base declarada");

    GAAttachDef bufanda = {"bufanda", 0, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1),
                           GA_SMOOTH, 8.0f, GA_SCALE_INHERIT};
    int b = GA_Attach(&bufanda);
    GT_CheckEqI64(t, b, 0, "bufanda acoplada");

    /* primer frame: salto directo al objetivo (sin arrastre desde el
     * origen — el acoplamiento nace donde su ancla, no en (0,0,0)) */
    GA_Resolve(1.0f / 60.0f);
    const GATransform* wB = GA_GetAttachWorld(b);
    GT_Check(t, nearf(wB->pos.x, 0.0f, 1e-6f),
             "primer frame: nace en su ancla, no en (0,0,0)");

    /* la base salta 10 unidades; la bufanda va con retardo */
    GA_SetHostTransform(0, &(GATransform){v3(10, 0, 0), {0, 0, 0, 1}, v3s(1)});
    GA_Resolve(1.0f / 60.0f);
    GT_Check(t, wB->pos.x > 0.5f && wB->pos.x < 9.5f,
             "avanzó, no llegó (damp con retardo)");
    float anterior = wB->pos.x;

    /* converge por frames (el hospedador se alimenta CADA frame) */
    for (int i = 0; i < 200; i++) {
        GA_SetHostTransform(0, &(GATransform){v3(10, 0, 0), {0, 0, 0, 1},
                                              v3s(1)});
        GA_Resolve(1.0f / 60.0f);
    }
    GT_Check(t, nearf(wB->pos.x, 10.0f, 0.05f), "SMOOTH converge a 10");
    GT_Check(t, wB->pos.x >= anterior, "convergencia monótona");

    /* dt=0 no mueve nada (idempotencia del reloj) */
    float congelado = wB->pos.x;
    GA_SetHostTransform(0, &(GATransform){v3(10, 0, 0), {0, 0, 0, 1}, v3s(1)});
    GA_Resolve(0.0f);
    GT_Check(t, nearf(wB->pos.x, congelado, 1e-7f),
             "dt=0 congelado (idempotencia del reloj)");

    /* rotación con nlerp: gira hacia 90° Z y converge */
    for (int i = 0; i < 200; i++) {
        GA_SetHostTransform(0, &(GATransform){v3(10, 0, 0),
                                              GA_QuatFromZRot(1.5707963f),
                                              v3s(1)});
        GA_Resolve(1.0f / 60.0f);
    }
    GT_Check(t, nearf(GA_QuatToZRot(wB->rot), 1.5707963f, 0.01f),
             "nlerp converge a 90 Z");

    /* primera vez: salto directo al objetivo, sin arrastrar (0,0,0) */
    GAAttachDef capa = {"capa", 0, v3(3, 0, 0), {0, 0, 0, 1}, v3s(1),
                        GA_SMOOTH, 1.0f, GA_SCALE_INHERIT};
    int c = GA_Attach(&capa);
    GA_SetHostTransform(0, &(GATransform){v3(10, 0, 0), {0, 0, 0, 1}, v3s(1)});
    GA_Resolve(1.0f / 60.0f);
    GT_Check(t, nearf(GA_GetAttachWorld(c)->pos.x, 10.0f + 3.0f, 1e-5f),
             "SMOOTH nuevo: salto directo a su objetivo");

    GA_Shutdown();
}

static void test_compensacion_escala(GTTester* t) {
    GT_CheckEqI64(t, GA_Init(NULL), GA_OK, "init por defecto");
    GADef gigante = {"gigante", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3(2, 2, 2)};
    GT_CheckEqI64(t, GA_DefineAll(&gigante, 1), 0, "gigante declarado");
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
    GT_Check(t, nearv(GA_GetAttachWorld(h)->scale, v3s(2), 1e-6f),
             "INHERIT: escala del padre multiplica");
    GT_Check(t, nearv(GA_GetAttachWorld(h)->pos, v3(2, 0, 0), 1e-6f),
             "INHERIT: posición escalada");
    GT_Check(t, nearv(GA_GetAttachWorld(c)->scale, v3s(1), 1e-6f),
             "COMPENSATE: mantiene SU escala (anti-skew)");
    GT_Check(t, nearv(GA_GetAttachWorld(c)->pos, v3(2, 0, 0), 1e-6f),
             "COMPENSATE: la posición SÍ sigue escalada");

    /* escala NO uniforme del padre: la compensación se nota */
    GA_SetHostTransform(0, &(GATransform){v3(0, 0, 0), {0, 0, 0, 1},
                                          v3(3, 1, 1)});
    GA_Resolve(0.0f);
    GT_Check(t, nearv(GA_GetAttachWorld(c)->scale, v3s(1), 1e-6f),
             "escala no uniforme: COMPENSATE sigue en 1");
    GT_Check(t, nearv(GA_GetAttachWorld(c)->pos, v3(3, 0, 0), 1e-6f),
             "escala no uniforme: posición sigue al padre");
    GT_Check(t, nearv(GA_GetAttachWorld(h)->scale, v3(3, 1, 1), 1e-6f),
             "escala no uniforme: INHERIT la hereda tal cual");

    GA_Shutdown();
}

static void test_presupuestos(GTTester* t) {
    GAConfig cfg;
    cfg.maxAnchors = 4;
    cfg.maxAttachments = 3;
    cfg.smoothDefaultRate = 0;
    GT_CheckEqI64(t, GA_Init(&cfg), GA_OK, "init con presupuesto 4/3");

    GADef d = {"a", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    const char* nombres[4] = {"a", "b", "c", "e"};
    for (int i = 0; i < 4; i++) {
        d.nombre = nombres[i];
        GT_CheckEqI64(t, GA_Define(&d), i, "ancla dentro del presupuesto");
    }
    GT_Check(t, GA_Define(&d) == -1 && GA_GetError() == GA_ERR_FULL,
             "quinta ancla: GA_ERR_FULL");

    GAAttachDef ad = {"s1", 0, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1), GA_RIGID, 0,
                      GA_SCALE_INHERIT};
    GT_CheckEqI64(t, GA_Attach(&ad), 0, "slot 1");
    ad.nombre = "s2";
    GT_CheckEqI64(t, GA_Attach(&ad), 1, "slot 2");
    ad.nombre = "s3";
    GT_CheckEqI64(t, GA_Attach(&ad), 2, "slot 3");
    ad.nombre = "s4";
    GT_Check(t, GA_Attach(&ad) == -1 && GA_GetError() == GA_ERR_FULL,
             "cuarto acoplamiento: GA_ERR_FULL");

    /* stats coherentes */
    GT_CheckEqU64(t, GA_GetStats()->anchors, 4, "stats: 4 anclas");
    GT_CheckEqU64(t, GA_GetStats()->attachments, 3, "stats: 3 acoplamientos");

    GA_Shutdown();
}

static void test_salida_2d(GTTester* t) {
    GT_CheckEqI64(t, GA_Init(NULL), GA_OK, "init por defecto");
    /* sprite raíz girado 90° y escalado 2; hijo a (1,0): 2D queda (100,52) */
    GADef sprite = {"sprite", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GADef cannon = {"cannon", 0, v3(1, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GT_CheckEqI64(t, GA_DefineAll(NULL, 0), -1, "tabla vacía: error honesto");
    GT_CheckEqI64(t, GA_Define(&sprite), 0, "sprite declarado");
    GT_CheckEqI64(t, GA_Define(&cannon), 1, "cannon declarado");
    GA_SetHostTransform(0, &(GATransform){v3(100, 50, 0),
                                          GA_QuatFromZRot(1.5707963f),
                                          v3s(2)});
    GA_Resolve(0.0f);

    float x, y, rot, sxy;
    GA_Get2D(1, &x, &y, &rot, &sxy);
    GT_Check(t, nearf(x, 100.0f, 1e-3f), "2D x: (1,0) rotado 90 y escalado 2");
    GT_Check(t, nearf(y, 52.0f, 1e-3f), "2D y");
    GT_Check(t, nearf(rot, 1.5707963f, 1e-4f), "2D rot");
    GT_Check(t, nearf(sxy, 2.0f, 1e-5f), "2D escala XY");

    GA_Get2D(99, &x, &y, &rot, &sxy); /* id malo: no toca salidas */
    GT_Check(t, nearf(x, 100.0f, 1e-3f), "id malo: no toca las salidas");

    GA_Shutdown();
}

static void test_coste(GTTester* t) {
    GAConfig cfg;
    cfg.maxAnchors = 256;
    cfg.maxAttachments = 256;
    cfg.smoothDefaultRate = 0;
    GT_CheckEqI64(t, GA_Init(&cfg), GA_OK, "init 256/256");

    char nombre[32];
    GADef d;
    d.nombre = nombre;
    d.pos = v3(0.5f, 0, 0);
    d.rot = GA_QuatFromZRot(0.01f);
    d.scale = v3s(1);
    for (int i = 0; i < 128; i++) {
        snprintf(nombre, sizeof nombre, "a%03d", i);
        d.parent = i == 0 ? -1 : i - 1; /* cadena de 128 niveles */
        GT_CheckEqI64(t, GA_Define(&d), i, "ancla de la cadena");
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
        GT_CheckEqI64(t, GA_Attach(&ad), i, "acoplamiento del banco");
    }

    /* alimenta la raíz y mide la pasada completa (límite duro GT_Budget) */
    GA_SetHostTransform(0, &(GATransform){v3(1, 2, 3), {0, 0, 0, 1}, v3s(1)});
    const int REPS = 2000;
    double t0 = GT_NowMs();
    for (int i = 0; i < REPS; i++) GA_Resolve(1.0f / 60.0f);
    double ms = (GT_NowMs() - t0) / REPS;
    printf("coste Resolve (128 anclas en cadena + 128 acoplamientos) = "
           "%.4f ms\n",
           ms);
    GT_Budget(t, "Resolve 128+128", ms, 0.05);

    GA_Shutdown();
}

static void test_reinit_limpio(GTTester* t) {
    GT_CheckEqI64(t, GA_Init(NULL), GA_OK, "init");
    GADef a = {"x", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GT_CheckEqI64(t, GA_Define(&a), 0, "ancla x declarada");
    GA_Init(NULL); /* re-init: presupuesto de nuevo, sin estado viejo */
    GT_CheckEqI64(t, GA_Count(), 0, "re-init: cero anclas");
    GT_CheckEqI64(t, GA_Id("x"), -1, "re-init: schema limpio");
    GA_Shutdown();
    GT_CheckEqI64(t, GA_Define(&a), -1, "tras Shutdown: nada se define");
}

/* ---------------- determinismo: golden byte a byte ---------------------- */

/* Escena fija con componentes BINARIAS (tablas, sin deriva FP): 2 raíces,
 * 6 hijas en árbol mezclado, 8 acoplamientos RIGID/SMOOTH. 120 pasos con
 * dt binarios 1/64 y 1/128 alternados y hospedadores alimentados de las
 * tablas. El estado final completo (todas las mundiales de anclas y
 * acoplamientos) se compara byte a byte contra la golden. */
#define D_RAICES 2
#define D_HIJAS 6
#define D_ANCLAS (D_RAICES + D_HIJAS)
#define D_ATTACH 8
#define D_PASOS 120

static const float D_POS[6] = {-2.0f, -0.5f, 0.0f, 0.5f, 1.0f, 2.0f};
static const float D_ANG[4] = {-1.0f, -0.25f, 0.25f, 1.0f};
static const float D_SC[3] = {0.5f, 1.0f, 2.0f};

static GAVec3 d_vec3(uint32_t bits, const float* vals, int n) {
    GAVec3 v;
    v.x = vals[bits % (uint32_t)n];
    v.y = vals[(bits >> 4) % (uint32_t)n];
    v.z = vals[(bits >> 8) % (uint32_t)n];
    return v;
}

static void test_determinismo_golden(GTTester* t) {
    GT_CheckEqI64(t, GA_Init(NULL), GA_OK, "init de la escena golden");

    int ancla[D_ANCLAS] = {0};
    for (int i = 0; i < D_RAICES; i++) {
        GADef d;
        char nom[GA_MAX_NAME + 1];
        memset(&d, 0, sizeof d);
        snprintf(nom, sizeof nom, "gra%d", i);
        d.nombre = nom;
        d.parent = -1;
        d.scale = v3s(1);
        ancla[i] = GA_Define(&d);
        GT_Check(t, ancla[i] == i, "raíz golden declarada");
    }
    for (int i = 0; i < D_HIJAS; i++) {
        GADef d;
        char nom[GA_MAX_NAME + 1];
        memset(&d, 0, sizeof d);
        snprintf(nom, sizeof nom, "ghi%d", i);
        d.nombre = nom;
        /* par: cuelga de una raíz; impar: de la hija anterior (árbol
         * mezclado, SIEMPRE con padre ya declarado) */
        d.parent = (i % 2 == 0) ? ancla[i / 2 % D_RAICES]
                                : ancla[D_RAICES + i - 1];
        d.pos = d_vec3((uint32_t)(i * 131 + 7), D_POS, 6);
        d.rot = GA_QuatFromAxisAngle(d_vec3((uint32_t)(i * 17 + 1), D_POS, 6),
                                     D_ANG[i % 4]);
        d.scale = v3s(D_SC[i % 3]);
        ancla[D_RAICES + i] = GA_Define(&d);
        GT_Check(t, ancla[D_RAICES + i] == D_RAICES + i,
                 "hija golden declarada");
    }

    int att[D_ATTACH];
    for (int i = 0; i < D_ATTACH; i++) {
        GAAttachDef a;
        char nom[GA_MAX_NAME + 1];
        memset(&a, 0, sizeof a);
        snprintf(nom, sizeof nom, "gat%d", i);
        a.nombre = nom;
        a.anchor = ancla[i % D_ANCLAS];
        a.pos = d_vec3((uint32_t)(i * 29 + 3), D_POS, 6);
        a.rot = GA_QuatFromAxisAngle(d_vec3((uint32_t)(i * 11 + 5), D_POS, 6),
                                     D_ANG[(i + 1) % 4]);
        a.scale = v3s(D_SC[(i + 1) % 3]);
        a.smooth = (i % 2) ? GA_SMOOTH : GA_RIGID;
        a.rate = (i % 2) ? D_SC[i % 3] * 8.0f : 0.0f;
        a.scaleMode = (i % 3) ? GA_SCALE_INHERIT : GA_SCALE_COMPENSATE;
        att[i] = GA_Attach(&a);
        GT_Check(t, att[i] == i, "acoplamiento golden declarado");
    }

    /* 120 pasos: dt binarios alternados, hospedadores de las tablas */
    for (int s = 0; s < D_PASOS; s++) {
        for (int r = 0; r < D_RAICES; r++) {
            GATransform host;
            host.pos = d_vec3((uint32_t)((s * 4 + r * 97 + 1)), D_POS, 6);
            host.rot = GA_QuatFromAxisAngle(
                d_vec3((uint32_t)((s + r * 13 + 2)), D_POS, 6),
                D_ANG[(s + r) % 4]);
            host.scale = v3s(D_SC[(s + r) % 3]);
            GA_SetHostTransform(ancla[r], &host);
        }
        GA_Resolve((s % 2) ? (1.0f / 128.0f) : (1.0f / 64.0f));
    }

    /* estado final completo: cabecera + mundiales de anclas + acoplamientos
     * (solo datos deterministas; el coste medido del stats NO viaja) */
    uint8_t buf[4096];
    size_t off = 0;
    const uint32_t magic = 0x47414331u; /* "GAC1" */
    const uint32_t nAnclas = D_ANCLAS, nAtt = D_ATTACH, nPasos = D_PASOS;
    memcpy(buf + off, &magic, sizeof magic);
    off += sizeof magic;
    memcpy(buf + off, &nAnclas, sizeof nAnclas);
    off += sizeof nAnclas;
    memcpy(buf + off, &nAtt, sizeof nAtt);
    off += sizeof nAtt;
    memcpy(buf + off, &nPasos, sizeof nPasos);
    off += sizeof nPasos;
    for (int i = 0; i < D_ANCLAS; i++) {
        memcpy(buf + off, GA_GetWorld(ancla[i]), sizeof(GATransform));
        off += sizeof(GATransform);
    }
    for (int i = 0; i < D_ATTACH; i++) {
        memcpy(buf + off, GA_GetAttachWorld(att[i]), sizeof(GATransform));
        off += sizeof(GATransform);
    }
    GT_Golden(t, "../../test/ganchos/golden/determinismo_v1.bin", buf, off);

    GA_Shutdown();
}

int main(void) {
    GTTester* t = GT_New("ganchos oráculo");

    test_composicion_jerarquia(t);
    test_tabla_datos(t);
    test_hosts_y_contrato(t);
    test_slots_y_rigido(t);
    test_smooth_damp(t);
    test_compensacion_escala(t);
    test_presupuestos(t);
    test_salida_2d(t);
    test_coste(t);
    test_reinit_limpio(t);
    test_determinismo_golden(t);

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
