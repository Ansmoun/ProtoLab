/* test_gworld.c — oráculo de gworld (27) sobre gtest (framework de la
 * casa). Migración F0: mismos escenarios que el oráculo clásico,
 * contabilizados por GTTester (un fallo jamás aborta; GT_ExitCode
 * decide). NUEVO en F0: golden byte a byte de un Save GWLD en disco +
 * presupuestos con GT_Budget (límite duro). Determinista. */
#include "../../modules/gworld/src/gworld.h"
#include "gtest.h"

#include <stdio.h>
#include <string.h>

typedef struct { int x, y, hp; } Pos;
typedef struct { int tier; } AI;

int main(void)
{
    GTTester* t = GT_New("gworld oracle");

    /* 1. spawn/destroy/alive + generaciones (lápida: el viejo no resucita) */
    {
        GWConfig cfg = { 0, 0 };
        GT_CheckEqI64(t, GW_Init(&cfg), 0, "init");
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos),
                                                  .name = "pos" });
        GT_CheckEqI64(t, tPos, 0, "tipo pos = 0");
        GWEntity e = GW_Spawn();
        GT_Check(t, e != 0, "spawn");
        GT_CheckEqI64(t, GW_Alive(e), 1, "vivo");
        GT_CheckEqU64(t, GW_Generation(e), 1, "primera generación = 1");
        uint32_t idx = e & 0xFFFF;
        GT_CheckEqI64(t, GW_Destroy(e), GW_OK, "destroy");
        GT_CheckEqI64(t, GW_Alive(e), GW_ALIVE_NO, "viejo muerto");
        GWEntity e2 = GW_Spawn();
        GT_Check(t, (e2 & 0xFFFF) == idx, "reuso la ranura");
        GT_CheckEqU64(t, GW_Generation(e2), 3,
                      "gen subió dos veces (spawn+lápida)");
        GT_CheckEqI64(t, GW_Alive(e), 0, "el handle viejo NO resucita");
        GT_CheckEqI64(t, GW_Destroy(e), GW_ERR_NOT_FOUND, "destroy de muerto");
        GT_Check(t, GW_Stats()->live == 1 && GW_Stats()->spawnedTotal == 2
                    && GW_Stats()->destroyedTotal == 1, "stats");
        GW_Shutdown();
    }

    /* 2. componentes: attach/get/detach con datos; detach de muerto */
    {
        GWConfig cfg = { 0, 0 };
        GW_Init(&cfg);
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        int tAI  = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(AI),  .name = "ai" });
        GWEntity e = GW_Spawn();
        Pos p = { 3, 4, 100 };
        GT_CheckEqI64(t, GW_Attach(e, tPos, &p), GW_OK, "attach");
        GT_CheckEqI64(t, GW_Attach(e, tPos, &p), GW_ERR_ARG, "doble attach = ARG");
        Pos *q = (Pos *)GW_Get(e, tPos);
        GT_Check(t, q && q->x == 3 && q->hp == 100, "get con datos");
        q->hp = 42;
        GT_CheckEqI64(t, ((Pos *)GW_Get(e, tPos))->hp, 42, "mutación in situ");
        GT_CheckEqI64(t, GW_Has(e, tAI), 0, "sin IA");
        GT_CheckEqI64(t, GW_Attach(e, tAI, &(AI){ 2 }), GW_OK, "attach IA");
        GT_CheckEqI64(t, GW_Detach(e, tAI), GW_OK, "detach IA");
        GT_Check(t, GW_Get(e, tAI) == NULL, "get tras detach = NULL");
        GW_Destroy(e);
        GT_Check(t, GW_Get(e, tPos) == NULL, "get de muerto = NULL");
        GWEntity e2 = GW_Spawn();      /* misma ranura, nueva gen */
        GT_CheckEqI64(t, GW_Has(e2, tPos), 0, "componentes limpiados en la lápida");
        GW_Shutdown();
    }

    /* 3. queries por tipo en orden de índice (determinista) */
    {
        GWConfig cfg = { 0, 0 };
        GW_Init(&cfg);
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        int tAI  = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(AI),  .name = "ai" });
        GWEntity a = GW_Spawn(), b = GW_Spawn(), c = GW_Spawn();
        GW_Attach(a, tPos, &(Pos){ 1, 0, 0 });
        GW_Attach(c, tPos, &(Pos){ 2, 0, 0 });
        GW_Attach(b, tAI,  &(AI){ 1 });
        GWEntity it = GW_QueryFirst(tPos);
        GT_Check(t, it == a, "query primero = a");
        it = GW_QueryNext(tPos, it);
        GT_Check(t, it == c, "query salta a b (sin pos)");
        it = GW_QueryNext(tPos, it);
        GT_CheckEqU64(t, it, 0, "fin de query");
        GW_Destroy(b);               /* matar durante la vida no rompe la query de pos */
        it = GW_QueryFirst(tAI);
        GT_CheckEqU64(t, it, 0, "query tipo de muerto = vacía");
        GT_Check(t, GW_EntityAt(0) == a && GW_EntityAt(1) == 0,
                 "entityAt filtra muertos");
        GW_Shutdown();
    }

    /* 4. determinismo: dos mundos gemelos memcmp */
    {
        static char ca[2048], cb[2048];
        memset(ca, 0, sizeof ca); memset(cb, 0, sizeof cb);
        for (int w = 0; w < 2; w++) {
            char *dst = w ? cb : ca;
            size_t off = 0;
            GWConfig cfg = { 64, 0 };
            GW_Init(&cfg);
            int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
            for (int i = 0; i < 10; i++) {
                GWEntity e = GW_Spawn();
                GW_Attach(e, tPos, &(Pos){ i, i * 2, 100 - i });
            }
            GW_Destroy(GW_EntityAt(3));   /* lápida en medio */
            GW_Destroy(GW_EntityAt(7));
            GWEntity m = GW_Spawn();      /* reuso de ranura 3 */
            GW_Attach(m, tPos, &(Pos){ 99, 0, 1 });
            for (GWEntity e = GW_QueryFirst(tPos); e; e = GW_QueryNext(tPos, e)) {
                Pos *p = (Pos *)GW_Get(e, tPos);
                off += (size_t)snprintf(dst + off, 64, "%u %d %d %d\n",
                                        GW_Generation(e), p->x, p->y, p->hp);
            }
            GW_Shutdown();
        }
        GT_CheckBytes(t, ca, cb, sizeof ca, "mundos gemelos idénticos (memcmp)");
    }

    /* 5. límites y errores */
    {
        GWConfig cfg = { 4, 2 };
        GW_Init(&cfg);
        GT_CheckEqI64(t, GW_RegisterType(NULL), GW_ERR_ARG, "tipo nulo");
        int tA = GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "flag" });
        int tB = GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "flag2" });
        GT_Check(t, tA == 0 && tB == 1, "dos tipos");
        GT_CheckEqI64(t, GW_RegisterType(&(GWCompType){ .slotSize = 0 }),
                      GW_ERR_FULL, "tercer tipo = FULL (maxTypes=2)");
        GWEntity e[5];
        int i = 0;
        for (; i < 4; i++) { e[i] = GW_Spawn(); GT_Check(t, e[i] != 0, "spawn i"); }
        GT_CheckEqU64(t, GW_Spawn(), 0, "quinto = mundo lleno");
        GT_CheckEqI64(t, GW_Attach(e[0], tA, NULL), GW_OK,
                      "flag sin datos: attach NULL ok");
        GT_Check(t, GW_Get(e[0], tA) != NULL, "flag: get no NULL");
        GT_CheckEqI64(t, GW_Attach(0, tA, NULL), GW_ERR_NOT_FOUND, "attach handle 0");
        GT_CheckEqI64(t, GW_Attach(e[0], 7, NULL), GW_ERR_ARG, "attach tipo malo");
        GT_CheckEqI64(t, GW_Has(e[0], 7), GW_ERR_ARG, "has tipo malo");
        GT_CheckEqU64(t, GW_EntityAt(999), 0, "entityAt fuera de rango");
        GT_CheckEqU64(t, GW_QueryFirst(5), 0, "query tipo malo = 0");
        GW_Shutdown();
        GT_CheckEqU64(t, GW_Spawn(), 0, "spawn tras shutdown = 0");
        GT_Check(t, GW_Stats() == NULL, "stats tras shutdown = NULL");
    }

    /* 6. defectos: 4096 entidades, 16 tipos */
    {
        GWConfig cfg = { 0, 0 };
        GW_Init(&cfg);
        int last = -1;
        for (int i = 0; i < 16; i++)
            last = GW_RegisterType(&(GWCompType){ .slotSize = 0 });
        GT_CheckEqI64(t, last, 15, "16 tipos por defecto");
        GT_CheckEqI64(t, GW_RegisterType(&(GWCompType){ .slotSize = 0 }),
                      GW_ERR_FULL, "17º tipo = FULL");
        int n = 0;
        for (;;) { GWEntity x = GW_Spawn(); if (!x) break; n++; }
        GT_CheckEqI64(t, n, 4096, "4096 entidades por defecto");
        GT_CheckEqU64(t, GW_Stats()->live, 4096, "live=4096");
        GW_Shutdown();
    }

    /* 7. serialización GWLD1: salva/carga roundtrip + handles intactos */
    {
        static uint8_t blob[1 << 20];
        uint32_t sz = 0;
        GWConfig cfg = { 16, 0 };
        GW_Init(&cfg);
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        int tAI  = GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "ai" });
        GWEntity a = GW_Spawn(), b = GW_Spawn(), c = GW_Spawn();
        GW_Attach(a, tPos, &(Pos){ 1, 2, 30 });
        GW_Attach(c, tPos, &(Pos){ 5, 6, 70 });
        GW_Attach(a, tAI, NULL);
        GW_Destroy(b);                       /* lápida en ranura 1 */
        GW_Destroy(c);                       /* lápida en ranura 2 */
        GWEntity d = GW_Spawn();            /* reuso LIFO: ranura 2 */
        GW_Attach(d, tPos, &(Pos){ 9, 9, 90 });
        GT_CheckEqI64(t, GW_Save(blob, sizeof blob, &sz), GW_OK, "save");
        GWEntity alive_a = a, alive_d = d;
        GW_Shutdown();
        /* mundo recién iniciado con los mismos parámetros */
        GW_Init(&cfg);
        GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "ai" });
        GT_CheckEqI64(t, GW_Load(blob, sz), GW_OK, "load");
        GT_CheckEqU64(t, GW_Stats()->live, 2, "load: 2 vivas");
        GT_Check(t, GW_Alive(alive_a) == 1 && GW_Alive(alive_d) == 1,
                 "handles intactos tras roundtrip");
        GT_CheckEqI64(t, GW_Alive(b), 0, "el muerto sigue muerto tras load");
        Pos *pa = (Pos *)GW_Get(alive_a, tPos);
        GT_Check(t, pa && pa->x == 1 && pa->hp == 30, "datos del componente intactos");
        GT_CheckEqI64(t, GW_Has(alive_a, tAI), 1, "flag sin datos intacto");
        GT_CheckEqI64(t, GW_Has(alive_d, tAI), 0, "sin flag donde no había");
        GWEntity fresh = GW_Spawn();
        GT_Check(t, (fresh & 0xFFFF) == (b & 0xFFFF)
                    && GW_Generation(fresh) > GW_Generation(b),
                 "lista libre reconstruida: la lápida de la ranura 1 sigue ahí");
        GW_Shutdown();
        GW_Init(&cfg);
        GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "ai" });
        GT_CheckEqI64(t, GW_Load(blob, sz - 1), GW_ERR_ARG, "load truncado");
        GT_CheckEqI64(t, GW_Load("no", 2), GW_ERR_ARG, "load no-GWLD1");
        GW_Shutdown();
        GT_CheckEqI64(t, GW_Save(blob, sizeof blob, NULL), GW_ERR_ARG,
                      "save tras shutdown");
        /* 7b. determinismo: dos saves de mundos gemelos = bytes idénticos */
        static uint8_t b1[4096], b2[4096];
        uint32_t s1 = 0, s2 = 0;
        for (int w = 0; w < 2; w++) {
            GW_Init(&cfg);
            GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
            GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "ai" });
            GWEntity x = GW_Spawn(), y = GW_Spawn();
            GW_Attach(x, tPos, &(Pos){ 1, 1, 1 });
            GW_Attach(y, tPos, &(Pos){ 2, 2, 2 });
            GW_Destroy(x); GWEntity z = GW_Spawn();
            GW_Attach(z, tPos, &(Pos){ 3, 3, 3 });
            if (w == 0) GW_Save(b1, sizeof b1, &s1);
            else GW_Save(b2, sizeof b2, &s2);
            GW_Shutdown();
        }
        GT_Check(t, s1 == s2 && memcmp(b1, b2, s1) == 0,
                 "dos saves gemelos byte a byte");
    }

    /* 8. query multi-tipo: intersección determinista */
    {
        GWConfig cfg = { 0, 0 };
        GW_Init(&cfg);
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        int tAI  = GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "ai" });
        GWEntity e[6];
        for (int i = 0; i < 6; i++) { e[i] = GW_Spawn();
            GW_Attach(e[i], tPos, &(Pos){ i, 0, 1 }); }
        GW_Attach(e[1], tAI, NULL);
        GW_Attach(e[3], tAI, NULL);
        GW_Attach(e[5], tAI, NULL);
        GW_Destroy(e[3]);                    /* muerto: fuera de la intersección */
        GWEntity it = GW_Query2First(tPos, tAI);
        GT_Check(t, it == e[1], "intersección primero = e1");
        it = GW_Query2Next(tPos, tAI, it);
        GT_Check(t, it == e[5], "intersección salta e3 (muerto) y va a e5");
        it = GW_Query2Next(tPos, tAI, it);
        GT_CheckEqU64(t, it, 0, "fin de intersección");
        it = GW_Query2First(tPos, -1);
        GT_Check(t, it == e[0], "typeIdB=-1 = query simple");
        GT_CheckEqU64(t, GW_Query2First(tPos, 99), 0, "tipo B malo = vacía");
        int n = 0;
        for (GWEntity q = GW_Query2First(tPos, tAI); q; q = GW_Query2Next(tPos, tAI, q)) n++;
        GT_CheckEqI64(t, n, 2, "recorrido completo cuenta 2");
        GW_Shutdown();
    }

    /* 9. v0.5: query por máscara de N tipos */
    {
        GWConfig cfg = { 0, 0 };
        GW_Init(&cfg);
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        int tAI  = GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "ai" });
        int tVel = GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "vel" });
        GWEntity e[7];
        for (int i = 0; i < 7; i++) { e[i] = GW_Spawn();
            GW_Attach(e[i], tPos, &(Pos){ i, 0, 1 }); }
        GW_Attach(e[1], tAI, NULL);
        GW_Attach(e[2], tAI, NULL);
        GW_Attach(e[2], tVel, NULL);
        GW_Attach(e[4], tVel, NULL);
        GW_Destroy(e[2]);                     /* tenía los tres: ahora fuera  */

        uint32_t mPosAI = (1u << tPos) | (1u << tAI);
        uint32_t m3 = mPosAI | (1u << tVel);
        GT_Check(t, GW_QueryMaskFirst(mPosAI) == e[1], "máscara pos+ai = e1");
        GT_CheckEqU64(t, GW_QueryMaskNext(mPosAI, e[1]), 0, "máscara pos+ai se agota");
        GT_CheckEqU64(t, GW_QueryMaskFirst(m3), 0, "máscara de 3: e2 muerto => vacía");
        GT_Check(t, GW_QueryMaskFirst(1u << tVel) == e[4], "máscara un tipo = e4");

        int n = 0;
        uint32_t idxs[8];
        for (GWEntity q = GW_QueryMaskFirst(1u << tPos); q;
             q = GW_QueryMaskNext(1u << tPos, q))
            idxs[n++] = (uint32_t)(q & 0xFFFF);
        GT_CheckEqI64(t, n, 6, "pos puros (todos viven): 6 entidades");
        int asc = 1;
        for (int i = 1; i < n; i++) if (idxs[i] <= idxs[i-1]) asc = 0;
        GT_Check(t, asc, "orden ascendente de índices");

        GT_CheckEqU64(t, GW_QueryMaskFirst(0), 0, "máscara 0 = vacía");
        GT_CheckEqU64(t, GW_QueryMaskFirst(1u << 31), 0, "bit fuera de rango = vacía");
        GT_CheckEqU64(t, GW_QueryMaskFirst((1u << tPos) | (1u << 31)), 0,
                      "bit válido + bit fuera de rango = vacía");
        GT_CheckEqU64(t, GW_QueryMaskNext(mPosAI, 0), 0, "next con prev 0 = 0");
        GT_Check(t, GW_QueryMaskNext(mPosAI, e[0]) == e[1],
                 "next no valida prev: continúa desde su índice (como Query2)");

        /* equivalencia con Query2 */
        GT_Check(t, GW_QueryMaskFirst(mPosAI) == GW_Query2First(tPos, tAI),
                 "máscara(2 tipos) == Query2");
        GW_Shutdown();
    }

    /* 10. v0.4: jerarquía padre/hijo */
    {
        GWConfig wc = { 64, 4 };
        GT_CheckEqI64(t, GW_Init(&wc), 0, "hier: init");
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos),
                                                  .maxSlots = 64, .name = "pos" });
        GT_CheckEqI64(t, tPos, 0, "hier: tipo pos");
        GWEntity root = GW_Spawn(), h1 = GW_Spawn(), h2 = GW_Spawn(),
                 descendant = GW_Spawn(), suelto = GW_Spawn();
        GT_Check(t, root && h1 && h2 && descendant && suelto, "hier: 5 entidades");
        GT_CheckEqI64(t, GW_SetParent(h1, root), GW_OK, "hier: h1 bajo raiz");
        GT_CheckEqI64(t, GW_SetParent(h2, root), GW_OK, "hier: h2 bajo raiz");
        GT_CheckEqI64(t, GW_SetParent(descendant, h1), GW_OK, "hier: nieto bajo h1");
        GT_Check(t, GW_Parent(descendant) == h1, "hier: parent de nieto = h1");
        GT_CheckEqU64(t, GW_Parent(root), 0, "hier: raiz sin padre");
        /* hijos en orden de índice ascendente */
        GWEntity c = GW_ChildFirst(root);
        GT_Check(t, c == h1, "hier: primer hijo = h1");
        c = GW_ChildNext(root, c);
        GT_Check(t, c == h2, "hier: segundo hijo = h2");
        c = GW_ChildNext(root, c);
        GT_CheckEqU64(t, c, 0, "hier: fin de hijos");
        int nh = 0;
        for (GWEntity q = GW_ChildFirst(root); q; q = GW_ChildNext(root, q)) nh++;
        GT_CheckEqI64(t, nh, 2, "hier: raiz cuenta 2 hijos");
        /* rechazos */
        GT_CheckEqI64(t, GW_SetParent(root, root), GW_ERR_ARG,
                      "hier: padre=sí misma ARG");
        GT_CheckEqI64(t, GW_SetParent(root, descendant), GW_ERR_ARG,
                      "hier: ciclo raiz<-nieto ARG");
        GT_CheckEqI64(t, GW_SetParent(suelto, 0x7FFF0001u), GW_ERR_NOT_FOUND,
                      "hier: padre muerto/inexistente NOT_FOUND");
        /* reparent determinista */
        GT_CheckEqI64(t, GW_SetParent(h2, h1), GW_OK, "hier: reparent h2 bajo h1");
        GT_Check(t, GW_Parent(h2) == h1, "hier: h2 ahora bajo h1");
        nh = 0;
        for (GWEntity q = GW_ChildFirst(root); q; q = GW_ChildNext(root, q)) nh++;
        GT_CheckEqI64(t, nh, 1, "hier: raiz quedó con 1 hijo");
        /* desparentar */
        GT_Check(t, GW_SetParent(suelto, 0) == GW_OK && GW_Parent(suelto) == 0,
                 "hier: desparentar con 0");
        /* cascada: destruir h1 mata nieto y h2 (hijos primero, índice asc);
           raiz y suelto sobreviven */
        GT_CheckEqI64(t, GW_Destroy(h1), GW_OK, "hier: destroy h1 (cascada)");
        GT_CheckEqI64(t, GW_Alive(descendant), 0, "hier: nieto muerto por cascada");
        GT_CheckEqI64(t, GW_Alive(h2), 0, "hier: h2 muerto por cascada");
        GT_Check(t, GW_Alive(root) && GW_Alive(suelto), "hier: raiz y suelto vivos");
        GT_CheckEqU64(t, GW_Stats()->destroyedTotal, 3, "hier: 3 lápidas contables");
        /* handle viejo del nieto no resucita */
        GT_CheckEqI64(t, GW_Alive(descendant), 0, "hier: handle viejo del nieto muerto");
        /* el spawn reusa la lápida con gen nuevo */
        GWEntity re = GW_Spawn();
        /* lápidas apiladas en orden de cascada (h2, nieto, h1): LIFO reusa h1 */
        GT_Check(t, (re & 0xFFFF) == (h1 & 0xFFFF) && GW_Generation(re) ==
                 GW_Generation(h1) + 2,
                 "hier: reuso LIFO de h1 (lápida y reuso suben gen)");
        /* serialización GWLD2 preserva padres */
        GWEntity h3 = GW_Spawn();
        GT_CheckEqI64(t, GW_SetParent(h3, root), GW_OK, "hier: h3 bajo raiz");
        static uint8_t blob[8192];
        uint32_t sz = 0;
        GT_CheckEqI64(t, GW_Save(blob, sizeof blob, &sz), GW_OK, "hier: save GWLD2");
        GT_Golden(t, "../../test/gworld/golden/gwld2_jerarquia_v1.bin", blob, sz);
        GW_Shutdown();
        GT_CheckEqI64(t, GW_Init(&wc), 0, "hier: re-init");
        GT_CheckEqI64(t, GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos),
                                                        .maxSlots = 64, .name = "pos" }),
                      0, "hier: tipo pos tras re-init");
        GT_CheckEqI64(t, GW_Load(blob, sz), GW_OK, "hier: load GWLD2");
        GT_Check(t, GW_Parent(h3) == root, "hier: padres preservados por GWLD2");
        GT_Check(t, GW_Alive(root) && GW_Alive(h3) && GW_Alive(re),
                 "hier: vivos tras load");
        GW_Shutdown();
    }

    /* 11. REGRESIÓN del bug cazado por la sonda G1 (ASan): con un tipo de
     * maxSlots < maxEntities, las queries y Destroy NO deben tocar used[]
     * fuera de su buffer (lectura/escritura fuera de rango). */
    {
        GWConfig cfg = { .maxEntities = 256, .maxTypes = 2 };
        GT_CheckEqI64(t, GW_Init(&cfg), 0, "init techo chico");
        int tPocos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos),
                                                    .maxSlots = 8,
                                                    .name = "pocos" });
        int tMuchos = GW_RegisterType(&(GWCompType){ .slotSize = 0,
                                                     .name = "flag" });
        GT_Check(t, tPocos == 0 && tMuchos == 1, "tipos registrados");
        GWEntity outside = 0;
        for (int i = 0; i < 64; i++) {
            GWEntity e = GW_Spawn();
            if (i < 8) {
                Pos p = { 0 };
                GT_CheckEqI64(t, GW_Attach(e, tPocos, &p), GW_OK, "attach en techo");
            } else if (i == 8) {
                GT_CheckEqI64(t, GW_Attach(e, tPocos, NULL), GW_ERR_FULL,
                              "attach fuera de techo rechazado");
            }
            GT_CheckEqI64(t, GW_Attach(e, tMuchos, NULL), GW_OK, "attach flag");
            if ((e & 0xFFFF) >= 8) outside = e;
        }
        /* las queries deben recorrer SOLO hasta el techo del tipo */
        int n1 = 0, n2 = 0, nM = 0;
        for (GWEntity e = GW_QueryFirst(tPocos); e; e = GW_QueryNext(tPocos, e))
            n1++;
        for (GWEntity e = GW_QueryFirst(tMuchos); e; e = GW_QueryNext(tMuchos, e))
            n2++;
        for (GWEntity e = GW_QueryMaskFirst(3u); e; e = GW_QueryMaskNext(3u, e))
            nM++;
        GT_CheckEqI64(t, n1, 8, "query tipo con techo: solo 8");
        GT_CheckEqI64(t, n2, 64, "query tipo sin techo: 64");
        GT_CheckEqI64(t, nM, 8, "query máscara: intersección 8");
        GT_Check(t, GW_Query2First(tPocos, tMuchos) != 0, "query2 con techo anda");
        GT_CheckEqI64(t, GW_Destroy(outside), GW_OK, "destroy de entidad fuera de techo");
        GW_Shutdown();
    }

    /* 12. NUEVO F0: golden byte a byte de un Save GWLD1 en disco */
    {
        static uint8_t blob[4096];
        uint32_t sz = 0;
        GWConfig cfg = { 16, 0 };
        GW_Init(&cfg);
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        int tAI  = GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "ai" });
        GWEntity a = GW_Spawn(), b = GW_Spawn(), c = GW_Spawn();
        GW_Attach(a, tPos, &(Pos){ 7, 8, 90 });
        GW_Attach(b, tAI, NULL);
        GW_Destroy(c);
        GW_Save(blob, sizeof blob, &sz);
        GT_Golden(t, "../../test/gworld/golden/gwld1_scene_v1.bin", blob, sz);
        /* segundo save: mismo mundo => mismos bytes (determinismo en vivo) */
        static uint8_t blob2[4096];
        uint32_t sz2 = 0;
        GW_Save(blob2, sizeof blob2, &sz2);
        GT_Check(t, sz == sz2 && memcmp(blob, blob2, sz) == 0,
                 "dos saves del mismo mundo byte a byte");
        GW_Shutdown();
    }

    /* 13. presupuesto: ciclo spawn/destroy/attach/detach y query llena */
    {
        /* ciclo completo ×100 sobre mundo de 256 */
        GWConfig cfg = { 256, 2 };
        GW_Init(&cfg);
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        double t0 = GT_NowMs();
        for (int i = 0; i < 100; i++) {
            GWEntity e = GW_Spawn();
            GW_Attach(e, tPos, &(Pos){ i, i, 1 });
            GW_Detach(e, tPos);
            GW_Destroy(e);
        }
        double ciclo = (GT_NowMs() - t0) / 100.0;
        GW_Shutdown();

        /* query de tipo sobre el mundo LLENO por defecto (4096) */
        GWConfig full = { 0, 0 };
        GW_Init(&full);
        int tQ = GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "q" });
        for (;;) { GWEntity e = GW_Spawn(); if (!e) break; GW_Attach(e, tQ, NULL); }
        t0 = GT_NowMs();
        int rec = 0;
        for (int r = 0; r < 10; r++)
            for (GWEntity e = GW_QueryFirst(tQ); e; e = GW_QueryNext(tQ, e))
                rec++;
        double query = (GT_NowMs() - t0) / 10.0;
        GW_Shutdown();

        GT_Budget(t, "ciclo spawn+attach+detach+destroy", ciclo, 0.05);
        printf("presupuesto: ciclo spawn+attach+detach+destroy = %.5f ms (<= 0.05)\n",
               ciclo);
        GT_Budget(t, "query tipo 4096 entidades", query, 0.50);
        printf("presupuesto: query tipo 4096 entidades = %.5f ms (<= 0.50; rec=%d)\n",
               query, rec);
    }

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
