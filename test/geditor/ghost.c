// ghost.c — con -DGED_DISABLED el modulo NO EXISTE.
#ifndef GED_DISABLED
#define GED_DISABLED
#endif
#include "../../modulos/geditor/src/ged.h"
#include <stdio.h>

int main(void)
{
    int f = 0;
    if (GED_RegisterSchema(0) != -1) f++;
    int e = GED_AddEntity("x");
    if (e != -1) f++;
    if (GED_EntityCount() != 0 || GED_SchemaCount() != 0) f++;
    if (GED_SetInt(e, 0, "x", 1) || GED_Undo() || GED_Redo()) f++;
    if (GED_Selected() != -1 || GED_DirtyCount() != 0 || GED_Ops() != 0) f++;
    if (GED_SetParent(e, -1) || GED_Parent(e) != -1 || GED_Depth(e) != -1) f++;
    if (GED_ChildCount(0) != 0 || GED_ChildAt(0, 0) != -1 || GED_TreeAt(0, 0) != -1) f++;
    printf("modo fantasma: %s\n", f ? "FALLO" : "ok");
    return f ? 1 : 0;
}
