/* gbatch — núcleo (loteo por material; sin raylib, sin malloc, determinista) */
#include "gbatch.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    GBA_Item  push[GBA_MAX_ITEMS];   /* encolado este frame */
    uint32_t  npush;
    uint32_t  secuencia_auto;        /* contador de Push del frame */
    int       congelado;             /* hay frame válido para consultar */

    /* frame congelado (resultado del End) */
    GBA_Item  vis[GBA_MAX_ITEMS];
    uint32_t  nvis;
    GBA_Lote  lote[GBA_MAX_BATCHES];
    uint32_t  nlote;
    uint32_t  ndescartados;
} Estado;

static Estado g;

const char* GBA_ResultStr(GBA_Result r)
{
    switch (r) {
    case GBA_OK:         return "OK";
    case GBA_ERR_ARGS:   return "ARGS";
    case GBA_ERR_LLENO:  return "LLENO";
    case GBA_ERR_ESTADO: return "ESTADO";
    }
    return "?";
}

void GBA_Begin(void)
{
    g.npush = 0;
    g.secuencia_auto = 0;
    g.congelado = 0;
    g.nvis = 0;
    g.nlote = 0;
    g.ndescartados = 0;
}

GBA_Result GBA_Push(const GBA_Item* it)
{
    if (!it) return GBA_ERR_ARGS;
    if (g.congelado) return GBA_ERR_ESTADO;
    if (g.npush >= GBA_MAX_ITEMS) return GBA_ERR_LLENO;
    GBA_Item copia = *it;
    if (copia.secuencia == 0) copia.secuencia = ++g.secuencia_auto;
    g.push[g.npush++] = copia;
    return GBA_OK;
}

static int dentro(const GBA_Plano* fr, const GBA_Item* it)
{
    if (it->r < 0.0f) return 1;   /* omnipresente: jamás culle */
    for (int i = 0; i < 6; ++i) {
        const GBA_Plano* p = &fr[i];
        float dist = p->n[0] * it->x + p->n[1] * it->y + p->n[2] * it->z + p->d;
        if (dist < -it->r) return 0;  /* borde inclusivo: dist == -r pasa */
    }
    return 1;
}

GBA_Result GBA_End(const GBA_Plano frustum[6])
{
    if (!frustum) return GBA_ERR_ARGS;
    if (g.congelado) return GBA_ERR_ESTADO;

    /* 1. culling una vez por elemento (I1) */
    uint32_t keys[GBA_MAX_ITEMS];
    uint32_t ord[GBA_MAX_ITEMS];
    uint32_t nvis = 0;
    for (uint32_t i = 0; i < g.npush; ++i) {
        if (!dentro(frustum, &g.push[i])) continue;
        keys[nvis] = g.push[i].material;
        ord[nvis] = i;
        ++nvis;
    }
    g.ndescartados = g.npush - nvis;

    /* 2. radix LSD estable de 64 bits: material arriba, secuencia abajo
     *    (bgfx B2: SortProgram + SortSequence en una clave) */
    uint64_t k64[GBA_MAX_ITEMS];
    for (uint32_t i = 0; i < nvis; ++i)
        k64[i] = ((uint64_t)keys[i] << 32) | (uint64_t)g.push[ord[i]].secuencia;

    uint32_t tmpK[GBA_MAX_ITEMS];
    uint32_t tmpO[GBA_MAX_ITEMS];
    uint32_t cnt[256];
    for (int byte = 0; byte < 8; ++byte) {
        memset(cnt, 0, sizeof cnt);
        for (uint32_t i = 0; i < nvis; ++i)
            ++cnt[(uint8_t)(k64[i] >> (byte * 8))];
        uint32_t acc = 0;
        for (int b = 0; b < 256; ++b) {
            uint32_t c = cnt[b];
            cnt[b] = acc;
            acc += c;
        }
        for (uint32_t i = 0; i < nvis; ++i) {
            uint32_t dst = cnt[(uint8_t)(k64[i] >> (byte * 8))]++;
            tmpK[dst] = keys[i];
            tmpO[dst] = ord[i];
        }
        memcpy(keys, tmpK, sizeof(uint32_t) * (size_t)nvis);
        memcpy(ord, tmpO, sizeof(uint32_t) * (size_t)nvis);
        /* re-alinear k64 con el nuevo orden para los siguientes bytes */
        for (uint32_t i = 0; i < nvis; ++i)
            k64[i] = ((uint64_t)keys[i] << 32) |
                     (uint64_t)g.push[ord[i]].secuencia;
    }

    /* 3. lotes contiguos (en local: si rebotan por techo, el frame
     *    congelado anterior queda intacto y el actual queda vacío) */
    GBA_Lote lt[GBA_MAX_BATCHES];
    uint32_t nl = 0;
    int lleno = 0;
    for (uint32_t i = 0; i < nvis; ++i) {
        if (nl > 0 && lt[nl - 1].material == keys[i]) {
            ++lt[nl - 1].cuenta;
        } else {
            if (nl >= GBA_MAX_BATCHES) { lleno = 1; break; }
            lt[nl].material = keys[i];
            lt[nl].primero = i;
            lt[nl].cuenta = 1;
            ++nl;
        }
    }

    if (lleno) {
        g.nvis = 0;
        g.nlote = 0;
        g.ndescartados = 0;
        g.congelado = 1;
        return GBA_ERR_LLENO;
    }

    for (uint32_t i = 0; i < nvis; ++i) g.vis[i] = g.push[ord[i]];
    memcpy(g.lote, lt, sizeof(GBA_Lote) * (size_t)nl);
    g.nvis = nvis;
    g.nlote = nl;
    g.congelado = 1;
    return GBA_OK;
}

uint32_t GBA_LoteCount(void) { return g.nlote; }

GBA_Result GBA_LoteAt(uint32_t i, GBA_Lote* out)
{
    if (!out) return GBA_ERR_ARGS;
    if (i >= g.nlote) return GBA_ERR_ARGS;
    *out = g.lote[i];
    return GBA_OK;
}

uint32_t GBA_VisibleCount(void) { return g.nvis; }

GBA_Result GBA_VisibleAt(uint32_t i, GBA_Item* out)
{
    if (!out) return GBA_ERR_ARGS;
    if (i >= g.nvis) return GBA_ERR_ARGS;
    *out = g.vis[i];
    return GBA_OK;
}

uint32_t GBA_Descartados(void) { return g.ndescartados; }
