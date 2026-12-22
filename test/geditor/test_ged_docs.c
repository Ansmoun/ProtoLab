/* test_ged_docs.c — oráculo multi-documento de geditor (B11 orden 3).
 * Una historia de undo POR documento; aislamiento total entre docs. */
#include "../../modulos/geditor/src/ged.h"

#include <stdio.h>
#include <string.h>

static int g_pass, g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) g_pass++;                                                \
        else { g_fail++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

static int registrar_transform(void)
{
    GED_Schema t;
    memset(&t, 0, sizeof t);
    strcpy(t.name, "transform");
    t.prop_count = 2;
    strcpy(t.props[0].name, "x"); t.props[0].type = GED_T_FLOAT;
    strcpy(t.props[1].name, "rot"); t.props[1].type = GED_T_INT;
    return GED_RegisterSchema(&t);
}

/* el pool es estático y persiste entre pruebas: cada prueba arranca limpia */
static void reset_pool(void)
{
    GED_DocActivate(0);
    for (int i = 1; i < GED_MAX_DOCS; i++) GED_DocClose(i);
    GED_Init();
}

static void test_doc_principal(void)
{
    reset_pool();
    CHECK(GED_DocActive() == 0);
    CHECK(GED_DocCount() == 1);
    CHECK(GED_DocActivate(0) == true);
    CHECK(GED_DocClose(0) == false);  /* el principal no se cierra */
    CHECK(GED_DocActive() == 0);
    CHECK(GED_DocCount() == 1);
    /* handle fuera de rango: rechazo sin cambiar el activo */
    CHECK(GED_DocActivate(-1) == false);
    CHECK(GED_DocActivate(GED_MAX_DOCS) == false);
    CHECK(GED_DocActivate(99) == false);
    CHECK(GED_DocActive() == 0);
    CHECK(GED_DocClose(-1) == false);
    CHECK(GED_DocClose(99) == false);
}

static void test_apertura_y_aislamiento(void)
{
    reset_pool();
    CHECK(GED_DocOpen() == 1);       /* ranura libre más baja */
    CHECK(GED_DocActive() == 1);
    CHECK(GED_DocCount() == 2);

    /* schemas POR documento: doc 1 registra los suyos */
    CHECK(registrar_transform() == 0);
    int e1 = GED_AddEntity("doc1");
    CHECK(e1 == 0);
    CHECK(GED_AddComp(e1, 0) == 1);
    CHECK(GED_SetInt(e1, 0, "rot", 77) == true);

    /* volver al principal: vacío, sin schema, sin entidades */
    CHECK(GED_DocActivate(0) == true);
    CHECK(GED_EntityCount() == 0);
    CHECK(GED_SchemaCount() == 0);
    int v = -1;
    CHECK(GED_GetInt(e1, 0, "rot", &v) == false);

    /* el principal edita en paralelo sin tocar doc 1 */
    CHECK(registrar_transform() == 0);
    int e0 = GED_AddEntity("doc0");
    CHECK(e0 == 0);
    CHECK(GED_AddComp(e0, 0) == 1);
    CHECK(GED_SetInt(e0, 0, "rot", 11) == true);

    CHECK(GED_DocActivate(1) == true);
    CHECK(GED_GetInt(e1, 0, "rot", &v) == true && v == 77);
    CHECK(GED_EntityCount() == 1);
    CHECK(GED_DocActivate(0) == true);
    CHECK(GED_GetInt(e0, 0, "rot", &v) == true && v == 11);
}

static void test_undo_por_documento(void)
{
    reset_pool();
    CHECK(registrar_transform() == 0);
    int a = GED_AddEntity("a");
    CHECK(a == 0);
    CHECK(GED_AddComp(a, 0) == 1);
    CHECK(GED_SetInt(a, 0, "rot", 1) == true);
    CHECK(GED_SetInt(a, 0, "rot", 2) == true);

    CHECK(GED_DocOpen() == 1);
    CHECK(registrar_transform() == 0);
    int b = GED_AddEntity("b");
    CHECK(b == 0);
    CHECK(GED_AddComp(b, 0) == 1);
    CHECK(GED_SetInt(b, 0, "rot", 10) == true);
    CHECK(GED_SetInt(b, 0, "rot", 20) == true);
    CHECK(GED_Ops() == 1 && GED_Undone() == 0); /* arrastre = merge en UNA op */

    /* undo en doc 1: solo la historia de doc 1 */
    CHECK(GED_Undo() == true);
    int v = 0;
    CHECK(GED_GetInt(b, 0, "rot", &v) == true && v == 0); /* undo al ORIGINAL */
    CHECK(GED_Ops() == 0 && GED_Undone() == 1);

    CHECK(GED_DocActivate(0) == true);
    CHECK(GED_Ops() == 1 && GED_Undone() == 0); /* historia de doc 0 intacta */
    CHECK(GED_GetInt(a, 0, "rot", &v) == true && v == 2);
    CHECK(GED_Undo() == true);
    CHECK(GED_GetInt(a, 0, "rot", &v) == true && v == 0);
    CHECK(GED_Undone() == 1);

    /* editar en doc 0 invalida SU redo; el de doc 1 queda intacto */
    CHECK(GED_SetInt(a, 0, "rot", 5) == true);
    CHECK(GED_Undone() == 0);
    CHECK(GED_DocActivate(1) == true);
    CHECK(GED_Undone() == 1);
    CHECK(GED_Redo() == true);
    CHECK(GED_GetInt(b, 0, "rot", &v) == true && v == 20);
}

static void test_cierre_y_reapertura(void)
{
    reset_pool();
    CHECK(registrar_transform() == 0);
    int e = GED_AddEntity("raiz");
    CHECK(e == 0);
    CHECK(GED_AddComp(e, 0) == 1);

    CHECK(GED_DocOpen() == 1);
    CHECK(registrar_transform() == 0);
    CHECK(GED_AddEntity("otro") == 0);

    /* cerrar un doc NO activo: el activo no cambia */
    CHECK(GED_DocOpen() == 2);
    CHECK(GED_DocActive() == 2);
    CHECK(GED_DocClose(1) == true);
    CHECK(GED_DocActive() == 2);
    CHECK(GED_DocCount() == 2);

    /* cerrar el activo: vuelvo al principal, con su estado intacto */
    CHECK(GED_DocClose(2) == true);
    CHECK(GED_DocActive() == 0);
    CHECK(GED_DocCount() == 1);
    CHECK(GED_EntityName(0) != 0 && strcmp(GED_EntityName(0), "raiz") == 0);

    /* cerrar dos veces: la segunda es rechazo */
    CHECK(GED_DocClose(2) == false);

    /* la ranura liberada se reutiliza (la más baja) y sale LIMPIA */
    CHECK(GED_DocOpen() == 1);
    CHECK(GED_EntityCount() == 0);
    CHECK(GED_SchemaCount() == 0);
    CHECK(GED_Ops() == 0 && GED_Undone() == 0);
    CHECK(GED_Selected() == -1);
}

static void test_pool_lleno(void)
{
    reset_pool();
    CHECK(GED_DocOpen() == 1);
    CHECK(GED_DocOpen() == 2);
    CHECK(GED_DocOpen() == 3);
    CHECK(GED_DocCount() == GED_MAX_DOCS);
    CHECK(GED_DocActive() == 3);
    int antes = GED_DocActive();
    CHECK(GED_DocOpen() == -1);      /* lleno: -1 y el activo NO cambia */
    CHECK(GED_DocActive() == antes);
    CHECK(GED_DocClose(2) == true);
    CHECK(GED_DocOpen() == 2);       /* reaprovecha la ranura libre */
    CHECK(GED_DocActive() == 2);
}

static void test_save_load_en_doc_no_activo(void)
{
    reset_pool();
    CHECK(registrar_transform() == 0);
    int a = GED_AddEntity("raiz");
    CHECK(a == 0);
    CHECK(GED_AddComp(a, 0) == 1);
    CHECK(GED_SetInt(a, 0, "rot", 42) == true);

    char buf[4096];
    int bytes = GED_SaveText(buf, (int)sizeof buf);
    CHECK(bytes > 0);

    /* documento 1: carga atómica con schemas del TEXTO (por documento) */
    CHECK(GED_DocOpen() == 1);
    CHECK(GED_LoadText(buf) == true);
    CHECK(GED_SchemaCount() == 1);
    CHECK(GED_EntityCount() == 1);
    int v = 0;
    CHECK(GED_GetInt(0, 0, "rot", &v) == true && v == 42);
    CHECK(GED_Ops() == 0 && GED_Undone() == 0);
    CHECK(GED_DirtyCount() == 0);

    /* el principal ni se enteró: mismo texto byte a byte */
    CHECK(GED_DocActivate(0) == true);
    char buf0[4096];
    CHECK(GED_SaveText(buf0, (int)sizeof buf0) == bytes);
    CHECK(strcmp(buf, buf0) == 0);

    /* load con error en doc 0: atómico, el doc queda como estaba */
    CHECK(GED_LoadText("GEDSCENE 1\nschema roto\nsprop sin tipo\n") == false);
    CHECK(GED_SchemaCount() == 1);
    CHECK(GED_EntityCount() == 1);
}

static void test_merge_y_seleccion_por_doc(void)
{
    reset_pool();
    CHECK(registrar_transform() == 0);
    int a = GED_AddEntity("a");
    CHECK(a == 0);
    CHECK(GED_AddComp(a, 0) == 1);

    CHECK(GED_DocOpen() == 1);
    CHECK(registrar_transform() == 0);
    int b = GED_AddEntity("b");
    CHECK(b == 0);
    CHECK(GED_AddComp(b, 0) == 1);
    GED_Select(b);
    CHECK(GED_Selected() == b);

    /* arrastre continuo en doc 1 = UNA op */
    CHECK(GED_SetFloat(b, 0, "x", 1.0f) == true);
    CHECK(GED_SetFloat(b, 0, "x", 2.0f) == true);
    CHECK(GED_SetFloat(b, 0, "x", 3.0f) == true);
    CHECK(GED_Ops() == 1);

    CHECK(GED_DocActivate(0) == true);
    CHECK(GED_Selected() == -1);     /* la selección es POR documento */
    CHECK(GED_SetFloat(a, 0, "x", 9.0f) == true);
    CHECK(GED_SetFloat(a, 0, "x", 8.0f) == true);
    CHECK(GED_Ops() == 1);           /* el merge no cruza entre docs */
    CHECK(GED_Undo() == true);
    float f = 0;
    /* el merge restaura el valor ORIGINAL del arrastre (0), no un intermedio */
    CHECK(GED_GetFloat(a, 0, "x", &f) == true && f == 0.0f);
    CHECK(GED_DocActivate(1) == true);
    CHECK(GED_Selected() == b);
    CHECK(GED_Undo() == true);
    CHECK(GED_GetFloat(b, 0, "x", &f) == true && f == 0.0f);
}

static void test_dirty_por_doc(void)
{
    reset_pool();
    CHECK(registrar_transform() == 0);
    int a = GED_AddEntity("a");
    CHECK(a == 0);
    CHECK(GED_AddComp(a, 0) == 1);
    CHECK(GED_SetInt(a, 0, "rot", 3) == true);
    CHECK(GED_DirtyCount() == 1);

    CHECK(GED_DocOpen() == 1);
    CHECK(registrar_transform() == 0);
    int b = GED_AddEntity("b");
    CHECK(b == 0);
    CHECK(GED_AddComp(b, 0) == 1);
    CHECK(GED_DirtyCount() == 1);    /* AddComp marca dirty (en doc 1) */
    CHECK(GED_SetInt(b, 0, "rot", 4) == true);
    CHECK(GED_DirtyCount() == 1);

    CHECK(GED_DocActivate(0) == true);
    CHECK(GED_Dirty(0) == true);
    GED_ClearDirty(0);
    CHECK(GED_DirtyCount() == 0);
    CHECK(GED_DocActivate(1) == true);
    CHECK(GED_Dirty(0) == true);     /* doc 1 sigue sucio */
}

int main(void)
{
    test_doc_principal();
    test_apertura_y_aislamiento();
    test_undo_por_documento();
    test_cierre_y_reapertura();
    test_pool_lleno();
    test_save_load_en_doc_no_activo();
    test_merge_y_seleccion_por_doc();
    test_dirty_por_doc();
    printf("test_ged_docs: %d ok, %d fallas\n", g_pass, g_fail);
    return g_fail != 0;
}
