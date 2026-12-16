/* gworld — oráculo: lápidas generacionales, componentes, queries, límites */
#include "gworld.h"

#include <stdio.h>
#include <string.h>

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (línea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

typedef struct { int x, y, hp; } Pos;
typedef struct { int tier; } IA;

int main(void)
{
    printf("== gworld oráculo ==\n");

    /* 1. spawn/destroy/alive + generaciones (lápida: el viejo no resucita) */
    {
        GWConfig cfg = { 0, 0 };
        CHECK(GW_Init(&cfg) == 0, "init");
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos),
                                                  .name = "pos" });
        CHECK(tPos == 0, "tipo pos = 0");
        GWEntity e = GW_Spawn();
        CHECK(e != 0, "spawn");
        CHECK(GW_Alive(e) == 1, "vivo");
        CHECK(GW_Generation(e) == 1, "primera generación = 1");
        uint32_t idx = e & 0xFFFF;
        CHECK(GW_Destroy(e) == GW_OK, "destroy");
        CHECK(GW_Alive(e) == GW_ALIVE_NO, "viejo muerto");
        GWEntity e2 = GW_Spawn();
        CHECK((e2 & 0xFFFF) == idx, "reuso la ranura");
        CHECK(GW_Generation(e2) == 3, "gen subió dos veces (spawn+lápida)");
        CHECK(GW_Alive(e) == 0, "el handle viejo NO resucita");
        CHECK(GW_Destroy(e) == GW_ERR_NOT_FOUND, "destroy de muerto");
        CHECK(GW_Stats()->live == 1 && GW_Stats()->spawnedTotal == 2
              && GW_Stats()->destroyedTotal == 1, "stats");
        GW_Shutdown();
    }

    /* 2. componentes: attach/get/detach con datos; detach de muerto */
    {
        GWConfig cfg = { 0, 0 };
        GW_Init(&cfg);
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        int tIA  = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(IA),  .name = "ia" });
        GWEntity e = GW_Spawn();
        Pos p = { 3, 4, 100 };
        CHECK(GW_Attach(e, tPos, &p) == GW_OK, "attach");
        CHECK(GW_Attach(e, tPos, &p) == GW_ERR_ARG, "doble attach = ARG");
        Pos *q = (Pos *)GW_Get(e, tPos);
        CHECK(q && q->x == 3 && q->hp == 100, "get con datos");
        q->hp = 42;
        CHECK(((Pos *)GW_Get(e, tPos))->hp == 42, "mutación in situ");
        CHECK(GW_Has(e, tIA) == 0, "sin IA");
        CHECK(GW_Attach(e, tIA, &(IA){ 2 }) == GW_OK, "attach IA");
        CHECK(GW_Detach(e, tIA) == GW_OK, "detach IA");
        CHECK(GW_Get(e, tIA) == NULL, "get tras detach = NULL");
        GW_Destroy(e);
        CHECK(GW_Get(e, tPos) == NULL, "get de muerto = NULL");
        GWEntity e2 = GW_Spawn();      /* misma ranura, nueva gen */
        CHECK(GW_Has(e2, tPos) == 0, "componentes limpiados en la lápida");
        GW_Shutdown();
    }

    /* 3. queries por tipo en orden de índice (determinista) */
    {
        GWConfig cfg = { 0, 0 };
        GW_Init(&cfg);
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        int tIA  = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(IA),  .name = "ia" });
        GWEntity a = GW_Spawn(), b = GW_Spawn(), c = GW_Spawn();
        GW_Attach(a, tPos, &(Pos){ 1, 0, 0 });
        GW_Attach(c, tPos, &(Pos){ 2, 0, 0 });
        GW_Attach(b, tIA,  &(IA){ 1 });
        GWEntity it = GW_QueryFirst(tPos);
        CHECK(it == a, "query primero = a");
        it = GW_QueryNext(tPos, it);
        CHECK(it == c, "query salta a b (sin pos)");
        it = GW_QueryNext(tPos, it);
        CHECK(it == 0, "fin de query");
        GW_Destroy(b);               /* matar durante la vida no rompe la query de pos */
        it = GW_QueryFirst(tIA);
        CHECK(it == 0, "query tipo de muerto = vacía");
        CHECK(GW_EntityAt(0) == a && GW_EntityAt(1) == 0, "entityAt filtra muertos");
        (void)c;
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
        CHECK(memcmp(ca, cb, sizeof ca) == 0, "mundos gemelos idénticos (memcmp)");
    }

    /* 5. límites y errores */
    {
        GWConfig cfg = { 4, 2 };
        GW_Init(&cfg);
        CHECK(GW_RegisterType(NULL) == GW_ERR_ARG, "tipo nulo");
        int tA = GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "flag" });
        int tB = GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "flag2" });
        CHECK(tA == 0 && tB == 1, "dos tipos");
        CHECK(GW_RegisterType(&(GWCompType){ .slotSize = 0 }) == GW_ERR_FULL,
              "tercer tipo = FULL (maxTypes=2)");
        GWEntity e[5];
        int i = 0;
        for (; i < 4; i++) { e[i] = GW_Spawn(); CHECK(e[i] != 0, "spawn i"); }
        CHECK(GW_Spawn() == 0, "quinto = mundo lleno");
        CHECK(GW_Attach(e[0], tA, NULL) == GW_OK, "flag sin datos: attach NULL ok");
        CHECK(GW_Get(e[0], tA) != NULL, "flag: get no NULL");
        CHECK(GW_Attach(0, tA, NULL) == GW_ERR_NOT_FOUND, "attach handle 0");
        CHECK(GW_Attach(e[0], 7, NULL) == GW_ERR_ARG, "attach tipo malo");
        CHECK(GW_Has(e[0], 7) == GW_ERR_ARG, "has tipo malo");
        CHECK(GW_EntityAt(999) == 0, "entityAt fuera de rango");
        CHECK(GW_QueryFirst(5) == 0, "query tipo malo = 0");
        GW_Shutdown();
        CHECK(GW_Spawn() == 0, "spawn tras shutdown = 0");
        CHECK(GW_Stats() == NULL, "stats tras shutdown = NULL");
    }

    /* 6. defectos: 4096 entidades, 16 tipos */
    {
        GWConfig cfg = { 0, 0 };
        GW_Init(&cfg);
        int last = -1;
        for (int i = 0; i < 16; i++)
            last = GW_RegisterType(&(GWCompType){ .slotSize = 0 });
        CHECK(last == 15, "16 tipos por defecto");
        CHECK(GW_RegisterType(&(GWCompType){ .slotSize = 0 }) == GW_ERR_FULL,
              "17º tipo = FULL");
        int n = 0;
        GWEntity e = 0;
        for (;;) { GWEntity x = GW_Spawn(); if (!x) break; e = x; n++; }
        CHECK(n == 4096, "4096 entidades por defecto");
        CHECK(GW_Stats()->live == 4096, "live=4096");
        (void)e;
        GW_Shutdown();
    }

    /* 7. serialización GWLD1: salva/carga roundtrip + handles intactos */
    {
        static uint8_t blob[1 << 20];
        uint32_t sz = 0;
        GWConfig cfg = { 16, 0 };
        GW_Init(&cfg);
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        int tIA  = GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "ia" });
        GWEntity a = GW_Spawn(), b = GW_Spawn(), c = GW_Spawn();
        GW_Attach(a, tPos, &(Pos){ 1, 2, 30 });
        GW_Attach(c, tPos, &(Pos){ 5, 6, 70 });
        GW_Attach(a, tIA, NULL);
        GW_Destroy(b);                       /* lápida en ranura 1 */
        GW_Destroy(c);                       /* lápida en ranura 2 */
        GWEntity d = GW_Spawn();            /* reuso LIFO: ranura 2 */
        GW_Attach(d, tPos, &(Pos){ 9, 9, 90 });
        (void)c;
        CHECK(GW_Save(blob, sizeof blob, &sz) == GW_OK, "save");
        GWEntity vivo_a = a, vivo_c = c, vivo_d = d;
        (void)vivo_c;
        GW_Shutdown();
        /* mundo recién iniciado con los mismos parámetros */
        GW_Init(&cfg);
        GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "ia" });
        CHECK(GW_Load(blob, sz) == GW_OK, "load");
        CHECK(GW_Stats()->live == 2, "load: 2 vivas");
        CHECK(GW_Alive(vivo_a) == 1 && GW_Alive(vivo_d) == 1,
              "handles intactos tras roundtrip");
        CHECK(GW_Alive(b) == 0, "el muerto sigue muerto tras load");
        Pos *pa = (Pos *)GW_Get(vivo_a, tPos);
        CHECK(pa && pa->x == 1 && pa->hp == 30, "datos del componente intactos");
        CHECK(GW_Has(vivo_a, tIA) == 1, "flag sin datos intacto");
        CHECK(GW_Has(vivo_d, tIA) == 0, "sin flag donde no había");
        GWEntity nuevo = GW_Spawn();
        CHECK((nuevo & 0xFFFF) == (b & 0xFFFF) && GW_Generation(nuevo) > GW_Generation(b),
              "lista libre reconstruida: la lápida de la ranura 1 sigue ahí");
        GW_Shutdown();
        GW_Init(&cfg);
        GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "ia" });
        CHECK(GW_Load(blob, sz - 1) == GW_ERR_ARG, "load truncado");
        CHECK(GW_Load("no", 2) == GW_ERR_ARG, "load no-GWLD1");
        GW_Shutdown();
        CHECK(GW_Save(blob, sizeof blob, NULL) == GW_ERR_ARG, "save tras shutdown");
        /* 8. determinismo: dos saves de mundos gemelos = bytes idénticos */
        static uint8_t b1[4096], b2[4096];
        uint32_t s1 = 0, s2 = 0;
        for (int w = 0; w < 2; w++) {
            GW_Init(&cfg);
            GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
            GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "ia" });
            GWEntity x = GW_Spawn(), y = GW_Spawn();
            GW_Attach(x, tPos, &(Pos){ 1, 1, 1 });
            GW_Attach(y, tPos, &(Pos){ 2, 2, 2 });
            GW_Destroy(x); GWEntity z = GW_Spawn();
            GW_Attach(z, tPos, &(Pos){ 3, 3, 3 });
            if (w == 0) GW_Save(b1, sizeof b1, &s1);
            else GW_Save(b2, sizeof b2, &s2);
            GW_Shutdown();
        }
        CHECK(s1 == s2 && memcmp(b1, b2, s1) == 0, "dos saves gemelos byte a byte");
    }

    /* 9. query multi-tipo: intersección determinista */
    {
        GWConfig cfg = { 0, 0 };
        GW_Init(&cfg);
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        int tIA  = GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "ia" });
        GWEntity e[6];
        for (int i = 0; i < 6; i++) { e[i] = GW_Spawn();
            GW_Attach(e[i], tPos, &(Pos){ i, 0, 1 }); }
        GW_Attach(e[1], tIA, NULL);
        GW_Attach(e[3], tIA, NULL);
        GW_Attach(e[5], tIA, NULL);
        GW_Destroy(e[3]);                    /* muerto: fuera de la intersección */
        GWEntity it = GW_Query2First(tPos, tIA);
        CHECK(it == e[1], "intersección primero = e1");
        it = GW_Query2Next(tPos, tIA, it);
        CHECK(it == e[5], "intersección salta e3 (muerto) y va a e5");
        it = GW_Query2Next(tPos, tIA, it);
        CHECK(it == 0, "fin de intersección");
        it = GW_Query2First(tPos, -1);
        CHECK(it == e[0], "typeIdB=-1 = query simple");
        it = GW_Query2First(tPos, 99);
        CHECK(it == 0, "tipo B malo = vacía");
        int n = 0;
        for (GWEntity q = GW_Query2First(tPos, tIA); q; q = GW_Query2Next(tPos, tIA, q)) n++;
        CHECK(n == 2, "recorrido completo cuenta 2");
        GW_Shutdown();
    }

    /* 9b. v0.5: query por máscara de N tipos */
    {
        printf("-- query máscara v0.5 --\n");
        GWConfig cfg = { 0, 0 };
        GW_Init(&cfg);
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
        int tIA  = GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "ia" });
        int tVel = GW_RegisterType(&(GWCompType){ .slotSize = 0, .name = "vel" });
        GWEntity e[7];
        for (int i = 0; i < 7; i++) { e[i] = GW_Spawn();
            GW_Attach(e[i], tPos, &(Pos){ i, 0, 1 }); }
        GW_Attach(e[1], tIA, NULL);
        GW_Attach(e[2], tIA, NULL);
        GW_Attach(e[2], tVel, NULL);
        GW_Attach(e[4], tVel, NULL);
        GW_Destroy(e[2]);                     /* tenía los tres: ahora fuera  */

        uint32_t mPosIA = (1u << tPos) | (1u << tIA);
        uint32_t m3 = mPosIA | (1u << tVel);
        CHECK(GW_QueryMaskFirst(mPosIA) == e[1], "máscara pos+ia = e1");
        CHECK(GW_QueryMaskNext(mPosIA, e[1]) == 0, "máscara pos+ia se agota");
        CHECK(GW_QueryMaskFirst(m3) == 0, "máscara de 3: e2 muerto => vacía");
        CHECK(GW_QueryMaskFirst(1u << tVel) == e[4], "máscara un tipo = e4");

        int n = 0;
        uint32_t idxs[8];
        for (GWEntity q = GW_QueryMaskFirst(1u << tPos); q;
             q = GW_QueryMaskNext(1u << tPos, q))
            idxs[n++] = (uint32_t)(q & 0xFFFF);
        CHECK(n == 6, "pos puros (todos viven): 6 entidades");
        int asc = 1;
        for (int i = 1; i < n; i++) if (idxs[i] <= idxs[i-1]) asc = 0;
        CHECK(asc, "orden ascendente de índices");

        CHECK(GW_QueryMaskFirst(0) == 0, "máscara 0 = vacía");
        CHECK(GW_QueryMaskFirst(1u << 31) == 0, "bit fuera de rango = vacía");
        CHECK(GW_QueryMaskFirst((1u << tPos) | (1u << 31)) == 0,
              "bit válido + bit fuera de rango = vacía");
        CHECK(GW_QueryMaskNext(mPosIA, 0) == 0, "next con prev 0 = 0");
        CHECK(GW_QueryMaskNext(mPosIA, e[0]) == e[1],
              "next no valida prev: continúa desde su índice (como Query2)");

        /* equivalencia con Query2 */
        CHECK(GW_QueryMaskFirst(mPosIA) == GW_Query2First(tPos, tIA),
              "máscara(2 tipos) == Query2");
        GW_Shutdown();
    }

    /* --- v0.4: jerarquía padre/hijo --- */
    {
        printf("-- jerarquía v0.4 --\n");
        GWConfig wc = { 64, 4 };
        CHECK(GW_Init(&wc) == 0, "hier: init");
        int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos),
                                                  .maxSlots = 64, .name = "pos" });
        CHECK(tPos == 0, "hier: tipo pos");
        GWEntity raiz = GW_Spawn(), h1 = GW_Spawn(), h2 = GW_Spawn(),
                 nieto = GW_Spawn(), suelto = GW_Spawn();
        CHECK(raiz && h1 && h2 && nieto && suelto, "hier: 5 entidades");
        CHECK(GW_SetParent(h1, raiz) == GW_OK, "hier: h1 bajo raiz");
        CHECK(GW_SetParent(h2, raiz) == GW_OK, "hier: h2 bajo raiz");
        CHECK(GW_SetParent(nieto, h1) == GW_OK, "hier: nieto bajo h1");
        CHECK(GW_Parent(nieto) == h1, "hier: parent de nieto = h1");
        CHECK(GW_Parent(raiz) == 0, "hier: raiz sin padre");
        /* hijos en orden de índice ascendente */
        GWEntity c = GW_ChildFirst(raiz);
        CHECK(c == h1, "hier: primer hijo = h1");
        c = GW_ChildNext(raiz, c);
        CHECK(c == h2, "hier: segundo hijo = h2");
        c = GW_ChildNext(raiz, c);
        CHECK(c == 0, "hier: fin de hijos");
        int nh = 0;
        for (GWEntity q = GW_ChildFirst(raiz); q; q = GW_ChildNext(raiz, q)) nh++;
        CHECK(nh == 2, "hier: raiz cuenta 2 hijos");
        /* rechazos */
        CHECK(GW_SetParent(raiz, raiz) == GW_ERR_ARG, "hier: padre=sí misma ARG");
        CHECK(GW_SetParent(raiz, nieto) == GW_ERR_ARG, "hier: ciclo raiz<-nieto ARG");
        CHECK(GW_SetParent(suelto, 0x7FFF0001u) == GW_ERR_NOT_FOUND,
              "hier: padre muerto/inexistente NOT_FOUND");
        /* reparent determinista */
        CHECK(GW_SetParent(h2, h1) == GW_OK, "hier: reparent h2 bajo h1");
        CHECK(GW_Parent(h2) == h1, "hier: h2 ahora bajo h1");
        nh = 0;
        for (GWEntity q = GW_ChildFirst(raiz); q; q = GW_ChildNext(raiz, q)) nh++;
        CHECK(nh == 1, "hier: raiz quedó con 1 hijo");
        /* desparentar */
        CHECK(GW_SetParent(suelto, 0) == GW_OK && GW_Parent(suelto) == 0,
              "hier: desparentar con 0");
        /* cascada: destruir h1 mata nieto y h2 (hijos primero, índice asc);
           raiz y suelto sobreviven */
        CHECK(GW_Destroy(h1) == GW_OK, "hier: destroy h1 (cascada)");
        CHECK(!GW_Alive(nieto), "hier: nieto muerto por cascada");
        CHECK(!GW_Alive(h2), "hier: h2 muerto por cascada");
        CHECK(GW_Alive(raiz) && GW_Alive(suelto), "hier: raiz y suelto vivos");
        CHECK(GW_Stats()->destroyedTotal == 3, "hier: 3 lápidas contables");
        /* handle viejo del nieto no resucita */
        CHECK(GW_Alive(nieto) == 0, "hier: handle viejo del nieto muerto");
        /* el spawn reusa la lápida con gen nuevo */
        GWEntity re = GW_Spawn();
        /* lápidas apiladas en orden de cascada (h2, nieto, h1): LIFO reusa h1 */
        CHECK((re & 0xFFFF) == (h1 & 0xFFFF) && GW_Generation(re) ==
              GW_Generation(h1) + 2, "hier: reuso LIFO de h1 (lápida y reuso suben gen)");
        /* serialización GWLD2 preserva padres */
        GWEntity h3 = GW_Spawn();
        CHECK(GW_SetParent(h3, raiz) == GW_OK, "hier: h3 bajo raiz");
        static uint8_t blob[8192];
        uint32_t sz = 0;
        CHECK(GW_Save(blob, sizeof blob, &sz) == GW_OK, "hier: save GWLD2");
        GW_Shutdown();
        CHECK(GW_Init(&wc) == 0, "hier: re-init");
        CHECK(GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos),
                                             .maxSlots = 64, .name = "pos" }) == 0,
              "hier: tipo pos tras re-init");
        CHECK(GW_Load(blob, sz) == GW_OK, "hier: load GWLD2");
        CHECK(GW_Parent(h3) == raiz, "hier: padres preservados por GWLD2");
        CHECK(GW_Alive(raiz) && GW_Alive(h3) && GW_Alive(re), "hier: vivos tras load");
        GW_Shutdown();
    }

    /* 13. REGRESIÓN del bug cazado por la sonda G1 (ASan): con un tipo de
     * maxSlots < maxEntities, las queries y Destroy NO deben tocar used[]
     * fuera de su buffer (lectura/escritura fuera de rango). */
    {
        GWConfig cfg = { .maxEntities = 256, .maxTypes = 2 };
        CHECK(GW_Init(&cfg) == 0, "init techo chico");
        int tPocos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos),
                                                    .maxSlots = 8,
                                                    .name = "pocos" });
        int tMuchos = GW_RegisterType(&(GWCompType){ .slotSize = 0,
                                                     .name = "flag" });
        CHECK(tPocos == 0 && tMuchos == 1, "tipos registrados");
        GWEntity fuera = 0;
        for (int i = 0; i < 64; i++) {
            GWEntity e = GW_Spawn();
            if (i < 8) {
                Pos p = { 0 };
                CHECK(GW_Attach(e, tPocos, &p) == GW_OK, "attach en techo");
            } else if (i == 8) {
                CHECK(GW_Attach(e, tPocos, NULL) == GW_ERR_FULL,
                      "attach fuera de techo rechazado");
            }
            CHECK(GW_Attach(e, tMuchos, NULL) == GW_OK, "attach flag");
            if ((e & 0xFFFF) >= 8) fuera = e;
        }
        /* las queries deben recorrer SOLO hasta el techo del tipo */
        int n1 = 0, n2 = 0, nM = 0;
        for (GWEntity e = GW_QueryFirst(tPocos); e; e = GW_QueryNext(tPocos, e))
            n1++;
        for (GWEntity e = GW_QueryFirst(tMuchos); e; e = GW_QueryNext(tMuchos, e))
            n2++;
        for (GWEntity e = GW_QueryMaskFirst(3u); e; e = GW_QueryMaskNext(3u, e))
            nM++;
        CHECK(n1 == 8, "query tipo con techo: solo 8");
        CHECK(n2 == 64, "query tipo sin techo: 64");
        CHECK(nM == 8, "query máscara: intersección 8");
        CHECK(GW_Query2First(tPocos, tMuchos) != 0, "query2 con techo anda");
        CHECK(GW_Destroy(fuera) == GW_OK, "destroy de entidad fuera de techo");
        GW_Shutdown();
    }

    printf("== %d/%d checks %s ==\n", g_checks - g_fail, g_checks,
           g_fail ? "FALLOS" : "ok");
    return g_fail ? 1 : 0;
}
