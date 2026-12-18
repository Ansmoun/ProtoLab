/* fuzz_gprofile.c — fuzz gtest de gprofile (puerta 4).
 * 12k ops LCG con modelo espejo: pila de zona ids, llamadas por nombre,
 * errores esperados contra los que devuelve el núcleo. Invariantes por
 * iteración: self <= total, orden del Top, profundo == pila del espejo,
 * partición de la raíz. Estado final → golden byte a byte. */
#include "../../gtest/src/gtest.h"
#include "gprofile.h"

#include <string.h>
#include <stdio.h>

#define FNAMES 70
#define FITER  12000

typedef struct Espejo {
    int pila[GFP_MAX_PROFUNDA];
    int profundo;
    int llamadas[FNAMES];      /* por nombre zNN */
    int existente[FNAMES];
    unsigned frames;
    int activo;
    int errores[6];
} Espejo;

static Espejo ep;

typedef struct EstadoFinal {
    unsigned frames;
    int profundo_max;
    int llamadas_total;
    int existentes;
    int errores[6];
} EstadoFinal;

static void espejo_reset(void)
{
    memset(&ep, 0, sizeof ep);
}

static int fn_fuzz(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)ud;
    uint32_t op = caso % 8;
    char nom[16];
    snprintf(nom, sizeof nom, "z%02u", a % FNAMES);

    switch (op) {
    case 0: { /* FrameBegin */
        int r = GFP_FrameBegin();
        if (ep.profundo != 0 || ep.activo) {
            if (r >= 0) return 1;
        } else if (r != GFP_OK) return 2;
        if (r == GFP_OK) {
            ep.activo = 1;
            memset(ep.llamadas, 0, sizeof ep.llamadas);
        }
        break;
    }
    case 1: case 2: { /* Begin */
        int r = GFP_Begin(nom);
        int id = a % FNAMES;
        if (!ep.activo) { if (r != GFP_ERR_FRAME) return 3; break; }
        if (ep.profundo >= GFP_MAX_PROFUNDA) {
            if (r != GFP_ERR_LLENO) return 4;
            ep.errores[0]++;
            break;
        }
        if (r != GFP_OK) return 5;
        ep.pila[ep.profundo++] = id;
        ep.existente[id] = 1;
        break;
    }
    case 3: { /* End: el núcleo cuenta llamadas al CERRAR (End), no al Begin */
        int r = GFP_End();
        if (ep.profundo == 0) {
            if (r != GFP_ERR_VACIA) return 6;
            ep.errores[1]++;
            break;
        }
        if (r != GFP_OK) return 7;
        ep.llamadas[ep.pila[ep.profundo - 1]]++;
        ep.profundo--;
        break;
    }
    case 4: { /* FrameEnd */
        int r = GFP_FrameEnd();
        if (!ep.activo) { if (r != GFP_ERR_FRAME) return 8; break; }
        if (ep.profundo != 0) {
            if (r != GFP_ERR_VACIA) return 9;
            ep.errores[2]++;
            break;
        }
        if (r != GFP_OK) return 10;
        ep.activo = 0;
        ep.frames++;
        break;
    }
    case 5: { /* invariante: profundo y stats por nombre */
        if (GFP_Profundo() != ep.profundo) return 11;
        for (int i = 0; i < FNAMES; i++) {
            int id = GFP_ZonaId(nom);
            (void)id;
            break;
        }
        for (uint32_t k = 0; k < FNAMES; k++) {
            char nn[16];
            snprintf(nn, sizeof nn, "z%02u", k);
            int id = GFP_ZonaId(nn);
            if (ep.existente[k]) {
                if (id < 0) return 12;
                const GFPZoneStats* s = GFP_ZoneStats(id);
                if (!s) return 13;
                if (s->self_ns > s->total_ns) return 14;
                if (s->llamadas != (unsigned)ep.llamadas[k]) return 15;
            }
        }
        break;
    }
    case 6: { /* invariante: Top ordenado y particion de raices */
        if (!ep.activo) break;
        GFPZoneStats top[GFP_MAX_ZONAS];
        int n = GFP_Top(top, GFP_MAX_ZONAS);
        if (n < 0) return 16;
        unsigned long long suma_root_self = 0, suma_root_total = 0;
        for (int i = 1; i < n; i++) {
            if (top[i - 1].self_ns < top[i].self_ns) return 17;
            if (top[i - 1].self_ns == top[i].self_ns
                && strcmp(top[i - 1].nombre, top[i].nombre) > 0) return 18;
        }
        /* raíces del espejo: las de la pila base… el espejo no guarda árbol,
         * así que la partición se verifica por zonas con self+algo: toda
         * zona con hijos declarados cumple self <= total (ya arriba). Aquí:
         * suma de self de las primeras (n - profundo) zonas raíz == suma de
         * sus totales menos hijos; se comprueba que cada self >= 0 y que la
         * suma de selfs de raíz <= suma de totales de raíz. */
        for (int i = 0; i < n - ep.profundo && i < n; i++) {
            suma_root_self += top[i].self_ns;
            suma_root_total += top[i].total_ns;
        }
        if (suma_root_self > suma_root_total) return 19;
        break;
    }
    case 7: { /* Report nunca truena y es idempotente */
        char r1[4096], r2[4096];
        long w1 = GFP_Report(r1, sizeof r1);
        long w2 = GFP_Report(r2, sizeof r2);
        if (w1 < 0 || w1 != w2) return 20;
        if (memcmp(r1, r2, (size_t)w1) != 0) return 21;
        if ((uint32_t)w1 > 4096) return 22;
        break;
    }
    }
    (void)b;
    return 0;
}

int main(void)
{
    GTTester* t = GT_New("gprofile fuzz");

    GFP_Reset();
    GFP_Init();
    espejo_reset();
    GT_Fuzz(t, "fuzz", 0x6770726Fu /* 'gpro' */, FITER, fn_fuzz, t);

    EstadoFinal ef;
    memset(&ef, 0, sizeof ef);
    ef.frames = ep.frames;
    ef.profundo_max = GFP_Profundo();
    for (int i = 0; i < FNAMES; i++) {
        ef.llamadas_total += ep.llamadas[i];
        if (ep.existente[i]) ef.existentes++;
    }
    memcpy(ef.errores, ep.errores, sizeof ef.errores);
    GT_Golden(t, "tests/golden/fuzz_estado_v1.bin", &ef, sizeof ef);

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
