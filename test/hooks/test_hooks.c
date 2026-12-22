/* test_hooks.c — ORÁCULO del módulo 20 sobre gtest (framework de la casa).
 *
 * Migración F0: mismos escenarios y checks que el oráculo clásico (353),
 * ahora contabilizados por GTTester (un fallo jamás aborta; GT_ExitCode
 * decide). Nuevo: golden byte a byte del estado final de una escena
 * determinista (../../test/hooks/golden/determinism_v1.bin) y presupuesto de Resolve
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
#include "hooks.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static GHVec3 v3(float x, float y, float z) {
    GHVec3 v = {x, y, z};
    return v;
}

static GHVec3 v3s(float s) {
    return v3(s, s, s);
}

static GHTransform tr(GHVec3 pos, float zrot, GHVec3 scale) {
    GHTransform t;
    t.pos = pos;
    t.rot = GH_QuatFromZRot(zrot);
    t.scale = scale;
    return t;
}

static bool nearf(float a, float b, float eps) {
    return fabsf(a - b) <= eps;
}

static bool nearv(GHVec3 a, GHVec3 b, float eps) {
    return nearf(a.x, b.x, eps) && nearf(a.y, b.y, eps) &&
           nearf(a.z, b.z, eps);
}

/* ---------------- tests ------------------------------------------------- */

static void test_composicion_jerarquia(GTTester* t) {
    GT_CheckEqI64(t, GH_Init(NULL), GH_OK, "init por defecto");

    /* coche: chasis (hospedador) -> eje delantero -> rueda FL */
    GHDef chasis = {"chasis", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GHDef axis = {"eje_fl", 0, v3(1.2f, 0, -0.8f), {0, 0, 0, 1}, v3s(1)};
    GHDef rueda = {"rueda_fl", 1, v3(0, 0, -0.4f), {0, 0, 0, 1}, v3s(1)};
    GT_CheckEqI64(t, GH_Define(&chasis), 0, "id chasis");
    GT_CheckEqI64(t, GH_Define(&axis), 1, "id eje_fl");
    GT_CheckEqI64(t, GH_Define(&rueda), 2, "id rueda_fl");
    GT_CheckEqI64(t, GH_Count(), 3, "3 anclas declaradas");
    GT_Check(t, GH_Parent(2) == 1 && GH_Parent(1) == 0 && GH_Parent(0) == -1,
             "cadena de padres 2->1->0->raiz");

    /* el motor mueve el chasis: la rueda viaja pegada, dos niveles */
    GH_SetHostTransform(0, &(GHTransform){v3(10, 5, 0), {0, 0, 0, 1}, v3s(1)});
    GH_Resolve(1.0f / 60.0f);
    const GHTransform* wR = GH_GetWorld(2);
    GT_Check(t, wR && nearv(wR->pos, v3(11.2f, 5.0f, -1.2f), 1e-5f),
             "rueda viaja pegada dos niveles (10+1.2, 5, -0.8-0.4)");

    /* chasis girado 90° Z: el offset local rota con el padre */
    GH_SetHostTransform(0, &(GHTransform){v3(0, 0, 0),
                                          GH_QuatFromZRot(1.5707963f),
                                          v3s(1)});
    GH_Resolve(1.0f / 60.0f);
    wR = GH_GetWorld(1);
    GT_Check(t, wR && nearv(wR->pos, v3(0, 1.2f, -0.8f), 1e-4f),
             "offset local (1.2,0,-0.8) rota con el padre 90 Z");

    /* definición con padre no declarado antes: error honesto */
    GHDef huerrfano = {"x", 99, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GT_Check(t, GH_Define(&huerrfano) == -1 && GH_GetError() == GH_ERR_ARG,
             "padre no declarado antes: GA_ERR_ARG");

    /* duplicado */
    GT_Check(t, GH_Define(&chasis) == -1 && GH_GetError() == GH_ERR_ARG,
             "nombre duplicado: GA_ERR_ARG");

    /* nombre inválido */
    GHDef unnamed = {"", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GT_CheckEqI64(t, GH_Define(&unnamed), -1, "nombre vacío rechazado");

    GH_Shutdown();
}

static void test_table_data(GTTester* t) {
    GT_CheckEqI64(t, GH_Init(NULL), GH_OK, "init por defecto");

    /* declaración en datos: la tabla viaja con el modelo, no con el código */
    GHDef table[] = {
        {"cuerpo", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)},
        {"torso", 0, v3(0, 0, 1.0f), {0, 0, 0, 1}, v3s(1)},
        {"cabeza", 1, v3(0, 0, 0.5f), {0, 0, 0, 1}, v3s(1)},
        {"mano_d", 1, v3(0.6f, 0, 0), {0, 0, 0, 1}, v3s(1)},
    };
    int first = GH_DefineAll(table, 4);
    GT_Check(t, first == 0 && GH_Count() == 4,
             "DefineAll: primer id 0 y 4 anclas");
    GT_Check(t, GH_Id("cabeza") == 2 && GH_Id("mano_d") == 3,
             "ids por nombre: cabeza=2, mano_d=3");
    GT_Check(t, strcmp(GH_Name(3), "mano_d") == 0, "Name(3) = mano_d");
    GT_CheckEqI64(t, GH_Id("fantasma"), -1, "nombre no declarado: -1");
    GT_Check(t, GH_Name(99) == NULL, "id fuera de rango: Name NULL");
    GT_Check(t, GH_GetLocal(99) == NULL, "id fuera de rango: GetLocal NULL");
    GT_Check(t, GH_GetWorld(-1) == NULL, "id negativo: GetWorld NULL");

    /* SetLocal en caliente: el ancla se reacomoda en la próxima Resolve */
    GHTransform fresh = tr(v3(0, 0, 2.0f), 0, v3s(1));
    GT_CheckEqI64(t, GH_SetLocal(1, &fresh), GH_OK, "SetLocal en caliente");
    GH_Resolve(0.0f);
    const GHTransform* wC = GH_GetWorld(2);
    GT_Check(t, wC && nearv(wC->pos, v3(0, 0, 2.5f), 1e-5f),
             "cabeza recomuesta tras SetLocal del torso (2.0+0.5)");
    GT_CheckEqI64(t, GH_SetLocal(99, &fresh), GH_ERR_ARG,
                  "SetLocal de id malo: GA_ERR_ARG");

    GH_Shutdown();
}

static void test_hosts_and_contrato(GTTester* t) {
    GT_CheckEqI64(t, GH_Init(NULL), GH_OK, "init por defecto");
    GHDef a = {"raiz", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GHDef b = {"hijo", 0, v3(1, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GT_CheckEqI64(t, GH_DefineAll(&a, 1), 0, "raiz declarada");
    GT_CheckEqI64(t, GH_Define(&b), 1, "hijo declarado");

    /* sin alimentar: hospedador en identidad */
    GH_Resolve(0.016f);
    const GHTransform* w = GH_GetWorld(1);
    GT_Check(t, w && nearv(w->pos, v3(1, 0, 0), 1e-6f),
             "sin alimentar: hospedador en identidad");

    /* SetHostTransform solo en raíces */
    GT_Check(t, GH_SetHostTransform(1, &(GHTransform){v3(9, 9, 9), {0, 0, 0, 1},
                                                      v3s(1)}) == GH_ERR_ARG,
             "SetHostTransform en no-raíz: GA_ERR_ARG");
    GT_CheckEqI64(t, GH_SetHostTransform(99, NULL), GH_ERR_ARG,
                  "SetHostTransform de id malo: GA_ERR_ARG");

    /* el contrato: alimentar CADA frame; sin llamada vuelve a identidad */
    GT_Check(t, GH_SetHostTransform(0, &(GHTransform){v3(5, 0, 0), {0, 0, 0, 1},
                                                      v3s(1)}) == GH_OK,
             "SetHostTransform de raíz: OK");
    GH_Resolve(0.016f);
    GT_Check(t, nearv(GH_GetWorld(1)->pos, v3(6, 0, 0), 1e-6f),
             "hijo sigue al hospedador alimentado (5+1)");
    GH_Resolve(0.016f);
    GT_Check(t, nearv(GH_GetWorld(1)->pos, v3(1, 0, 0), 1e-6f),
             "sin re-alimentar vuelve a identidad (contrato)");

    GH_Shutdown();
}

static void test_slots_and_rigido(GTTester* t) {
    GT_CheckEqI64(t, GH_Init(NULL), GH_OK, "init por defecto");
    GHDef torso = {"torso", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GT_CheckEqI64(t, GH_DefineAll(&torso, 1), 0, "torso declarado");

    /* un ancla, varios slots: mochila + hombrera en el mismo torso */
    GHAttachDef mochila = {"mochila", 0, v3(0, 0, 0.3f), {0, 0, 0, 1},
                           v3s(1), GH_RIGID, 0, GH_SCALE_INHERIT};
    GHAttachDef hombrera = {"hombrera", 0, v3(0.4f, 0, 0.4f), {0, 0, 0, 1},
                            v3s(2), GH_RIGID, 0, GH_SCALE_INHERIT};
    int m = GH_Attach(&mochila);
    int h = GH_Attach(&hombrera);
    GT_Check(t, m == 0 && h == 1, "dos slots: ids 0 y 1");

    int ids[4];
    GT_CheckEqI64(t, GH_AttachmentsOf(0, ids, 4), 2, "2 acoplamientos vivos");
    GT_CheckEqI64(t, GH_AttachmentsOf(99, ids, 4), -1,
                  "ancla inexistente: -1");
    GT_CheckEqI64(t, GH_AttachmentsOf(0, ids, 1), 1,
                  "cap respeta el presupuesto");

    /* rígido: la transformada mundial del acoplamiento es EXACTA */
    GH_SetHostTransform(0, &(GHTransform){v3(1, 2, 3),
                                          GH_QuatFromZRot(1.5707963f),
                                          v3s(1)});
    GH_Resolve(0.0f);
    const GHTransform* wH = GH_GetAttachWorld(h);
    GT_Check(t, wH && nearv(wH->pos, v3(1, 2.4f, 3.4f), 1e-4f),
             "rígido exacto: (0.4,0,0.4) rotado 90 Z desde (1,2,3)");
    GT_Check(t, nearv(wH->scale, v3s(2), 1e-6f),
             "hereda escala 1 * local 2");

    /* detach con lápidas: ids estables, el otro slot sobrevive */
    GT_CheckEqI64(t, GH_Detach(m), GH_OK, "detach del primer slot");
    GT_CheckEqI64(t, GH_Detach(m), GH_ERR_NOT_FOUND, "doble detach: lápida");
    GT_CheckEqI64(t, GH_AttachmentsOf(0, ids, 4), 1, "queda 1 tras detach");
    GT_CheckEqI64(t, ids[0], h, "el id del superviviente NO cambió");
    GT_Check(t, GH_GetAttachWorld(h) != NULL,
             "superviviente sigue consultable");
    GT_Check(t, strcmp(GH_Name(0), "torso") == 0, "el ancla sigue intacta");

    /* acoplar a ancla inexistente */
    GHAttachDef mal = {"mal", 99, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1), GH_RIGID,
                       0, GH_SCALE_INHERIT};
    GT_Check(t, GH_Attach(&mal) == -1 && GH_GetError() == GH_ERR_NOT_FOUND,
             "acoplar a ancla inexistente: GA_ERR_NOT_FOUND");
    /* modo desconocido */
    GHAttachDef mode = {"modo", 0, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1), 7, 0,
                        GH_SCALE_INHERIT};
    GT_Check(t, GH_Attach(&mode) == -1 && GH_GetError() == GH_ERR_TYPE,
             "modo desconocido: GA_ERR_TYPE");
    /* el nombre de un acoplamiento desmontado queda LIBRE (lápida) */
    GHAttachDef dup = {"mochila", 0, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1),
                       GH_RIGID, 0, GH_SCALE_INHERIT};
    int reuso = GH_Attach(&dup);
    GT_CheckEqI64(t, reuso, m, "el slot de la lápida se reutilizó");
    GT_CheckEqI64(t, GH_Detach(reuso), GH_OK, "detach del slot reutilizado");
    GHAttachDef dup2 = {"hombrera", 0, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1),
                        GH_RIGID, 0, GH_SCALE_INHERIT};
    GT_Check(t, GH_Attach(&dup2) == -1 && GH_GetError() == GH_ERR_ARG,
             "nombre de acoplamiento VIVO duplicado: GA_ERR_ARG");

    GH_Shutdown();
}

static void test_smooth_damp(GTTester* t) {
    GT_CheckEqI64(t, GH_Init(NULL), GH_OK, "init por defecto");
    GHDef base = {"base", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GT_CheckEqI64(t, GH_DefineAll(&base, 1), 0, "base declarada");

    GHAttachDef bufanda = {"bufanda", 0, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1),
                           GH_SMOOTH, 8.0f, GH_SCALE_INHERIT};
    int b = GH_Attach(&bufanda);
    GT_CheckEqI64(t, b, 0, "bufanda acoplada");

    /* primer frame: salto directo al objetivo (sin arrastre desde el
     * origen — el acoplamiento nace donde su ancla, no en (0,0,0)) */
    GH_Resolve(1.0f / 60.0f);
    const GHTransform* wB = GH_GetAttachWorld(b);
    GT_Check(t, nearf(wB->pos.x, 0.0f, 1e-6f),
             "primer frame: nace en su ancla, no en (0,0,0)");

    /* la base salta 10 unidades; la bufanda va con retardo */
    GH_SetHostTransform(0, &(GHTransform){v3(10, 0, 0), {0, 0, 0, 1}, v3s(1)});
    GH_Resolve(1.0f / 60.0f);
    GT_Check(t, wB->pos.x > 0.5f && wB->pos.x < 9.5f,
             "avanzó, no llegó (damp con retardo)");
    float previous = wB->pos.x;

    /* converge por frames (el hospedador se alimenta CADA frame) */
    for (int i = 0; i < 200; i++) {
        GH_SetHostTransform(0, &(GHTransform){v3(10, 0, 0), {0, 0, 0, 1},
                                              v3s(1)});
        GH_Resolve(1.0f / 60.0f);
    }
    GT_Check(t, nearf(wB->pos.x, 10.0f, 0.05f), "SMOOTH converge a 10");
    GT_Check(t, wB->pos.x >= previous, "convergencia monótona");

    /* dt=0 no mueve nada (idempotencia del reloj) */
    float congelado = wB->pos.x;
    GH_SetHostTransform(0, &(GHTransform){v3(10, 0, 0), {0, 0, 0, 1}, v3s(1)});
    GH_Resolve(0.0f);
    GT_Check(t, nearf(wB->pos.x, congelado, 1e-7f),
             "dt=0 congelado (idempotencia del reloj)");

    /* rotación con nlerp: gira hacia 90° Z y converge */
    for (int i = 0; i < 200; i++) {
        GH_SetHostTransform(0, &(GHTransform){v3(10, 0, 0),
                                              GH_QuatFromZRot(1.5707963f),
                                              v3s(1)});
        GH_Resolve(1.0f / 60.0f);
    }
    GT_Check(t, nearf(GH_QuatToZRot(wB->rot), 1.5707963f, 0.01f),
             "nlerp converge a 90 Z");

    /* primera vez: salto directo al objetivo, sin arrastrar (0,0,0) */
    GHAttachDef layer = {"capa", 0, v3(3, 0, 0), {0, 0, 0, 1}, v3s(1),
                        GH_SMOOTH, 1.0f, GH_SCALE_INHERIT};
    int c = GH_Attach(&layer);
    GH_SetHostTransform(0, &(GHTransform){v3(10, 0, 0), {0, 0, 0, 1}, v3s(1)});
    GH_Resolve(1.0f / 60.0f);
    GT_Check(t, nearf(GH_GetAttachWorld(c)->pos.x, 10.0f + 3.0f, 1e-5f),
             "SMOOTH nuevo: salto directo a su objetivo");

    GH_Shutdown();
}

static void test_compensacion_escala(GTTester* t) {
    GT_CheckEqI64(t, GH_Init(NULL), GH_OK, "init por defecto");
    GHDef gigante = {"gigante", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3(2, 2, 2)};
    GT_CheckEqI64(t, GH_DefineAll(&gigante, 1), 0, "gigante declarado");
    /* el hospedador es raíz: su transformada se alimenta por frame */
    GH_SetHostTransform(0, &(GHTransform){v3(0, 0, 0), {0, 0, 0, 1}, v3s(2)});

    /* INHERIT: la escala del padre multiplica (el niño doble de grande) */
    GHAttachDef hereda = {"hereda", 0, v3(1, 0, 0), {0, 0, 0, 1}, v3(1, 1, 1),
                          GH_RIGID, 0, GH_SCALE_INHERIT};
    int h = GH_Attach(&hereda);
    /* COMPENSATE: el hijo mantiene SU escala; la posición sigue escalada */
    GHAttachDef compensa = {"compensa", 0, v3(1, 0, 0), {0, 0, 0, 1},
                            v3(1, 1, 1), GH_RIGID, 0, GH_SCALE_COMPENSATE};
    int c = GH_Attach(&compensa);

    GH_Resolve(0.0f);
    GT_Check(t, nearv(GH_GetAttachWorld(h)->scale, v3s(2), 1e-6f),
             "INHERIT: escala del padre multiplica");
    GT_Check(t, nearv(GH_GetAttachWorld(h)->pos, v3(2, 0, 0), 1e-6f),
             "INHERIT: posición escalada");
    GT_Check(t, nearv(GH_GetAttachWorld(c)->scale, v3s(1), 1e-6f),
             "COMPENSATE: mantiene SU escala (anti-skew)");
    GT_Check(t, nearv(GH_GetAttachWorld(c)->pos, v3(2, 0, 0), 1e-6f),
             "COMPENSATE: la posición SÍ sigue escalada");

    /* escala NO uniforme del padre: la compensación se nota */
    GH_SetHostTransform(0, &(GHTransform){v3(0, 0, 0), {0, 0, 0, 1},
                                          v3(3, 1, 1)});
    GH_Resolve(0.0f);
    GT_Check(t, nearv(GH_GetAttachWorld(c)->scale, v3s(1), 1e-6f),
             "escala no uniforme: COMPENSATE sigue en 1");
    GT_Check(t, nearv(GH_GetAttachWorld(c)->pos, v3(3, 0, 0), 1e-6f),
             "escala no uniforme: posición sigue al padre");
    GT_Check(t, nearv(GH_GetAttachWorld(h)->scale, v3(3, 1, 1), 1e-6f),
             "escala no uniforme: INHERIT la hereda tal cual");

    GH_Shutdown();
}

static void test_presupuestos(GTTester* t) {
    GHConfig cfg;
    cfg.maxAnchors = 4;
    cfg.maxAttachments = 3;
    cfg.smoothDefaultRate = 0;
    GT_CheckEqI64(t, GH_Init(&cfg), GH_OK, "init con presupuesto 4/3");

    GHDef d = {"a", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    const char* names[4] = {"a", "b", "c", "e"};
    for (int i = 0; i < 4; i++) {
        d.name = names[i];
        GT_CheckEqI64(t, GH_Define(&d), i, "ancla dentro del presupuesto");
    }
    GT_Check(t, GH_Define(&d) == -1 && GH_GetError() == GH_ERR_FULL,
             "quinta ancla: GA_ERR_FULL");

    GHAttachDef ad = {"s1", 0, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1), GH_RIGID, 0,
                      GH_SCALE_INHERIT};
    GT_CheckEqI64(t, GH_Attach(&ad), 0, "slot 1");
    ad.name = "s2";
    GT_CheckEqI64(t, GH_Attach(&ad), 1, "slot 2");
    ad.name = "s3";
    GT_CheckEqI64(t, GH_Attach(&ad), 2, "slot 3");
    ad.name = "s4";
    GT_Check(t, GH_Attach(&ad) == -1 && GH_GetError() == GH_ERR_FULL,
             "cuarto acoplamiento: GA_ERR_FULL");

    /* stats coherentes */
    GT_CheckEqU64(t, GH_GetStats()->anchors, 4, "stats: 4 anclas");
    GT_CheckEqU64(t, GH_GetStats()->attachments, 3, "stats: 3 acoplamientos");

    GH_Shutdown();
}

static void test_salida_2d(GTTester* t) {
    GT_CheckEqI64(t, GH_Init(NULL), GH_OK, "init por defecto");
    /* sprite raíz girado 90° y escalado 2; hijo a (1,0): 2D queda (100,52) */
    GHDef sprite = {"sprite", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GHDef cannon = {"cannon", 0, v3(1, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GT_CheckEqI64(t, GH_DefineAll(NULL, 0), -1, "tabla vacía: error honesto");
    GT_CheckEqI64(t, GH_Define(&sprite), 0, "sprite declarado");
    GT_CheckEqI64(t, GH_Define(&cannon), 1, "cannon declarado");
    GH_SetHostTransform(0, &(GHTransform){v3(100, 50, 0),
                                          GH_QuatFromZRot(1.5707963f),
                                          v3s(2)});
    GH_Resolve(0.0f);

    float x, y, rot, sxy;
    GH_Get2D(1, &x, &y, &rot, &sxy);
    GT_Check(t, nearf(x, 100.0f, 1e-3f), "2D x: (1,0) rotado 90 y escalado 2");
    GT_Check(t, nearf(y, 52.0f, 1e-3f), "2D y");
    GT_Check(t, nearf(rot, 1.5707963f, 1e-4f), "2D rot");
    GT_Check(t, nearf(sxy, 2.0f, 1e-5f), "2D escala XY");

    GH_Get2D(99, &x, &y, &rot, &sxy); /* id malo: no toca salidas */
    GT_Check(t, nearf(x, 100.0f, 1e-3f), "id malo: no toca las salidas");

    GH_Shutdown();
}

static void test_coste(GTTester* t) {
    GHConfig cfg;
    cfg.maxAnchors = 256;
    cfg.maxAttachments = 256;
    cfg.smoothDefaultRate = 0;
    GT_CheckEqI64(t, GH_Init(&cfg), GH_OK, "init 256/256");

    char name[32];
    GHDef d;
    d.name = name;
    d.pos = v3(0.5f, 0, 0);
    d.rot = GH_QuatFromZRot(0.01f);
    d.scale = v3s(1);
    for (int i = 0; i < 128; i++) {
        snprintf(name, sizeof name, "a%03d", i);
        d.parent = i == 0 ? -1 : i - 1; /* cadena de 128 niveles */
        GT_CheckEqI64(t, GH_Define(&d), i, "ancla de la cadena");
    }
    GHAttachDef ad;
    ad.pos = v3(0.1f, 0.1f, 0);
    ad.rot = GH_QuatFromZRot(0.02f);
    ad.scale = v3s(1);
    ad.smooth = GH_RIGID;
    ad.rate = 0;
    ad.scaleMode = GH_SCALE_INHERIT;
    for (int i = 0; i < 128; i++) {
        snprintf(name, sizeof name, "s%03d", i);
        ad.name = name;
        ad.anchor = i;
        GT_CheckEqI64(t, GH_Attach(&ad), i, "acoplamiento del banco");
    }

    /* alimenta la raíz y mide la pasada completa (límite duro GT_Budget) */
    GH_SetHostTransform(0, &(GHTransform){v3(1, 2, 3), {0, 0, 0, 1}, v3s(1)});
    const int REPS = 2000;
    double t0 = GT_NowMs();
    for (int i = 0; i < REPS; i++) GH_Resolve(1.0f / 60.0f);
    double ms = (GT_NowMs() - t0) / REPS;
    printf("coste Resolve (128 anclas en cadena + 128 acoplamientos) = "
           "%.4f ms\n",
           ms);
    GT_Budget(t, "Resolve 128+128", ms, 0.05);

    GH_Shutdown();
}

static void test_reinit_limpio(GTTester* t) {
    GT_CheckEqI64(t, GH_Init(NULL), GH_OK, "init");
    GHDef a = {"x", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)};
    GT_CheckEqI64(t, GH_Define(&a), 0, "ancla x declarada");
    GH_Init(NULL); /* re-init: presupuesto de nuevo, sin estado viejo */
    GT_CheckEqI64(t, GH_Count(), 0, "re-init: cero anclas");
    GT_CheckEqI64(t, GH_Id("x"), -1, "re-init: schema limpio");
    GH_Shutdown();
    GT_CheckEqI64(t, GH_Define(&a), -1, "tras Shutdown: nada se define");
}

/* ---------------- determinismo: golden byte a byte ---------------------- */

/* Escena fija con componentes BINARIAS (tablas, sin deriva FP): 2 raíces,
 * 6 hijas en árbol mezclado, 8 acoplamientos RIGID/SMOOTH. 120 pasos con
 * dt binarios 1/64 y 1/128 alternados y hospedadores alimentados de las
 * tablas. El estado final completo (todas las mundiales de anclas y
 * acoplamientos) se compara byte a byte contra la golden. */
#define D_ROOTS 2
#define D_HIJAS 6
#define D_ANCHORS (D_ROOTS + D_HIJAS)
#define D_ATTACH 8
#define D_STEPS 120

static const float D_POS[6] = {-2.0f, -0.5f, 0.0f, 0.5f, 1.0f, 2.0f};
static const float D_ANG[4] = {-1.0f, -0.25f, 0.25f, 1.0f};
static const float D_SC[3] = {0.5f, 1.0f, 2.0f};

static GHVec3 d_vec3(uint32_t bits, const float* vals, int n) {
    GHVec3 v;
    v.x = vals[bits % (uint32_t)n];
    v.y = vals[(bits >> 4) % (uint32_t)n];
    v.z = vals[(bits >> 8) % (uint32_t)n];
    return v;
}

static void test_determinism_golden(GTTester* t) {
    GT_CheckEqI64(t, GH_Init(NULL), GH_OK, "init de la escena golden");

    int anchors[D_ANCHORS] = {0};
    for (int i = 0; i < D_ROOTS; i++) {
        GHDef d;
        char nom[GH_MAX_NAME + 1];
        memset(&d, 0, sizeof d);
        snprintf(nom, sizeof nom, "gra%d", i);
        d.name = nom;
        d.parent = -1;
        d.scale = v3s(1);
        anchors[i] = GH_Define(&d);
        GT_Check(t, anchors[i] == i, "raíz golden declarada");
    }
    for (int i = 0; i < D_HIJAS; i++) {
        GHDef d;
        char nom[GH_MAX_NAME + 1];
        memset(&d, 0, sizeof d);
        snprintf(nom, sizeof nom, "ghi%d", i);
        d.name = nom;
        /* par: cuelga de una raíz; impar: de la hija anterior (árbol
         * mezclado, SIEMPRE con padre ya declarado) */
        d.parent = (i % 2 == 0) ? anchors[i / 2 % D_ROOTS]
                                : anchors[D_ROOTS + i - 1];
        d.pos = d_vec3((uint32_t)(i * 131 + 7), D_POS, 6);
        d.rot = GH_QuatFromAxisAngle(d_vec3((uint32_t)(i * 17 + 1), D_POS, 6),
                                     D_ANG[i % 4]);
        d.scale = v3s(D_SC[i % 3]);
        anchors[D_ROOTS + i] = GH_Define(&d);
        GT_Check(t, anchors[D_ROOTS + i] == D_ROOTS + i,
                 "hija golden declarada");
    }

    int att[D_ATTACH];
    for (int i = 0; i < D_ATTACH; i++) {
        GHAttachDef a;
        char nom[GH_MAX_NAME + 1];
        memset(&a, 0, sizeof a);
        snprintf(nom, sizeof nom, "gat%d", i);
        a.name = nom;
        a.anchor = anchors[i % D_ANCHORS];
        a.pos = d_vec3((uint32_t)(i * 29 + 3), D_POS, 6);
        a.rot = GH_QuatFromAxisAngle(d_vec3((uint32_t)(i * 11 + 5), D_POS, 6),
                                     D_ANG[(i + 1) % 4]);
        a.scale = v3s(D_SC[(i + 1) % 3]);
        a.smooth = (i % 2) ? GH_SMOOTH : GH_RIGID;
        a.rate = (i % 2) ? D_SC[i % 3] * 8.0f : 0.0f;
        a.scaleMode = (i % 3) ? GH_SCALE_INHERIT : GH_SCALE_COMPENSATE;
        att[i] = GH_Attach(&a);
        GT_Check(t, att[i] == i, "acoplamiento golden declarado");
    }

    /* 120 pasos: dt binarios alternados, hospedadores de las tablas */
    for (int s = 0; s < D_STEPS; s++) {
        for (int r = 0; r < D_ROOTS; r++) {
            GHTransform host;
            host.pos = d_vec3((uint32_t)((s * 4 + r * 97 + 1)), D_POS, 6);
            host.rot = GH_QuatFromAxisAngle(
                d_vec3((uint32_t)((s + r * 13 + 2)), D_POS, 6),
                D_ANG[(s + r) % 4]);
            host.scale = v3s(D_SC[(s + r) % 3]);
            GH_SetHostTransform(anchors[r], &host);
        }
        GH_Resolve((s % 2) ? (1.0f / 128.0f) : (1.0f / 64.0f));
    }

    /* estado final completo: cabecera + mundiales de anclas + acoplamientos
     * (solo datos deterministas; el coste medido del stats NO viaja) */
    uint8_t buf[4096];
    size_t off = 0;
    const uint32_t magic = 0x47414331u; /* "GAC1" */
    const uint32_t nAnchors = D_ANCHORS, nAtt = D_ATTACH, nSteps = D_STEPS;
    memcpy(buf + off, &magic, sizeof magic);
    off += sizeof magic;
    memcpy(buf + off, &nAnchors, sizeof nAnchors);
    off += sizeof nAnchors;
    memcpy(buf + off, &nAtt, sizeof nAtt);
    off += sizeof nAtt;
    memcpy(buf + off, &nSteps, sizeof nSteps);
    off += sizeof nSteps;
    for (int i = 0; i < D_ANCHORS; i++) {
        memcpy(buf + off, GH_GetWorld(anchors[i]), sizeof(GHTransform));
        off += sizeof(GHTransform);
    }
    for (int i = 0; i < D_ATTACH; i++) {
        memcpy(buf + off, GH_GetAttachWorld(att[i]), sizeof(GHTransform));
        off += sizeof(GHTransform);
    }
    GT_Golden(t, "../../test/hooks/golden/determinism_v1.bin", buf, off);

    GH_Shutdown();
}

int main(void) {
    GTTester* t = GT_New("hooks oráculo");

    test_composicion_jerarquia(t);
    test_table_data(t);
    test_hosts_and_contrato(t);
    test_slots_and_rigido(t);
    test_smooth_damp(t);
    test_compensacion_escala(t);
    test_presupuestos(t);
    test_salida_2d(t);
    test_coste(t);
    test_reinit_limpio(t);
    test_determinism_golden(t);

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
