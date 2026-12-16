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

    printf("DEMO_OK\n");
    GW_Shutdown();
    return 0;
}
