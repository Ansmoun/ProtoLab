/* gsb_core.c — núcleo de gsprite (R1): lotes ordenados por estado.
 * Puro, determinista, sin malloc en el camino caliente, sin reloj.
 * Orden estable por counting sort: clave = layer*GSB_MAX_TEXTURES+tex,
 * desempate = orden de inserción (la secuencia se recorre en orden). */
#include "gsb.h"

#include <string.h>

#ifndef GSB_DISABLED

void GSB_Init(GSB_Batcher *b)
{
    if (!b) return;
    memset(b, 0, sizeof *b);
    b->max = GSB_MAX_SPRITES;
}

void GSB_Begin(GSB_Batcher *b)
{
    if (!b) return;
    b->n = 0;
    b->nb = 0;
    b->sorted = 0;
}

int GSB_Add(GSB_Batcher *b, const GSB_Sprite *s)
{
    if (!b || !s || b->n >= b->max) return -1;
    GSB_Sprite *d = &b->spr[b->n];
    *d = *s;
    if (d->layer >= GSB_MAX_LAYERS) d->layer = GSB_MAX_LAYERS - 1;
    if (d->tex >= GSB_MAX_TEXTURES) d->tex = GSB_MAX_TEXTURES - 1;
    b->seq[b->n] = (uint16_t)b->n;
    return b->n++;
}

/* counting sort estable por clave (layer, tex): O(n + claves) */
static void gsb_sort(GSB_Batcher *b)
{
    enum { KEYS = GSB_MAX_LAYERS * GSB_MAX_TEXTURES };
    static uint16_t count[KEYS];           /* estático: sin malloc */
    static GSB_Sprite tmpS[GSB_MAX_SPRITES];
    static uint16_t tmpQ[GSB_MAX_SPRITES];

    memset(count, 0, sizeof count);
    for (int i = 0; i < b->n; i++)
        count[b->spr[i].layer * GSB_MAX_TEXTURES + b->spr[i].tex]++;
    int acc = 0;
    for (int k = 0; k < KEYS; k++) {
        int c = count[k];
        count[k] = (uint16_t)acc;
        acc += c;
    }
    for (int i = 0; i < b->n; i++) {              /* i asc = estable */
        int k = b->spr[i].layer * GSB_MAX_TEXTURES + b->spr[i].tex;
        int dst = count[k]++;
        tmpS[dst] = b->spr[i];
        tmpQ[dst] = b->seq[i];
    }
    /* una sola pasada de vuelta: los ordenados quedan al frente */
    memcpy(b->spr, tmpS, (size_t)b->n * sizeof(GSB_Sprite));
    memcpy(b->seq, tmpQ, (size_t)b->n * sizeof(uint16_t));
    b->sorted = b->n;
}

void GSB_End(GSB_Batcher *b)
{
    if (!b || b->nb) return;                    /* idempotente por frame */
    gsb_sort(b);
    /* lotes = runs contiguos de (layer, tex) */
    int i = 0;
    while (i < b->n) {
        int j = i + 1;
        while (j < b->n && b->spr[j].layer == b->spr[i].layer &&
               b->spr[j].tex == b->spr[i].tex)
            j++;
        if (b->nb < GSB_MAX_LAYERS * GSB_MAX_TEXTURES) {
            GSB_Batch *bt = &b->batches[b->nb++];
            bt->layer = b->spr[i].layer;
            bt->tex   = b->spr[i].tex;
            bt->first = (uint16_t)i;
            bt->count = (uint16_t)(j - i);
        }
        i = j;
    }
}

int GSB_BatchCount(const GSB_Batcher *b)
{
    return b ? b->nb : 0;
}

const GSB_Batch *GSB_BatchAt(const GSB_Batcher *b, int i)
{
    if (!b || i < 0 || i >= b->nb) return NULL;
    return &b->batches[i];
}

const GSB_Sprite *GSB_SpriteAt(const GSB_Batcher *b, int orderedIdx)
{
    if (!b || orderedIdx < 0 || orderedIdx >= b->n) return NULL;
    return &b->spr[orderedIdx];
}

#else /* GSB_DISABLED: stubs vacíos */

void GSB_Init(GSB_Batcher *b) { (void)b; }
void GSB_Begin(GSB_Batcher *b) { (void)b; }
int  GSB_Add(GSB_Batcher *b, const GSB_Sprite *s) { (void)b;(void)s; return -1; }
void GSB_End(GSB_Batcher *b) { (void)b; }
int  GSB_BatchCount(const GSB_Batcher *b) { (void)b; return 0; }
const GSB_Batch *GSB_BatchAt(const GSB_Batcher *b, int i) { (void)b;(void)i; return NULL; }
const GSB_Sprite *GSB_SpriteAt(const GSB_Batcher *b, int i) { (void)b;(void)i; return NULL; }

#endif /* GSB_DISABLED */
