/* gbatch — loteo por material con frustum culling y orden estable
 * (unidad F1 #5, catálogo §6.10). Núcleo sin raylib, cero malloc,
 * determinista. La clave de orden pone material arriba y secuencia abajo
 * (bgfx B2: SortProgram + SortSequence); el sort es counting estable
 * (contrato verificado de gsprite); el frustum llega hecho (camera F0).
 */
#ifndef GBATCH_H
#define GBATCH_H

#include <stddef.h>
#include <stdint.h>

#define GBA_MAX_ITEMS   8192
#define GBA_MAX_BATCHES 1024

typedef struct {
    float    x, y, z, r;   /* esfera de culling; r < 0 = jamás se cullea */
    uint32_t material;     /* id libre de la casa */
    uint32_t secuencia;    /* 0 = auto (orden de Push); si no, desempate */
    uint32_t usuario;      /* dato opaco del host */
} GBA_Item;

typedef struct {
    uint32_t material;
    uint32_t primero;      /* índice en la lista visible */
    uint32_t cuenta;
} GBA_Lote;

typedef struct { float n[3], d; } GBA_Plano; /* |n|=1; dentro: dot(n,p)+d >= 0 */

typedef enum {
    GBA_OK = 0,
    GBA_ERR_ARGS,
    GBA_ERR_LLENO,
    GBA_ERR_ESTADO
} GBA_Result;

const char* GBA_ResultStr(GBA_Result r);

void GBA_Begin(void);
GBA_Result GBA_Push(const GBA_Item* it);
GBA_Result GBA_End(const GBA_Plano frustum[6]);

/* consultas del frame congelado (tras End, hasta el próximo Begin) */
uint32_t   GBA_LoteCount(void);
GBA_Result GBA_LoteAt(uint32_t i, GBA_Lote* out);
uint32_t   GBA_VisibleCount(void);
GBA_Result GBA_VisibleAt(uint32_t i, GBA_Item* out);
uint32_t   GBA_Descartados(void);

#endif /* GBATCH_H */
