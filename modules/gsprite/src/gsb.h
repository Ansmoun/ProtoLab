/* gsb.h — gsprite: sprites 2D en lotes ordenados por estado (módulo R1).
 *
 * El núcleo SOLO DECIDE: recibe sprites como datos (posición, tamaño,
 * capa, textura) y emite LOTES (runs contiguos con la misma textura
 * dentro de la capa), ordenados por (capa, textura) con orden estable
 * (empate = orden de inserción). El consumidor dibuja cada lote con UNA
 * textura ligada (la época: sprites banks de SNES/PSX; el moderno:
 * sprite batcher de Myth/Unity). Orden estable y determinista SIN
 * reloj: counting sort por clave pequeña (capa x textura), O(n) por
 * frame, sin malloc en el camino caliente.
 *
 * Uso mínimo:
 *     static GSB_Batcher b;
 *     GSB_Init(&b);                        // 4096 sprites, 8 capas, 16 texs
 *     ... por frame:
 *     GSB_Begin(&b);
 *     GSB_Add(&b, &(GSB_Sprite){ .x=.., .layer=1, .tex=2, .. });
 *     GSB_End(&b);                         // ordena y arma lotes
 *     for (int i = 0; i < GSB_BatchCount(&b); i++) {
 *         const GSB_Batch *bt = GSB_Batch(&b, i);
 *         // ligar textura bt->tex y dibujar los sprites bt->first..+bt->count
 *     }
 *
 * Compile-out: -DGSB_DISABLED (stubs vacíos, cero coste).
 * Contrato de coste (docs/ENGINE.md): Begin+Add*+End con 5000 sprites
 * <= 0.1 ms MEDIDOS 0.055 ms/frame (counting sort O(n), sin malloc). */
#ifndef GSB_H
#define GSB_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef GSB_MAX_SPRITES
#define GSB_MAX_SPRITES 8192
#endif
#ifndef GSB_MAX_LAYERS
#define GSB_MAX_LAYERS 8
#endif
#ifndef GSB_MAX_TEXTURES
#define GSB_MAX_TEXTURES 16
#endif

#define GSB_VERSION "gsprite v0.1.0"

typedef struct GSB_Sprite {
    float x, y;          /* esquina superior-izquierda (px)          */
    float w, h;          /* tamaño (px)                              */
    float u0, v0, u1, v1;/* región UV en su textura                  */
    uint8_t layer;       /* 0..GSB_MAX_LAYERS-1 (se recorta)         */
    uint8_t tex;         /* 0..GSB_MAX_TEXTURES-1 (se recorta)       */
    uint8_t flip;        /* bit 0 = flip X, bit 1 = flip Y           */
} GSB_Sprite;

typedef struct GSB_Batch {
    uint8_t  layer;      /* capa del lote                            */
    uint8_t  tex;        /* textura a ligar                          */
    uint16_t first;      /* índice del primer sprite EN EL ORDEN     */
    uint16_t count;      /* sprites del lote                         */
} GSB_Batch;

typedef struct {
    /* configuración */
    int     max;
    /* sprites del frame (orden de inserción = desempate estable) */
    GSB_Sprite  spr[GSB_MAX_SPRITES];
    uint16_t    seq[GSB_MAX_SPRITES];    /* índice de inserción original */
    int         n;
    /* lotes del último End (runs contiguos) */
    GSB_Batch   batches[GSB_MAX_LAYERS * GSB_MAX_TEXTURES];
    int         nb;
    /* stats del último End */
    int         sorted;                  /* sprites ordenados            */
} GSB_Batcher;

/* Inicializa (max efectivo = GSB_MAX_SPRITES). */
void GSB_Init(GSB_Batcher *b);

/* Descarta los sprites del frame anterior y arma lotes nuevos. */
void GSB_Begin(GSB_Batcher *b);

/* Añade un sprite al frame. Devuelve su índice de inserción, -1 si
 * lleno o argumentos malos. No ordena: End lo hace una sola vez. */
int  GSB_Add(GSB_Batcher *b, const GSB_Sprite *s);

/* Ordena (capa asc, textura asc, inserción asc — estable, counting
 * sort O(n)) y arma los lotes contiguos. Idempotente por frame. */
void GSB_End(GSB_Batcher *b);

/* Número de lotes y acceso por índice (NULL si fuera de rango). */
int  GSB_BatchCount(const GSB_Batcher *b);
const GSB_Batch *GSB_BatchAt(const GSB_Batcher *b, int i);

/* Sprite en posición ORDENADA del último End (para dibujar en orden). */
const GSB_Sprite *GSB_SpriteAt(const GSB_Batcher *b, int orderedIdx);

#ifdef __cplusplus
}
#endif
#endif /* GSB_H */
