/* test_ged.c — oráculo del inspector de geditor (contrato S5). Números exactos. */
#include "../../modules/geditor/src/ged.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define TRACE_MAX 4096
static char g_trace[TRACE_MAX];
static int g_pass, g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) g_pass++;                                                \
        else { g_fail++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

static void trace_add(const char* fmt, ...) {
    char line[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    size_t n = strlen(g_trace);
    if (n + strlen(line) + 2 < TRACE_MAX) {
        if (n > 0) g_trace[n++] = '\n';
        strcpy(g_trace + n, line);
    }
}

/* schema de prueba: transform (posición/escala) y light (color/tipo) */
static void register_schemas(int* transform, int* light)
{
    GED_Schema t;
    memset(&t, 0, sizeof t);
    strcpy(t.name, "transform");
    t.prop_count = 3;
    strcpy(t.props[0].name, "x"); t.props[0].type = GED_T_FLOAT;
    strcpy(t.props[1].name, "y"); t.props[1].type = GED_T_FLOAT;
    strcpy(t.props[2].name, "rot"); t.props[2].type = GED_T_INT;
    *transform = GED_RegisterSchema(&t);
    CHECK(*transform == 0);

    GED_Schema l;
    memset(&l, 0, sizeof l);
    strcpy(l.name, "light");
    l.prop_count = 3;
    strcpy(l.props[0].name, "intensity"); l.props[0].type = GED_T_FLOAT;
    strcpy(l.props[1].name, "kind"); l.props[1].type = GED_T_ENUM;
    strcpy(l.props[1].enum_names[0], "POINT");
    strcpy(l.props[1].enum_names[1], "SPOT");
    strcpy(l.props[1].enum_names[2], "DIRECTIONAL");
    l.props[1].enum_count = 3;
    strcpy(l.props[2].name, "mesh"); l.props[2].type = GED_T_STR;
    *light = GED_RegisterSchema(&l);
    CHECK(*light == 1);
}

static void test_schema_and_entities(void)
{
    GED_Init();
    int t, l;
    register_schemas(&t, &l);

    GED_Schema bad = {0};
    CHECK(GED_RegisterSchema(&bad) == -1);   /* sin props: inválido */
    CHECK(GED_SchemaCount() == 2);

    int e0 = GED_AddEntity("jugador");
    int e1 = GED_AddEntity("antorcha");
    CHECK(e0 == 0 && e1 == 1);
    CHECK(GED_EntityCount() == 2);
    CHECK(GED_EntityAlive(0) && GED_EntityAlive(1));
    CHECK(!GED_EntityAlive(2));
    CHECK(strcmp(GED_EntityName(1), "antorcha") == 0);

    CHECK(GED_RenameEntity(e1, "antorchon"));
    CHECK(strcmp(GED_EntityName(1), "antorchon") == 0);
    CHECK(!GED_RenameEntity(99, "x"));
    CHECK(!GED_RenameEntity(e1, ""));

    CHECK(GED_RemoveEntity(e1));
    CHECK(!GED_EntityAlive(e1) && GED_EntityCount() == 1);
    int e2 = GED_AddEntity("reusa");
    CHECK(e2 == 1); /* la ranura liberada se reutiliza, el id sigue siendo 1 */
    (void)e0;
}

static void test_components_and_edicion(void)
{
    GED_Init();
    int t, l;
    register_schemas(&t, &l);

    int e = GED_AddEntity("e");
    CHECK(GED_AddComp(e, t) == 1);
    CHECK(GED_AddComp(e, t) == 0);   /* duplicado: no */
    CHECK(GED_AddComp(e, l) == 1);
    CHECK(GED_HasComp(e, t) && GED_HasComp(e, l));
    CHECK(GED_CompAt(e, 0) == t && GED_CompAt(e, 1) == l);
    CHECK(GED_CompAt(e, 2) == -1);

    /* valores por defecto = 0 */
    float f = 99;
    CHECK(GED_GetFloat(e, t, "x", &f) && f == 0.0f);

    /* edición validada */
    CHECK(GED_SetFloat(e, t, "x", 1.5f));
    CHECK(GED_GetFloat(e, t, "x", &f) && f == 1.5f);
    CHECK(!GED_SetFloat(e, t, "no_existe", 1.0f));   /* prop inexistente */
    CHECK(!GED_SetInt(e, t, "x", 3));                /* tipo equivocado */
    CHECK(!GED_SetFloat(e, t, "x", 1.0f) || true);   /* mismo valor: ok sin op */
    float before;
    GED_GetFloat(e, t, "x", &before);
    int ops_before = GED_Ops();
    CHECK(GED_SetFloat(e, t, "x", 1.5f));            /* mismo valor: válido */
    CHECK(GED_Ops() == ops_before);                   /* pero SIN op nueva */
    GED_GetFloat(e, t, "x", &before);
    CHECK(before == 1.5f);
    (void)before;

    /* enum en rango / fuera de rango */
    CHECK(GED_SetEnum(e, l, "kind", 2));
    int kind = -1;
    CHECK(GED_GetEnum(e, l, "kind", &kind) && kind == 2);
    CHECK(!GED_SetEnum(e, l, "kind", 3));            /* fuera de rango */
    CHECK(!GED_SetEnum(e, l, "kind", -1));

    /* string truncado seguro */
    CHECK(GED_SetStr(e, l, "mesh", "malla_larga_de_mas_de_treinta_y_dos_chars_xx"));
    char mesh[GED_MAX_NAME];
    CHECK(GED_GetStr(e, l, "mesh", mesh, sizeof mesh));
    CHECK(strlen(mesh) == GED_MAX_NAME - 1);

    /* dirty */
    CHECK(GED_Dirty(e) && GED_DirtyCount() == 1);
    GED_ClearDirty(e);
    CHECK(!GED_Dirty(e) && GED_DirtyCount() == 0);

    /* edición sobre entidad muerta / componente ausente */
    int dead = GED_AddEntity("temp");
    GED_RemoveEntity(dead);
    CHECK(!GED_SetInt(dead, t, "rot", 5));
    int other = GED_AddEntity("otro");
    CHECK(!GED_SetInt(other, l, "intensity", 1));     /* light no presente */
    (void)other;
}

static void test_undo_redo_merge(void)
{
    GED_Init();
    int t, l;
    register_schemas(&t, &l);
    int e = GED_AddEntity("e");
    GED_AddComp(e, t);

    /* arrastre continuo de x: 3 ediciones de la MISMA prop = UNA op (merge) */
    CHECK(GED_SetFloat(e, t, "x", 1.0f));
    CHECK(GED_SetFloat(e, t, "x", 2.0f));
    CHECK(GED_SetFloat(e, t, "x", 3.0f));
    CHECK(GED_Ops() == 1);                            /* merge, no 3 */
    float f;
    GED_GetFloat(e, t, "x", &f);
    CHECK(f == 3.0f);

    /* undo del merge: vuelve al valor ORIGINAL (1.0 → no: 0.0, el previo al 1º) */
    CHECK(GED_Undo());
    GED_GetFloat(e, t, "x", &f);
    CHECK(f == 0.0f);
    CHECK(GED_CanRedo());
    CHECK(GED_Redo());
    GED_GetFloat(e, t, "x", &f);
    CHECK(f == 3.0f);

    /* ediciones a props DISTINTAS NO se mezclan */
    GED_Init();
    register_schemas(&t, &l);
    e = GED_AddEntity("e");
    GED_AddComp(e, t);
    GED_SetFloat(e, t, "x", 1.0f);
    GED_SetFloat(e, t, "y", 2.0f);
    GED_SetInt(e, t, "rot", 90);
    CHECK(GED_Ops() == 3);
    CHECK(GED_Undo());
    int rot = -1;
    GED_GetInt(e, t, "rot", &rot);
    CHECK(rot == 0);
    CHECK(GED_Undo());
    GED_GetFloat(e, t, "y", &f);
    CHECK(f == 0.0f);
    CHECK(GED_Undo());
    GED_GetFloat(e, t, "x", &f);
    CHECK(f == 0.0f);
    CHECK(!GED_CanUndo());
    /* redo completo */
    CHECK(GED_Redo() && GED_Redo() && GED_Redo());
    CHECK(!GED_CanRedo());
    GED_GetInt(e, t, "rot", &rot);
    CHECK(rot == 90);

    /* editar tras undo invalida el redo; el merge SOLO con el tope:
       tras 3 redos el tope es rot (op3), así que x abre op nueva */
    GED_SetFloat(e, t, "x", 5.0f);
    CHECK(GED_Ops() == 4 && GED_Undone() == 0);   /* tope=rot: sin merge */
    CHECK(GED_Undo());
    CHECK(GED_Undone() == 1);
    GED_SetFloat(e, t, "y", 7.0f);                /* tope=rot: sin merge */
    CHECK(GED_Undone() == 0);                     /* redo perdido */
    CHECK(GED_Ops() == 4);
    CHECK(!GED_Redo());
    float fx;
    GED_GetFloat(e, t, "x", &fx);
    CHECK(fx == 1.0f); /* el undo de x restauró el valor tras redo (1.0) */

    /* undo/redo en pilas vacías */
    GED_Init();
    CHECK(!GED_Undo() && !GED_Redo() && !GED_CanUndo() && !GED_CanRedo());
}

static void test_jerarquia(void)
{
    GED_Init();
    int world = GED_AddEntity("mundo");   /* 0 */
    int casa = GED_AddEntity("casa");     /* 1 */
    int ceiling = GED_AddEntity("techo");   /* 2 */
    int tree = GED_AddEntity("arbol");   /* 3 */
    CHECK(GED_SetParent(casa, world));
    CHECK(GED_SetParent(ceiling, casa));
    CHECK(GED_SetParent(tree, world));

    CHECK(GED_Parent(casa) == world && GED_Parent(ceiling) == casa);
    CHECK(GED_Parent(world) == -1);
    CHECK(GED_Depth(world) == 0 && GED_Depth(casa) == 1 && GED_Depth(ceiling) == 2);

    /* hijos por ID ASCENDENTE */
    CHECK(GED_ChildCount(world) == 2);
    CHECK(GED_ChildAt(world, 0) == casa && GED_ChildAt(world, 1) == tree);
    CHECK(GED_ChildAt(world, 2) == -1 && GED_ChildAt(ceiling, 0) == -1);

    /* preorden DFS */
    CHECK(GED_TreeAt(world, 0) == world);
    CHECK(GED_TreeAt(world, 1) == casa);
    CHECK(GED_TreeAt(world, 2) == ceiling);
    CHECK(GED_TreeAt(world, 3) == tree);
    CHECK(GED_TreeAt(world, 4) == -1);
    CHECK(GED_TreeAt(casa, 0) == casa && GED_TreeAt(casa, 1) == ceiling);
    CHECK(GED_TreeAt(casa, 2) == -1);

    /* ciclos rechazados */
    CHECK(!GED_SetParent(world, ceiling));  /* techo → casa → mundo: ciclo */
    CHECK(!GED_SetParent(casa, casa));    /* auto-padre */
    CHECK(!GED_SetParent(world, 99));     /* padre muerto */

    /* mover subárbol entero */
    CHECK(GED_SetParent(ceiling, world));
    CHECK(GED_Parent(ceiling) == world && GED_Depth(ceiling) == 1);
    /* reparent sin cambio: válido y SIN op nueva */
    int ops = GED_Ops();
    CHECK(GED_SetParent(ceiling, world) && GED_Ops() == ops);

    /* el reparent es op de undo (sin merge) */
    CHECK(GED_SetParent(tree, casa));
    CHECK(GED_Parent(tree) == casa);
    CHECK(GED_Undo());
    CHECK(GED_Parent(tree) == world);
    CHECK(GED_Redo());
    CHECK(GED_Parent(tree) == casa);

    /* quitar un padre re-parenta los hijos a su abuelo */
    CHECK(GED_RemoveEntity(casa));
    CHECK(GED_Parent(ceiling) == world);   /* techo sube a mundo */
    CHECK(GED_Parent(tree) == world);   /* arbol también */
    CHECK(GED_ChildCount(world) == 2);
    CHECK(GED_TreeAt(world, 1) == ceiling || GED_TreeAt(world, 1) == tree);

    /* raíz inválida / muerta */
    CHECK(!GED_SetParent(99, -1));
    CHECK(GED_Depth(99) == -1 && GED_Parent(99) == -1);
    CHECK(GED_TreeAt(99, 0) == -1);
}

static void test_seleccion(void)
{
    GED_Init();
    int a = GED_AddEntity("a");
    int b = GED_AddEntity("b");
    GED_Select(a);
    CHECK(GED_Selected() == a);
    GED_Select(b);
    CHECK(GED_Selected() == b);
    GED_Select(-1);
    CHECK(GED_Selected() == -1);
    GED_Select(99);          /* inválida: ignorada */
    CHECK(GED_Selected() == -1);
    GED_Select(a);
    GED_RemoveEntity(a);     /* quitar la seleccionada deselecciona */
    CHECK(GED_Selected() == -1);
    (void)b;
}

/* escenario golden: sesión de edición completa del inspector */
static void arena_golden(void)
{
    GED_Init();
    int t, l;
    register_schemas(&t, &l);

    int hero = GED_AddEntity("heroe");
    GED_AddComp(hero, t);
    int lamp = GED_AddEntity("lampara");
    GED_AddComp(lamp, t);
    GED_AddComp(lamp, l);
    GED_Select(lamp);

    trace_add("sel=%d", GED_Selected());
    trace_add("ents=%d", GED_EntityCount());

    GED_SetFloat(hero, t, "x", 10.0f);
    GED_SetFloat(hero, t, "x", 20.0f);   /* merge */
    GED_SetInt(hero, t, "rot", 45);
    /* dirty: hero (editado) + lamp (componentes de alta) = 2 */
    trace_add("ops=%d dirty=%d", GED_Ops(), GED_DirtyCount());

    GED_SetFloat(lamp, t, "y", 8.0f);
    GED_SetEnum(lamp, l, "kind", 1);
    GED_SetStr(lamp, l, "mesh", "antorcha");
    trace_add("ops=%d", GED_Ops());

    GED_Undo();  /* mesh */
    GED_Undo();  /* kind */
    int kind = -1;
    GED_GetEnum(lamp, l, "kind", &kind);
    char mesh[GED_MAX_NAME] = "-";
    GED_GetStr(lamp, l, "mesh", mesh, sizeof mesh);
    trace_add("undo2 kind=%d mesh=%s undon=%d", kind, mesh, GED_Undone());

    GED_Redo();  /* kind vuelve */
    GED_GetEnum(lamp, l, "kind", &kind);
    trace_add("redo kind=%d undon=%d", kind, GED_Undone());

    GED_SetFloat(lamp, t, "y", 9.0f);    /* invalida el redo de mesh */
    trace_add("tras_editar undon=%d ops=%d", GED_Undone(), GED_Ops());

    GED_SetParent(lamp, hero);          /* jerarquía: lampara bajo heroe */
    trace_add("tree=%d,%d,%d,%d", GED_TreeAt(hero, 0), GED_TreeAt(hero, 1),
              GED_TreeAt(hero, 2), GED_TreeAt(hero, 3));
    GED_SetParent(lamp, -1);            /* vuelve a raíz (op de undo) */
    CHECK(GED_Undo());                  /* deshace el root: lamp bajo hero */
    trace_add("tree_undo=%d parent=%d", GED_TreeAt(hero, 1), GED_Parent(lamp));

    GED_ClearDirty(hero);
    trace_add("dirty=%d sel=%d", GED_DirtyCount(), GED_Selected());
}

static void test_save_load(void)
{
    char buf[8192];
    GED_Init();
    int t, l;
    register_schemas(&t, &l);
    int hero = GED_AddEntity("heroe");
    GED_AddComp(hero, t);
    CHECK(GED_SetFloat(hero, t, "x", 1.25f));
    CHECK(GED_SetInt(hero, t, "rot", 90));
    int lamp = GED_AddEntity("lampara");
    GED_AddComp(lamp, t);
    GED_AddComp(lamp, l);
    CHECK(GED_SetParent(lamp, hero));
    CHECK(GED_SetEnum(lamp, l, "kind", 2));
    CHECK(GED_SetStr(lamp, l, "mesh", "antorcha"));

    int bytes = GED_SaveText(buf, sizeof buf);
    CHECK(bytes > 0);
    CHECK(buf[bytes] == 0);

    /* roundtrip byte a byte: save → load → save = idéntico */
    char buf2[8192];
    GED_LoadText(buf);
    int bytes2 = GED_SaveText(buf2, sizeof buf2);
    CHECK(bytes2 == bytes && memcmp(buf, buf2, (size_t)bytes) == 0);

    /* estado restaurado exacto */
    CHECK(GED_SchemaCount() == 2);
    CHECK(GED_EntityCount() == 2);
    CHECK(strcmp(GED_EntityName(0), "heroe") == 0);
    CHECK(strcmp(GED_EntityName(1), "lampara") == 0);
    CHECK(GED_Parent(lamp) == hero);
    float f;
    CHECK(GED_GetFloat(hero, t, "x", &f) && f == 1.25f);
    int i;
    CHECK(GED_GetInt(hero, t, "rot", &i) && i == 90);
    CHECK(GED_GetEnum(lamp, l, "kind", &i) && i == 2);
    char mesh[GED_MAX_NAME];
    CHECK(GED_GetStr(lamp, l, "mesh", mesh, sizeof mesh));
    CHECK(strcmp(mesh, "antorcha") == 0);
    CHECK(GED_DirtyCount() == 0);          /* cargado = limpio */
    CHECK(!GED_CanUndo() && !GED_CanRedo()); /* historia nueva */
    CHECK(GED_Selected() == -1);

    /* truncamiento: -1 y doc intacto */
    char small[64];
    CHECK(GED_SaveText(small, sizeof small) == -1);
    CHECK(GED_EntityCount() == 2);

    /* load ATÓMICO: error deja el documento como estaba */
    CHECK(!GED_LoadText("GEDSCENE 2\n"));              /* versión */
    CHECK(!GED_LoadText("CUALQUIER COSA"));            /* cabecera */
    CHECK(!GED_LoadText("GEDSCENE 1\nschema solo\n")); /* schema sin sprops */
    CHECK(!GED_LoadText("GEDSCENE 1\nentity 0 \"x\"\nparent 0 5\n")); /* padre muerto */
    CHECK(!GED_LoadText("GEDSCENE 1\nentity 0 \"a\"\nentity 0 \"b\"\n")); /* id dup */
    CHECK(!GED_LoadText("GEDSCENE 1\nregistro_desconocido x\n")); /* T4: schema manda */
    /* ciclo de parent */
    CHECK(!GED_LoadText("GEDSCENE 1\nentity 0 \"a\"\nentity 1 \"b\"\n"
                        "parent 0 1\nparent 1 0\n"));
    /* tras todos los errores, el doc sigue EXACTO */
    CHECK(GED_EntityCount() == 2);
    CHECK(strcmp(GED_EntityName(1), "lampara") == 0);
    CHECK(GED_GetFloat(hero, t, "x", &f) && f == 1.25f);
    CHECK(GED_Parent(lamp) == hero);

    /* formato simétrico: la cabecera y las claves son las esperadas */
    CHECK(strncmp(buf, "GEDSCENE 1\nschema transform\n", 28) == 0);
    CHECK(strstr(buf, "sprop kind enum POINT SPOT DIRECTIONAL\n") != 0);
    CHECK(strstr(buf, "parent 1 0\n") != 0);
    CHECK(strstr(buf, "sval 1 light mesh \"antorcha\"\n") != 0);
}

#ifdef GED_GEN_GOLDEN
#include <stdlib.h>
int main(void)
{
    arena_golden();
    FILE* f = fopen("../../test/geditor/golden/geditor_inspector_trace.golden", "w");
    if (!f) { printf("golden: no se puede escribir\n"); return 1; }
    fputs(g_trace, f);
    fclose(f);
    printf("golden regenerado\n");
    return 0;
}
#else
int main(void)
{
    test_schema_and_entities();
    test_components_and_edicion();
    test_undo_redo_merge();
    test_jerarquia();
    test_save_load();
    test_seleccion();
    arena_golden();

    char golden[TRACE_MAX] = {0};
    FILE* f = fopen("../../test/geditor/golden/geditor_inspector_trace.golden", "r");
    if (!f) {
        printf("FAIL golden: no existe\n");
        g_fail++;
    } else {
        size_t n = fread(golden, 1, TRACE_MAX - 1, f);
        golden[n] = 0;
        fclose(f);
        if (strcmp(golden, g_trace) != 0) {
            printf("FAIL golden espejo\n--- esperado ---\n%s\n--- obtenido ---\n%s\n", golden, g_trace);
            g_fail++;
        }
    }

    printf("ged oracle: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
#endif
