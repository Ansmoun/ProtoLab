/* rld_core — núcleo C99 del debug draw. Ver rld.h. */
#include "rld.h"

#include <string.h>

#ifndef RLD_DISABLED

static const unsigned long PALETTE[16] = {
    0xFFFFFF, 0xE23B3B, 0x3BE25F, 0x3B6BE2,
    0xE2D53B, 0xC13BE2, 0x3BC9E2, 0xE28C3B,
    0x000000, 0x808080, 0xC0C0C0, 0x404040,
    0xFF8080, 0x80FF9F, 0x80A8FF, 0xFF8CC6
};

typedef struct {
    RLD_Prim p;
    int total_life; /* vida total declarada, para el alpha Q8 */
} RLD_Item;

static struct {
    RLD_Item items[RLD_MAX_PRIMS];
    int n;
    int added, dropped;
    int by_type[RLD_TYPE_COUNT];
} S;

void RLD_Init(void)
{
    memset(&S, 0, sizeof S);
}

/* alpha Q8 determinista: vida restante / vida total, piso entero */
static unsigned char alpha_of(int life, int total)
{
    if (total <= 0) return 255;
    unsigned a = (unsigned)life * 255u / (unsigned)total;
    return (unsigned char)(a > 255u ? 255u : a);
}

static bool emit(int type, int color, int persist, float a0, float a1, float a2,
                 float b0, float b1, float b2)
{
    if (color < 0 || color > 15) return false;
    if (persist < 0) return false;
    if (S.n == RLD_MAX_PRIMS) {
        S.dropped++;
        return false;
    }
    RLD_Item* it = &S.items[S.n++];
    memset(it, 0, sizeof *it);
    it->p.type = (unsigned char)type;
    it->p.color = (unsigned char)color;
    it->p.alpha_q8 = 255;
    it->p.a[0] = a0; it->p.a[1] = a1; it->p.a[2] = a2;
    it->p.b[0] = b0; it->p.b[1] = b1; it->p.b[2] = b2;
    it->p.life = persist;
    it->total_life = persist;
    S.added++;
    S.by_type[type]++;
    return true;
}

void RLD_BeginFrame(void)
{
    /* decae y purga preservando el ORDEN de emisión (estable, sin swaps) */
    int w = 0;
    for (int i = 0; i < S.n; i++) {
        RLD_Item* it = &S.items[i];
        if (it->p.life > 0) it->p.life--;
        if (it->p.life == 0 && it->total_life == 0) continue; /* efímera */
        if (it->p.life <= 0) continue;                        /* caducada */
        it->p.alpha_q8 = alpha_of(it->p.life, it->total_life);
        S.items[w++] = *it;
    }
    /* los contadores by_type describen las VIVAS: se reconstruyen */
    memset(S.by_type, 0, sizeof S.by_type);
    for (int i = 0; i < w; i++) S.by_type[S.items[i].p.type]++;
    S.n = w;
}

bool RLD_Line2(float x0, float y0, float x1, float y1, int color, int persist)
{
    return emit(RLD_LINE2, color, persist, x0, y0, 0.0f, x1, y1, 0.0f);
}

bool RLD_Circle2(float cx, float cy, float r, int color, int persist)
{
    if (r < 0.0f) return false;
    return emit(RLD_CIRCLE2, color, persist, cx, cy, 0.0f, r, 0.0f, 0.0f);
}

bool RLD_Box2(float x0, float y0, float x1, float y1, int color, int persist)
{
    return emit(RLD_BOX2, color, persist, x0, y0, 0.0f, x1, y1, 0.0f);
}

bool RLD_Line3(const float p0[3], const float p1[3], int color, int persist)
{
    if (!p0 || !p1) return false;
    return emit(RLD_LINE3, color, persist, p0[0], p0[1], p0[2], p1[0], p1[1], p1[2]);
}

bool RLD_Box3(const float mn[3], const float mx[3], int color, int persist)
{
    if (!mn || !mx) return false;
    return emit(RLD_BOX3, color, persist, mn[0], mn[1], mn[2], mx[0], mx[1], mx[2]);
}

int RLD_Count(void) { return S.n; }

bool RLD_Get(int index, RLD_Prim* out)
{
    if (index < 0 || index >= S.n || !out) return false;
    *out = S.items[index].p;
    return true;
}

int RLD_Added(void) { return S.added; }
int RLD_Dropped(void) { return S.dropped; }

int RLD_ByType(int type)
{
    if (type < 0 || type >= RLD_TYPE_COUNT) return -1;
    return S.by_type[type];
}

int RLD_ColorRGB(int color_index)
{
    if (color_index < 0 || color_index > 15) return -1;
    return (int)PALETTE[color_index];
}

#endif /* RLD_DISABLED */
