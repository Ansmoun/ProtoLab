/* demo_gbatch.c — demo headless de gbatch (F1 #5): fases EXIT 0.
 * Un frame con materiales intercalados y elementos fuera del frustum:
 * lotes monótonos, orden estable dentro del lote, culling visible.
 */
#include "../src/gbatch.h"
#include <stdio.h>
#include <string.h>

static int fases_ok = 0, fases_total = 0;
#define FASE(cond, nombre) do { \
    ++fases_total; \
    if (cond) { ++fases_ok; printf("fase %d %-46s OK\n", fases_total, nombre); } \
    else      printf("fase %d %-46s FALLO\n", fases_total, nombre); \
} while (0)

int main(void)
{
    GBA_Plano fr[6];
    const float nn[6][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    for (int i = 0; i < 6; ++i) {
        for (int c = 0; c < 3; ++c) fr[i].n[c] = -nn[i][c];
        fr[i].d = 9.0f;   /* cubo [-9,9]^3 */
    }

    FASE(GBA_ResultStr(GBA_OK)[0] == 'O', "result str");

    GBA_Begin();
    /* 15 elementos: 3 materiales intercalados, algunos fuera del cubo */
    const uint32_t mats[15] = {5,3,5,1,3,5,1,3,1,5,3,1,5,3,1};
    int visibles_esperados = 0;
    for (int i = 0; i < 15; ++i) {
        GBA_Item it;
        float x = (float)((i * 5) % 24) - 12.0f;   /* -12..11: algunos fuera */
        it.x = x; it.y = 0; it.z = 0;
        it.r = 1.0f;
        it.material = mats[i];
        it.secuencia = 0;
        it.usuario = (uint32_t)(100 + i);
        if (x <= 8.0f) ++visibles_esperados;
        GBA_Push(&it);
    }
    GBA_Item cielo = { 0, 0, 0, -1.0f, 9, 0, 999 };
    GBA_Push(&cielo);
    ++visibles_esperados;

    FASE(GBA_End(fr) == GBA_OK, "end del frame");
    FASE(GBA_VisibleCount() == (uint32_t)visibles_esperados,
         "culling: visibles = esperados");
    FASE(GBA_Descartados() == 15u + 1u - (uint32_t)visibles_esperados,
         "descartados = empujados - visibles");

    /* lotes monótonos 1,3,5,9 y estabilidad dentro del lote */
    GBA_Lote l;
    FASE(GBA_LoteCount() == 4, "4 lotes (1/3/5/9)");
    int mono = 1, previo = 0;
    for (uint32_t i = 0; i < GBA_LoteCount(); ++i) {
        GBA_LoteAt(i, &l);
        if (i > 0 && l.material <= previo) mono = 0;
        previo = (int)l.material;
    }
    FASE(mono, "lotes monótonos crecientes");
    GBA_Item v;
    GBA_LoteAt(0, &l);
    int estable = 1;
    uint32_t prevUsr = 0;
    for (uint32_t j = 0; j < l.cuenta; ++j) {
        GBA_VisibleAt(l.primero + j, &v);
        if (v.usuario < prevUsr) estable = 0;
        prevUsr = v.usuario;
    }
    FASE(estable, "orden de envío intacto dentro del lote 1");
    FASE(GBA_VisibleAt(GBA_VisibleCount(), &v) == GBA_ERR_ARGS,
         "consulta fuera de rango = ARGS");
    FASE(GBA_End(fr) == GBA_ERR_ESTADO, "end doble = ESTADO");
    GBA_Begin();
    FASE(GBA_VisibleCount() == 0, "Begin abre frame limpio");

    printf("== gbatch demo: %d/%d fases EXIT %d ==\n", fases_ok, fases_total,
           fases_ok == fases_total ? 0 : 1);
    return fases_ok == fases_total ? 0 : 1;
}
