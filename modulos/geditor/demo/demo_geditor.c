/* demo_geditor — demo headless del inspector: una sesión de edición.
 * Determinista, sin Nuklear, 5 fases: documento, edición con arrastre,
 * undo/redo, save/load y dock+brush. La salida es la captura dorada. */
#include "ged.h"
#include "ged_brush.h"
#include "ged_dock.h"

#include <stdio.h>
#include <string.h>

static void dump_doc(void)
{
    printf("   doc=%d schemas=%d entidades=%d ops=%d undone=%d dirty=%d\n",
           GED_DocActive(), GED_SchemaCount(), GED_EntityCount(),
           GED_Ops(), GED_Undone(), GED_DirtyCount());
}

int main(void)
{
    /* FASE 1 — documento: schema material (STR+FLOAT) y dos entidades. */
    printf("== fase 1: documento ==\n");
    GED_Init();
    GED_Schema m;
    memset(&m, 0, sizeof m);
    strcpy(m.name, "material");
    m.prop_count = 2;
    strcpy(m.props[0].name, "shader"); m.props[0].type = GED_T_STR;
    strcpy(m.props[1].name, "opacidad"); m.props[1].type = GED_T_FLOAT;
    printf("   schema=%d\n", GED_RegisterSchema(&m));
    int pared = GED_AddEntity("pared");
    int suelo = GED_AddEntity("suelo");
    GED_AddComp(pared, 0);
    GED_AddComp(suelo, 0);
    GED_Select(pared);
    printf("   pared=%d suelo=%d seleccion=%d\n", pared, suelo, GED_Selected());
    dump_doc();

    /* FASE 2 — edición: un arrastre continuo de opacidad es UNA op. */
    printf("== fase 2: edicion ==\n");
    GED_SetStr(pared, 0, "shader", "tex_muro");
    GED_SetFloat(pared, 0, "opacidad", 0.5f);
    GED_SetFloat(pared, 0, "opacidad", 0.75f);
    GED_SetFloat(pared, 0, "opacidad", 1.0f);
    float f = 0;
    char s[GED_MAX_NAME];
    GED_GetFloat(pared, 0, "opacidad", &f);
    GED_GetStr(pared, 0, "shader", s, (int)sizeof s);
    printf("   shader=%s opacidad=%.1f ops=%d (arrastre=1)\n", s, (double)f, GED_Ops());
    dump_doc();

    /* FASE 3 — undo/redo: el arrastre vuelve al ORIGINAL; redo re-aplica. */
    printf("== fase 3: undo/redo ==\n");
    GED_Undo();
    GED_GetFloat(pared, 0, "opacidad", &f);
    printf("   undo: opacidad=%.1f undone=%d\n", (double)f, GED_Undone());
    GED_Redo();
    GED_GetFloat(pared, 0, "opacidad", &f);
    printf("   redo: opacidad=%.1f undone=%d\n", (double)f, GED_Undone());
    dump_doc();

    /* FASE 4 — save/load: roundtrip del documento a texto epairs. */
    printf("== fase 4: save/load ==\n");
    char buf[4096];
    int bytes = GED_SaveText(buf, (int)sizeof buf);
    printf("   save=%d bytes\n", bytes);
    GED_ClearDirty(pared);
    GED_LoadText(buf);
    dump_doc();
    char buf2[4096];
    printf("   roundtrip=%s\n",
           GED_SaveText(buf2, (int)sizeof buf2) == bytes && strcmp(buf, buf2) == 0
               ? "byte a byte" : "FALLO");

    /* FASE 5 — dock+brush: binding de assets con sync, y un brush. */
    printf("== fase 5: dock+brush ==\n");
    GAConfig gacfg = { 0, 0 };
    GA_Init(&gacfg);
    int tex = GA_Id("tex_muro");
    int b = GED_DockBind(pared, 0, "shader", "tex_muro");
    GA_Publish(tex, "PNG", 3);
    printf("   bind=%d sync=%d (recarga detectada)\n", b, GED_DockSync());
    GED_BrushClear();
    GED_BrushPlaneN(-1, 0, 0, 0);
    GED_BrushPlaneN(1, 0, 0, 2);
    GED_BrushPlaneN(0, -1, 0, 0);
    GED_BrushPlaneN(0, 1, 0, 2);
    GED_BrushPlaneN(0, 0, -1, 0);
    GED_BrushPlaneN(0, 0, 1, 2);
    float mn[3], mx[3];
    GED_BrushAABB(mn, mx);
    printf("   brush: planos=%d aabb=(%.0f,%.0f,%.0f)-(%.0f,%.0f,%.0f)\n",
           GED_BrushPlanes(), (double)(mn[0] + 0.0f), (double)(mn[1] + 0.0f),
           (double)(mn[2] + 0.0f), (double)mx[0], (double)mx[1], (double)mx[2]);
    return 0;
}
