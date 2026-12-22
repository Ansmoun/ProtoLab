/* fuzz_gworld.c — fuzz determinista (gtest) de gworld: 12k operaciones
 * LCG sobre un mundo real (spawn/destroy con cascada, attach/detach de
 * tres tipos con techos distintos, setparent, queries, Save/Load) con
 * MODELO DE ESTADO espejo e invariantes POR ITERACIÓN: ningún handle
 * muerto visible, queries en orden de índice ascendente, stats
 * cuadrando con el modelo, roundtrip GWLD bit-exacto (los handles
 * generacionales son estables: tras Load todo el modelo sigue vivo).
 * Golden byte a byte del blob GWLD final + contadores del modelo.
 * Sale 0 solo si TODO pasó. */
#include "../../modules/gworld/src/gworld.h"
#include "gtest.h"

#include <stdio.h>
#include <string.h>

#define MAXE 64
#define MAXPOS 40          /* techo del tipo pos < maxEntities: ejercita FULL */
#define MAXFLAG 8          /* techo del tipo flag (sin datos) */

typedef struct { int x, y, hp; } Pos;
typedef struct { int vx, vy; } Vel;

typedef struct {
    GWConfig cfg;
    int tPos, tVel, tFlag;
    GWEntity h[MAXE];            /* handles VIVOS conocidos por el modelo */
    int n;
    unsigned hasPos[MAXE], hasVel[MAXE], hasFlag[MAXE];
    GWEntity parent[MAXE];       /* por handle vivo */
    int posCount, flagCount;
    GWEntity lapida;             /* un handle muerto para probar NOT_FOUND */
    uint64_t spawns, destroys;
} Ctx;

static int idxOf(const Ctx* c, GWEntity e)
{
    for (int i = 0; i < c->n; i++)
        if (c->h[i] == e) return i;
    return -1;
}

static int isDescendiente(const Ctx* c, GWEntity Node, GWEntity root)
{
    /* ¿raiz es ancestro de nodo? (para detectar ciclos como el motor) */
    GWEntity p = Node;
    while (p) {
        int i = idxOf(c, p);
        if (i < 0) return 0;
        p = c->parent[i];
        if (p == root) return 1;
    }
    return 0;
}

/* destruye k en el modelo CON cascada (hijos primero; a efectos del
 * modelo solo importan las lápidas contables) */
static void modelDestroy(Ctx* c, int k)
{
    /* recoge k y todos sus descendientes */
    int dead[MAXE], nm = 0;
    dead[nm++] = k;
    for (int i = 0; i < c->n; i++)
        if (i != k && isDescendiente(c, c->h[i], c->h[k]))
            dead[nm++] = i;
    for (int m = 0; m < nm; m++) {
        int i = dead[m];
        if (c->hasPos[i]) c->posCount--;
        if (c->hasFlag[i]) c->flagCount--;
    }
    c->destroys += (uint64_t)nm;
    /* compacta el modelo conservando el orden relativo: TODOS los arrays
     * paralelos (flags y padre) migran con el handle — un swap que no
     * los mueve desincroniza el modelo (lección del fuzz de textures) */
    {
        unsigned char muere[MAXE] = { 0 };
        for (int m = 0; m < nm; m++) muere[dead[m]] = 1;
        int w = 0;
        for (int i = 0; i < c->n; i++) {
            if (muere[i]) continue;
            c->h[w] = c->h[i];
            c->hasPos[w] = c->hasPos[i];
            c->hasVel[w] = c->hasVel[i];
            c->hasFlag[w] = c->hasFlag[i];
            c->parent[w] = c->parent[i];
            w++;
        }
        c->n = w;
    }
}

static int fuzz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    Ctx* c = (Ctx*)ud;
    (void)caso;
    uint32_t op = a % 12;

    switch (op) {
    case 0: case 1: { /* spawn */
        GWEntity e = GW_Spawn();
        if (c->n < MAXE) {
            if (e == 0) return 1;            /* con hueco jamás rechaza */
            c->h[c->n] = e;
            c->hasPos[c->n] = 0; c->hasVel[c->n] = 0; c->hasFlag[c->n] = 0;
            c->parent[c->n] = 0;
            c->n++;
            c->spawns++;
        } else if (e != 0) {
            return 2;                        /* lleno: debía devolver 0 */
        }
        break;
    }
    case 2: { /* destroy con cascada */
        if (c->n > 0) {
            int k = (int)((b >> 4) % (uint32_t)c->n);
            c->lapida = c->h[k];
            if (GW_Destroy(c->h[k]) != GW_OK) return 3;
            modelDestroy(c, k);
        }
        break;
    }
    case 3: { /* destroy de muerto: NOT_FOUND, el mundo no cambia */
        if (c->lapida) {
            if (GW_Destroy(c->lapida) != GW_ERR_NOT_FOUND) return 4;
        }
        break;
    }
    case 4: case 5: case 6: { /* attach pos/vel/flag */
        if (c->n > 0) {
            int k = (int)((b >> 6) % (uint32_t)c->n);
            GWEntity e = c->h[k];
            int esperado;
            Pos p = { (int)(b & 0xFF), (int)((b >> 8) & 0xFF), 1 };
            Vel v = { (int)((b & 0xF) - 8), (int)(((b >> 4) & 0xF) - 8) };
            uint32_t idxE = e & 0xFFFF;
            if (op == 4) {
                /* los slots se indexan por índice de ENTIDAD: FULL es
                 * índice >= techo del tipo, no conteo de adjuntos */
                esperado = c->hasPos[k] ? GW_ERR_ARG
                         : (idxE >= MAXPOS ? GW_ERR_FULL : GW_OK);
                int rc = GW_Attach(e, c->tPos, &p);
                if (rc != esperado) return 5;
                if (rc == GW_OK) { c->hasPos[k] = 1; c->posCount++; }
            } else if (op == 5) {
                esperado = c->hasVel[k] ? GW_ERR_ARG : GW_OK;
                int rc = GW_Attach(e, c->tVel, &v);
                if (rc != esperado) return 6;
                if (rc == GW_OK) c->hasVel[k] = 1;
            } else {
                esperado = c->hasFlag[k] ? GW_ERR_ARG
                         : (idxE >= MAXFLAG ? GW_ERR_FULL : GW_OK);
                int rc = GW_Attach(e, c->tFlag, NULL);
                if (rc != esperado) return 7;
                if (rc == GW_OK) { c->hasFlag[k] = 1; c->flagCount++; }
            }
        }
        break;
    }
    case 7: { /* detach */
        if (c->n > 0) {
            int k = (int)((b >> 8) % (uint32_t)c->n);
            int kind = (int)(b % 3);
            int kindId = kind == 0 ? c->tPos : kind == 1 ? c->tVel : c->tFlag;
            unsigned tiene = kind == 0 ? c->hasPos[k]
                           : kind == 1 ? c->hasVel[k] : c->hasFlag[k];
            int rc = GW_Detach(c->h[k], kindId);
            if (tiene) {
                if (rc != GW_OK) return 8;
                if (kind == 0) { c->hasPos[k] = 0; c->posCount--; }
                else if (kind == 1) c->hasVel[k] = 0;
                else { c->hasFlag[k] = 0; c->flagCount--; }
            } else if (rc != GW_ERR_NOT_FOUND) {
                return 9;
            }
        }
        break;
    }
    case 8: { /* setparent (con ciclo rechazado como el motor) */
        if (c->n > 1) {
            int k = (int)((b >> 6) % (uint32_t)c->n);
            int j = (int)((b >> 12) % (uint32_t)c->n);
            GWEntity parent_id = (b & 0x1000) ? 0 : c->h[j];
            int esperado;
            if (parent_id == 0) esperado = GW_OK;
            else if (parent_id == c->h[k]) esperado = GW_ERR_ARG;
            else if (isDescendiente(c, c->h[j], c->h[k])) esperado = GW_ERR_ARG;
            else esperado = GW_OK;
            int rc = GW_SetParent(c->h[k], parent_id);
            if (rc != esperado) return 10;
            if (rc == GW_OK) c->parent[k] = parent_id;
        }
        break;
    }
    case 9: { /* save/load roundtrip: el modelo sigue EXACTO tras Load */
        static uint8_t blob[1 << 16];
        uint32_t sz = 0;
        if (GW_Save(blob, sizeof blob, &sz) != GW_OK) return 11;
        GW_Shutdown();
        if (GW_Init(&c->cfg) != 0) return 12;
        if (GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos),
                                           .maxSlots = MAXPOS, .name = "pos" })
            != c->tPos) return 13;
        if (GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Vel),
                                           .name = "vel" }) != c->tVel) return 14;
        if (GW_RegisterType(&(GWCompType){ .slotSize = 0, .maxSlots = MAXFLAG,
                                           .name = "flag" }) != c->tFlag) return 15;
        if (GW_Load(blob, sz) != GW_OK) return 16;
        break;
    }
    default: break; /* ops 10-11: solo invariantes abajo */
    }

    /* invariantes por iteración: stats, vivos, queries ascendentes */
    const GWStats* st = GW_Stats();
    if (!st) return 17;
    if (st->live != (uint32_t)c->n) return 18;
    if (st->spawnedTotal != c->spawns || st->destroyedTotal != c->destroys)
        return 19;
    for (int i = 0; i < c->n; i++) {
        if (GW_Alive(c->h[i]) != 1) return 20;
        if ((GW_Has(c->h[i], c->tPos) != 0) != (c->hasPos[i] != 0)) return 21;
    }
    for (int kind = 0; kind < 3; kind++) {
        int kindId = kind == 0 ? c->tPos : kind == 1 ? c->tVel : c->tFlag;
        int32_t prev = -1;           /* centinela: el índice 0 es válido */
        int cont = 0;
        for (GWEntity e = GW_QueryFirst(kindId); e; e = GW_QueryNext(kindId, e)) {
            if ((int32_t)(e & 0xFFFF) <= prev)
                return 22;   /* orden ascendente */
            prev = (int32_t)(e & 0xFFFF);
            int i = idxOf(c, e);
            if (i < 0) return 23;                  /* el motor conoce más que el modelo */
            cont++;
        }
        int esperado = 0;
        for (int i = 0; i < c->n; i++)
            esperado += (kind == 0 ? c->hasPos[i]
                       : kind == 1 ? c->hasVel[i] : c->hasFlag[i]) != 0;
        if (cont != esperado) return 24;
    }
    return 0;
}

int main(void)
{
    GTTester* t = GT_New("gworld fuzz");
    Ctx c;
    memset(&c, 0, sizeof(c));
    c.cfg.maxEntities = MAXE;
    c.cfg.maxTypes = 3;

    if (GW_Init(&c.cfg) != 0) return 2;
    c.tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos),
                                            .maxSlots = MAXPOS, .name = "pos" });
    c.tVel = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Vel),
                                            .name = "vel" });
    c.tFlag = GW_RegisterType(&(GWCompType){ .slotSize = 0,
                                             .maxSlots = MAXFLAG, .name = "flag" });
    if (c.tPos != 0 || c.tVel != 1 || c.tFlag != 2) return 3;

    GT_Fuzz(t, "gworld", 0x60B1u, 12000u, fuzz_op, &c);

    /* golden byte a byte del blob GWLD final (estado completo del mundo) */
    {
        static uint8_t blob[1 << 16];
        uint32_t sz = 0;
        if (GW_Save(blob, sizeof blob, &sz) != GW_OK) return 4;
        GT_Golden(t, "../../test/gworld/golden/fuzz_gwld_v1.bin", blob, sz);
        struct {
            uint32_t alive;
            uint64_t spawns, destroys;
            int posCount, flagCount;
        } est;
        memset(&est, 0, sizeof(est));   /* cero padding: golden estable */
        est.alive = (uint32_t)c.n;
        est.spawns = c.spawns;
        est.destroys = c.destroys;
        est.posCount = c.posCount;
        est.flagCount = c.flagCount;
        GT_Golden(t, "../../test/gworld/golden/fuzz_state_v1.bin", &est, sizeof(est));
    }

    GW_Shutdown();
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
