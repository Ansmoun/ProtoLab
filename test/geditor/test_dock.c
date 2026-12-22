/* test_dock.c — oráculo del dock de assets (S5 §orden 5).
 * geditor + gassets: binding (ent,schema,prop) → asset, sync de versiones. */
#include "../../modulos/geditor/src/ged_dock.h"
#include "../../modulos/geditor/src/ged.h"

#include <stdio.h>
#include <string.h>

static int g_pass, g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) g_pass++;                                                \
        else { g_fail++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

static int registrar_material(void)
{
    GED_Schema m;
    memset(&m, 0, sizeof m);
    strcpy(m.name, "material");
    m.prop_count = 2;
    strcpy(m.props[0].name, "shader"); m.props[0].type = GED_T_STR;
    strcpy(m.props[1].name, "opacidad"); m.props[1].type = GED_T_FLOAT;
    return GED_RegisterSchema(&m);
}

static int escena_base(void)
{
    GED_DocActivate(0);
    for (int i = 1; i < GED_MAX_DOCS; i++) GED_DocClose(i);
    GED_Init();
    GED_DockReset();
    GA_Shutdown();
    GAConfig cfg = { 0, 0 };
    CHECK(GA_Init(&cfg) == GA_OK);
    CHECK(registrar_material() == 0);
    int e = GED_AddEntity("pared");
    CHECK(e == 0);
    CHECK(GED_AddComp(e, 0) == 1);
    CHECK(GED_SetStr(e, 0, "shader", "tex_muro") == true);
    return e;
}

static void test_bind_validaciones(void)
{
    int e = escena_base();
    CHECK(GA_Id("tex_muro") == 0);
    CHECK(GED_DockBind(e, 0, "shader", "tex_muro") == 0);   /* binding 0 */
    CHECK(GED_DockCount() == 1);
    /* prop inexistente, prop no STR, entidad muerta, asset inexistente */
    CHECK(GED_DockBind(e, 0, "noexiste", "tex_muro") == -1);
    CHECK(GED_DockBind(e, 0, "opacidad", "tex_muro") == -1);
    CHECK(GED_DockBind(5, 0, "shader", "tex_muro") == -1);
    CHECK(GED_DockBind(e, 0, "shader", "no_registrado") == -1);
    CHECK(GED_DockBind(e, 0, "shader", 0) == -1);
    CHECK(GED_DockCount() == 1);
    /* schema inexistente */
    CHECK(GED_DockBind(e, 3, "shader", "tex_muro") == -1);
    GED_DockItem it;
    CHECK(GED_DockAt(0, &it) == true);
    CHECK(it.ent == e && it.schema == 0 && it.prop == 0 && it.asset == 0);
    CHECK(it.version == 0);   /* nunca publicada */
    CHECK(GED_DockAt(1, &it) == false);
    CHECK(GED_DockAt(-1, &it) == false);
}

static void test_sync_versiones(void)
{
    int e = escena_base();
    int a = GA_Id("tex_muro");
    CHECK(GED_DockBind(e, 0, "shader", "tex_muro") == 0);
    GED_ClearDirty(e);
    CHECK(GED_DockSync() == 0);              /* sin publishes: nada */
    CHECK(GED_Dirty(e) == false);

    CHECK(GA_Publish(a, "PNG", 3) == GA_OK); /* versión 1 */
    CHECK(GED_DockSync() == 1);              /* 1 cambio detectado */
    CHECK(GED_Dirty(e) == true);             /* la recarga ensucia */
    CHECK(GED_DockSync() == 0);              /* versión ya vista */
    GED_ClearDirty(e);

    CHECK(GA_Publish(a, "PNG2", 4) == GA_OK); /* versión 2 */
    CHECK(GED_DockSync() == 1);
    GED_ClearDirty(e);
    CHECK(GED_DockSync() == 0);
}

static void test_rebind_y_unbind(void)
{
    int e = escena_base();
    CHECK(GA_Id("tex_muro") == 0);
    CHECK(GA_Id("tex_suelo") == 1);
    int b0 = GED_DockBind(e, 0, "shader", "tex_muro");
    CHECK(b0 == 0);
    /* re-bind del mismo objetivo: MISMO id, sin duplicado */
    CHECK(GED_DockBind(e, 0, "shader", "tex_suelo") == 0);
    CHECK(GED_DockCount() == 1);
    GED_DockItem it;
    CHECK(GED_DockAt(0, &it) == true && it.asset == 1);

    /* entidad segunda con su propio binding */
    int e2 = GED_AddEntity("suelo");
    CHECK(e2 == 1);
    CHECK(GED_AddComp(e2, 0) == 1);
    int b1 = GED_DockBind(e2, 0, "shader", "tex_suelo");
    CHECK(b1 == 1);
    CHECK(GED_DockCount() == 2);

    /* unbind: ranura libre; re-bind de e2 ACTUALIZA su binding (dedup) */
    CHECK(GED_DockUnbind(b0) == true);
    CHECK(GED_DockUnbind(b0) == false);
    CHECK(GED_DockCount() == 1);
    CHECK(GED_DockBind(e2, 0, "shader", "tex_muro") == b1);
    CHECK(GED_DockCount() == 1);         /* dedup: actualiza, no añade */
    GED_DockItem it2;
    CHECK(GED_DockAt(b1, &it2) == true && it2.asset == 0);
}

static void test_sync_entidad_muerta_y_lleno(void)
{
    int e = escena_base();
    int a = GA_Id("tex_muro");
    CHECK(GED_DockBind(e, 0, "shader", "tex_muro") == 0);
    CHECK(GED_RemoveEntity(e) == true);
    CHECK(GA_Publish(a, "PNG", 3) == GA_OK);
    CHECK(GED_DockSync() == 0);              /* entidad muerta: ignorado */
    CHECK(GED_DockCount() == 1);             /* el binding sigue registrado */

    /* llenar el pool: una entidad por binding (objetivos distintos) */
    GED_DockReset();
    char nombre[16];
    for (int i = 0; i < GED_DOCK_MAX; i++) {
        sprintf(nombre, "a%d", i);
        CHECK(GA_Id(nombre) == i + 1);       /* tex_muro = 0 */
        int ei = GED_AddEntity("e");
        CHECK(ei == i);
        CHECK(GED_AddComp(ei, 0) == 1);
        CHECK(GED_DockBind(ei, 0, "shader", nombre) == i);
    }
    CHECK(GED_DockCount() == GED_DOCK_MAX);
    CHECK(GA_Id("a_extra") == GED_DOCK_MAX + 1);
    /* objetivo NUEVO con el pool lleno: -1 (un re-bind sí actualizaría) */
    int ex = GED_AddEntity("extra");
    CHECK(ex == GED_DOCK_MAX);
    CHECK(GED_AddComp(ex, 0) == 1);
    CHECK(GED_DockBind(ex, 0, "shader", "a_extra") == -1);
    CHECK(GED_DockCount() == GED_DOCK_MAX);
}

static void test_docs_y_dock(void)
{
    /* el binding apunta al doc ACTIVO: cambiar de doc aísla el sync */
    escena_base();
    int a = GA_Id("tex_muro");
    int e = 0;
    CHECK(GED_DockBind(e, 0, "shader", "tex_muro") == 0);
    CHECK(GED_DocOpen() == 1);
    CHECK(GED_DockSync() == 0);              /* en doc 1 la entidad 0 no existe */
    CHECK(GED_DocActivate(0) == true);
    CHECK(GA_Publish(a, "PNG", 3) == GA_OK);
    CHECK(GED_DockSync() == 1);              /* de vuelta en doc 0: cuenta */
}

static void test_fantasma_dock(void)
{
#ifdef GED_DOCK_DISABLED
    GED_DockReset();
    CHECK(GED_DockBind(0, 0, "x", "y") == -1);
    CHECK(GED_DockUnbind(0) == false);
    CHECK(GED_DockCount() == 0);
    CHECK(GED_DockAt(0, 0) == false);
    CHECK(GED_DockSync() == 0);
#else
    CHECK(1);
#endif
}

int main(void)
{
    test_bind_validaciones();
    test_sync_versiones();
    test_rebind_y_unbind();
    test_sync_entidad_muerta_y_lleno();
    test_docs_y_dock();
    test_fantasma_dock();
    printf("test_dock: %d ok, %d fallas\n", g_pass, g_fail);
    return g_fail != 0;
}
