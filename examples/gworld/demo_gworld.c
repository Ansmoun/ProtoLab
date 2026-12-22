/* gworld — demo headless multi-fase: un día de vida de una colonia.
 * Determinista. Sin raylib. */
#include "gworld.h"

#include <stdio.h>
#include <string.h>

typedef struct { int x, y, hp; } Pos;
typedef struct { int  tier; }  IA;

typedef struct {
    int     pasos;
    char    ultimo[48];
} Mundo;

static Mundo g_m;

static void mover(GWEntity e, Pos *p)
{
    p->x += (g_m.pasos % 3) ? 1 : -1;
    (void)e;
}

int main(void)
{
    memset(&g_m, 0, sizeof g_m);
    GWConfig cfg = { 0, 0 };
    if (GW_Init(&cfg) != 0) return 1;
    int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });
    int tIA  = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(IA),  .name = "ia" });

    printf("FASE 1: fundar la colonia — 8 entidades con pos + 4 con IA\n");
    GWEntity enjambre[8];
    for (int i = 0; i < 8; i++) {
        enjambre[i] = GW_Spawn();
        GW_Attach(enjambre[i], tPos, &(Pos){ .x = i, .y = i * 2, .hp = 100 - i * 5 });
        if (i < 4) GW_Attach(enjambre[i], tIA, &(IA){ .tier = i % 3 });
    }
    printf("live=%u  spawned=%llu\n", GW_Stats()->live,
           (unsigned long long)GW_Stats()->spawnedTotal);

    printf("FASE 2: 3 frames de tick (fase think sobre la query de IA, "
           "fase move sobre pos)\n");
    for (int f = 1; f <= 3; f++) {
        g_m.pasos = f;
        int piensan = 0;
        for (GWEntity e = GW_QueryFirst(tIA); e; e = GW_QueryNext(tIA, e)) piensan++;
        for (GWEntity e = GW_QueryFirst(tPos); e; e = GW_QueryNext(tPos, e))
            mover(e, (Pos *)GW_Get(e, tPos));
        printf("frame %d: piensan=%d  pos[0]=(%d,%d) hp=%d\n", f, piensan,
               ((Pos *)GW_Get(enjambre[0], tPos))->x,
               ((Pos *)GW_Get(enjambre[0], tPos))->y,
               ((Pos *)GW_Get(enjambre[0], tPos))->hp);
    }

    printf("FASE 3: una plaga — mueren los tier 0; el handle viejo no resucita\n");
    for (int i = 0; i < 4; i++) {
        if (((IA *)GW_Get(enjambre[i], tIA))->tier == 0) {
            GWEntity viejo = enjambre[i];
            GW_Destroy(viejo);
            printf("muere idx=%u  viejo vivo=%d\n", viejo & 0xFFFF, GW_Alive(viejo));
        }
    }
    GWEntity nacido = GW_Spawn();
    printf("recién nacido reusa ranura %u con gen %u (padre muerto tenía gen %u)\n",
           nacido & 0xFFFF, GW_Generation(nacido), GW_Generation(enjambre[0]));
    printf("live=%u  destroyed=%llu\n", GW_Stats()->live,
           (unsigned long long)GW_Stats()->destroyedTotal);

    printf("FASE 4: determinismo — dos mundos gemelos, memcmp\n");
    GW_Shutdown();
    {
        static char ca[2048], cb[2048];
        memset(ca, 0, sizeof ca); memset(cb, 0, sizeof cb);
        for (int w = 0; w < 2; w++) {
            char *dst = w ? cb : ca;
            size_t off = 0;
            GWConfig c2 = { 16, 0 };
            if (GW_Init(&c2) != 0) { printf("DEMO_ERROR init\n"); return 1; }
            int tp = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "p" });
            GWEntity es[6];
            for (int i = 0; i < 6; i++) {
                es[i] = GW_Spawn();
                GW_Attach(es[i], tp, &(Pos){ i, 0, 10 });
            }
            GW_Destroy(es[2]); GW_Destroy(es[4]);
            GWEntity r = GW_Spawn();
            GW_Attach(r, tp, &(Pos){ 77, 0, 1 });
            for (GWEntity e = GW_QueryFirst(tp); e; e = GW_QueryNext(tp, e)) {
                Pos *p = (Pos *)GW_Get(e, tp);
                off += (size_t)snprintf(dst + off, 48, "%u:%d,%d,%d\n",
                                        GW_Generation(e), p->x, p->y, p->hp);
            }
            GW_Shutdown();
        }
        int ig = memcmp(ca, cb, sizeof ca) == 0;
        printf("mundos gemelos: %s\n", ig ? "IDÉNTICOS (memcmp)" : "DIVERGENTES");
        if (!ig) { printf("A=|%s|\nB=|%s|\n", ca, cb); return 1; }
    }

    printf("FASE 5: salvar y cargar la colonia (GWLD2, con jerarquía)\n");
    {
        static unsigned char blob[8192];
        uint32_t sz = 0;
        GWConfig c5 = { 0, 0 };
        if (GW_Init(&c5) != 0) return 1;
        int tp = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos),
                                                .maxSlots = 64, .name = "pos" });
        GWEntity x = GW_Spawn(), y = GW_Spawn(), z = GW_Spawn();
        GW_Attach(x, tp, &(Pos){ 11, 22, 100 });
        GW_Attach(y, tp, &(Pos){ 33, 44, 80 });
        GW_Attach(z, tp, &(Pos){ 55, 66, 60 });
        GW_Destroy(y);                          /* lápida preservada */
        if (GW_Save(blob, sizeof blob, &sz) != GW_OK) { printf("DEMO_ERROR save\n"); return 1; }
        printf("escena salvada: %u bytes (GWLD2)\n", sz);
        printf("handle x antes: idx=%u gen=%u vivo=%d\n",
               x & 0xFFFF, GW_Generation(x), GW_Alive(x));
        GW_Shutdown();
        GWConfig c6 = { 0, 0 };
        if (GW_Init(&c6) != 0) return 1;
        GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos),
                                       .maxSlots = 64, .name = "pos" });
        if (GW_Load(blob, sz) != GW_OK) { printf("DEMO_ERROR load\n"); return 1; }
        printf("handle x después: vivo=%d  live=%u\n", GW_Alive(x), GW_Stats()->live);
        Pos *px = (Pos *)GW_Get(x, tp);
        printf("pos de x tras load: (%d,%d) hp=%d\n", px->x, px->y, px->hp);
        GWEntity n = GW_Spawn();
        printf("spawn tras load: ranura %u (lápida de y preservada, gen %u)\n",
               n & 0xFFFF, GW_Generation(n));
    }

    printf("FASE 6: jerarquía — un carro, dos ruedas; la plaga tumba el carro\n");
    {
        GW_Shutdown();                          /* FASE 5 dejó el mundo cargado */
        GWConfig c7 = { 0, 0 };
        if (GW_Init(&c7) != 0) return 1;
        int tp = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos),
                                                .maxSlots = 64, .name = "pos" });
        GWEntity carro = GW_Spawn(), rueda1 = GW_Spawn(), rueda2 = GW_Spawn();
        GW_SetParent(rueda1, carro);
        GW_SetParent(rueda2, carro);
        printf("carro con 2 ruedas; parent de rueda2 = idx %u\n",
               GW_Parent(rueda2) & 0xFFFF);
        int nhijos = 0;
        for (GWEntity q = GW_ChildFirst(carro); q; q = GW_ChildNext(carro, q))
            nhijos++;
        printf("hijos contados: %d (orden de índice)\n", nhijos);
        GW_Destroy(carro);                      /* cascada: ruedas primero */
        printf("tras tumbar el carro: carro vivo=%d rueda1=%d rueda2=%d "
               "lápidas=%llu\n", GW_Alive(carro), GW_Alive(rueda1),
               GW_Alive(rueda2), (unsigned long long)GW_Stats()->destroyedTotal);
        GWEntity recio = GW_Spawn();
        printf("spawn tras cascada: ranura %u gen %u (LIFO: última lápida = carro)\n",
               recio & 0xFFFF, GW_Generation(recio));
        GW_Shutdown();
    }

    printf("DEMO_OK\n");
    GW_Shutdown();
    return 0;
}
