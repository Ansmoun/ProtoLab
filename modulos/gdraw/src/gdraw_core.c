/* gdraw — núcleo (cola de debug; sin raylib, sin malloc, determinista) */
#include "gdraw.h"

#include <string.h>

typedef enum {
    GDR_P_LINEA = 0,
    GDR_P_AABB,
    GDR_P_OBB,
    GDR_P_ESFERA,
    GDR_P_TEXTO
} GDR_Tipo;

typedef struct {
    uint8_t  tipo;
    uint8_t  profundidad;
    GDR_Color c;
    float    p[15];              /* params: ver expandir() */
    char     txt[GDR_TEXTO_MAX]; /* solo GDR_P_TEXTO */
} GDR_Prim;

typedef struct {
    GDR_Segmento segs[GDR_MAX_SEGS];
    uint32_t     nsegs;
    GDR_Texto    textos[GDR_MAX_TEXTOS];
    uint32_t     ntextos;
    uint32_t     descartes;
} GDR_Frame;

typedef struct {
    GDR_Frame* congelado;        /* consultas */
    GDR_Frame* curso;            /* en construcción */
    int        en_frame;

    GDR_Prim   persist[GDR_MAX_PERSIST];
    uint32_t   npersist;

    uint32_t   presupuesto;
} Estado;

static GDR_Frame g_frames[2];
static Estado g;

const char* GDR_ResultStr(GDR_Result r)
{
    switch (r) {
    case GDR_OK:         return "OK";
    case GDR_ERR_ARGS:   return "ARGS";
    case GDR_ERR_LLENO:  return "LLENO";
    case GDR_ERR_ESTADO: return "ESTADO";
    }
    return "?";
}

void GDR_Init(void)
{
    memset(&g, 0, sizeof g);
    memset(g_frames, 0, sizeof g_frames);
    g.congelado = &g_frames[0];
    g.curso = &g_frames[1];
    g.presupuesto = GDR_PRESUP_DEF;
}

void GDR_Shutdown(void) { GDR_Init(); }

void GDR_Presupuesto(uint32_t max_segs)
{
    g.presupuesto = max_segs > GDR_MAX_SEGS ? GDR_MAX_SEGS : max_segs;
}

/* ---------- expansión de primitivas a segmentos (pura) -------------- */

static int cabe(uint32_t coste) { return g.curso->nsegs + coste <= g.presupuesto; }

static void seg(const float a[3], const float b[3], GDR_Color c, int prof)
{
    GDR_Segmento* s = &g.curso->segs[g.curso->nsegs++];
    memcpy(s->a, a, sizeof s->a);
    memcpy(s->b, b, sizeof s->b);
    s->c = c;
    s->profundidad = prof;
}

/* tabla circular estática: 16 pasos, cos/sin precomputados (determinista) */
static const float CIRC[17][2] = {
    { 1.000000000f,  0.000000000f}, { 0.923879533f,  0.382683432f},
    { 0.707106781f,  0.707106781f}, { 0.382683432f,  0.923879533f},
    { 0.000000000f,  1.000000000f}, {-0.382683432f,  0.923879533f},
    {-0.707106781f,  0.707106781f}, {-0.923879533f,  0.382683432f},
    {-1.000000000f,  0.000000000f}, {-0.923879533f, -0.382683432f},
    {-0.707106781f, -0.707106781f}, {-0.382683432f, -0.923879533f},
    {-0.000000000f, -1.000000000f}, { 0.382683432f, -0.923879533f},
    { 0.707106781f, -0.707106781f}, { 0.923879533f, -0.382683432f},
    { 1.000000000f, -0.000000000f}
};

static void anillo(const float centro[3], float radio, int plano,
                   GDR_Color c, int prof)
{
    for (int k = 0; k < 16; ++k) {
        float u0 = CIRC[k][0] * radio, v0 = CIRC[k][1] * radio;
        float u1 = CIRC[k + 1][0] * radio, v1 = CIRC[k + 1][1] * radio;
        float a[3], b[3];
        for (int i = 0; i < 3; ++i) { a[i] = centro[i]; b[i] = centro[i]; }
        if (plano == 0) { a[0] += u0; a[1] += v0; b[0] += u1; b[1] += v1; }
        else if (plano == 1) { a[1] += u0; a[2] += v0; b[1] += u1; b[2] += v1; }
        else { a[2] += u0; a[0] += v0; b[2] += u1; b[0] += v1; }
        seg(a, b, c, prof);
    }
}

/* expande la primitiva al frame en curso (coste ya verificado) */
static void expandir(const GDR_Prim* pr)
{
    switch (pr->tipo) {
    case GDR_P_LINEA:
        seg(pr->p, pr->p + 3, pr->c, pr->profundidad);
        break;
    case GDR_P_AABB: {
        const float* mn = pr->p;
        const float* mx = pr->p + 3;
        float v[8][3];
        for (int i = 0; i < 8; ++i)
            for (int e = 0; e < 3; ++e)
                v[i][e] = ((i >> e) & 1) ? mx[e] : mn[e];
        static const int AR[12][2] = {
            {0,1},{2,3},{4,5},{6,7},   /* aristas en X */
            {0,2},{1,3},{4,6},{5,7},   /* en Y */
            {0,4},{1,5},{2,6},{3,7}    /* en Z */
        };
        for (int k = 0; k < 12; ++k) seg(v[AR[k][0]], v[AR[k][1]], pr->c, pr->profundidad);
        break;
    }
    case GDR_P_OBB: {
        const float* ce = pr->p;
        const float* mi = pr->p + 3;
        const float* ej = pr->p + 6;
        float v[8][3];
        for (int i = 0; i < 8; ++i) {
            float l[3];
            for (int e = 0; e < 3; ++e) l[e] = ((i >> e) & 1) ? mi[e] : -mi[e];
            for (int e = 0; e < 3; ++e)
                v[i][e] = ce[e] + l[0] * ej[e] + l[1] * ej[3 + e] + l[2] * ej[6 + e];
        }
        static const int AR[12][2] = {
            {0,1},{2,3},{4,5},{6,7},
            {0,2},{1,3},{4,6},{5,7},
            {0,4},{1,5},{2,6},{3,7}
        };
        for (int k = 0; k < 12; ++k) seg(v[AR[k][0]], v[AR[k][1]], pr->c, pr->profundidad);
        break;
    }
    case GDR_P_ESFERA:
        for (int plano = 0; plano < 3; ++plano)
            anillo(pr->p, pr->p[3], plano, pr->c, pr->profundidad);
        break;
    default:
        break;
    }
}

static uint32_t coste_de(uint8_t tipo)
{
    switch (tipo) {
    case GDR_P_LINEA:  return 1;
    case GDR_P_AABB:
    case GDR_P_OBB:    return 12;
    case GDR_P_ESFERA: return 48;
    default:           return 0;
    }
}

/* ---------- API de frame -------------------------------------------- */

void GDR_Begin(void)
{
    /* T7: el canal del frame se reinicia DE GOLPE; el frame anterior
     * queda congelado y accesible hasta el próximo End */
    g.curso->nsegs = 0;
    g.curso->ntextos = 0;
    g.curso->descartes = 0;
    g.en_frame = 1;

    /* persistentes primero, en orden de registro (I1); si no caben en el
     * presupuesto del frame se descartan ESE frame pero sobreviven (I3) */
    for (uint32_t i = 0; i < g.npersist; ++i) {
        const GDR_Prim* pr = &g.persist[i];
        if (pr->tipo == GDR_P_TEXTO) {
            if (g.curso->ntextos >= GDR_MAX_TEXTOS) { ++g.curso->descartes; continue; }
            GDR_Texto* t = &g.curso->textos[g.curso->ntextos++];
            memcpy(t->pos, pr->p, sizeof t->pos);
            t->c = pr->c;
            t->profundidad = pr->profundidad;
            memcpy(t->texto, pr->txt, sizeof t->texto);
        } else {
            uint32_t coste = coste_de(pr->tipo);
            if (!cabe(coste)) { ++g.curso->descartes; continue; }
            expandir(pr);
        }
    }
}

GDR_Result GDR_End(void)
{
    if (!g.en_frame) return GDR_ERR_ESTADO;
    g.en_frame = 0;
    GDR_Frame* tmp = g.congelado;
    g.congelado = g.curso;
    g.curso = tmp;               /* el buffer viejo se recicla de golpe */
    g.curso->nsegs = 0;
    g.curso->ntextos = 0;
    g.curso->descartes = 0;
    return GDR_OK;
}

/* ---------- primitivas ---------------------------------------------- */

static GDR_Result primitiva(uint8_t tipo, const float* params, size_t nparams,
                            const char* txt, GDR_Color c, int prof,
                            GDR_Canal canal)
{
    if (prof != 0) prof = 1;     /* flag como dato (I4) */
    if (canal != GDR_INSTANTANEO && canal != GDR_PERSISTENTE)
        return GDR_ERR_ARGS;
    if (canal == GDR_INSTANTANEO && !g.en_frame)
        return GDR_ERR_ESTADO;   /* instantánea fuera de frame */

    if (canal == GDR_INSTANTANEO) {
        if (tipo == GDR_P_TEXTO) {
            if (g.curso->ntextos >= GDR_MAX_TEXTOS) return GDR_ERR_LLENO;
            GDR_Texto* t = &g.curso->textos[g.curso->ntextos++];
            memcpy(t->pos, params, sizeof t->pos);
            t->c = c;
            t->profundidad = prof;
            if (txt) {
                size_t n = strlen(txt);
                if (n >= GDR_TEXTO_MAX) n = GDR_TEXTO_MAX - 1;  /* truncado honesto */
                memcpy(t->texto, txt, n);
                t->texto[n] = 0;
            } else {
                t->texto[0] = 0;
            }
        } else {
            uint32_t coste = coste_de(tipo);
            if (!cabe(coste)) { ++g.curso->descartes; return GDR_ERR_LLENO; }
            GDR_Prim pr;
            pr.tipo = tipo;
            pr.profundidad = (uint8_t)prof;
            pr.c = c;
            memcpy(pr.p, params, sizeof(float) * nparams);
            memset(pr.txt, 0, sizeof pr.txt);
            expandir(&pr);
        }
        return GDR_OK;
    }

    /* persistente: al pool; se reproduce cada Begin */
    if (g.npersist >= GDR_MAX_PERSIST) return GDR_ERR_LLENO;
    GDR_Prim* pr = &g.persist[g.npersist++];
    pr->tipo = tipo;
    pr->profundidad = (uint8_t)prof;
    pr->c = c;
    memcpy(pr->p, params, sizeof(float) * nparams);
    if (txt) {
        size_t n = strlen(txt);
        if (n >= GDR_TEXTO_MAX) n = GDR_TEXTO_MAX - 1;
        memcpy(pr->txt, txt, n);
        pr->txt[n] = 0;
    } else {
        pr->txt[0] = 0;
    }
    return GDR_OK;
}

GDR_Result GDR_Linea(const float a[3], const float b[3],
                     GDR_Color c, int profundidad, GDR_Canal canal)
{
    if (!a || !b) return GDR_ERR_ARGS;
    float p[6] = { a[0], a[1], a[2], b[0], b[1], b[2] };
    return primitiva(GDR_P_LINEA, p, 6, 0, c, profundidad, canal);
}

GDR_Result GDR_AABB(const float min[3], const float max[3],
                    GDR_Color c, int profundidad, GDR_Canal canal)
{
    if (!min || !max) return GDR_ERR_ARGS;
    for (int e = 0; e < 3; ++e)
        if (min[e] > max[e]) return GDR_ERR_ARGS;   /* no se normaliza (I7) */
    float p[6] = { min[0], min[1], min[2], max[0], max[1], max[2] };
    return primitiva(GDR_P_AABB, p, 6, 0, c, profundidad, canal);
}

GDR_Result GDR_OBB(const float centro[3], const float mitad[3],
                   const float ejes[9], GDR_Color c, int profundidad,
                   GDR_Canal canal)
{
    if (!centro || !mitad || !ejes) return GDR_ERR_ARGS;
    float p[15];
    memcpy(p, centro, sizeof(float) * 3);
    memcpy(p + 3, mitad, sizeof(float) * 3);
    memcpy(p + 6, ejes, sizeof(float) * 9);
    return primitiva(GDR_P_OBB, p, 15, 0, c, profundidad, canal);
}

GDR_Result GDR_Esfera(const float centro[3], float radio,
                      GDR_Color c, int profundidad, GDR_Canal canal)
{
    if (!centro) return GDR_ERR_ARGS;
    float p[4] = { centro[0], centro[1], centro[2], radio };
    return primitiva(GDR_P_ESFERA, p, 4, 0, c, profundidad, canal);
}

GDR_Result GDR_TextoFlotante(const float pos[3], const char* txt,
                     GDR_Color c, int profundidad, GDR_Canal canal)
{
    if (!pos) return GDR_ERR_ARGS;
    return primitiva(GDR_P_TEXTO, pos, 3, txt, c, profundidad, canal);
}

GDR_Result GDR_ClearPersistente(void)
{
    g.npersist = 0;
    return GDR_OK;
}

/* ---------- consultas del frame congelado --------------------------- */

uint32_t GDR_SegmentosCount(void) { return g.congelado->nsegs; }

GDR_Result GDR_SegmentoAt(uint32_t i, GDR_Segmento* out)
{
    if (!out) return GDR_ERR_ARGS;
    if (i >= g.congelado->nsegs) return GDR_ERR_ARGS;
    *out = g.congelado->segs[i];
    return GDR_OK;
}

uint32_t GDR_TextosCount(void) { return g.congelado->ntextos; }

GDR_Result GDR_TextoAt(uint32_t i, GDR_Texto* out)
{
    if (!out) return GDR_ERR_ARGS;
    if (i >= g.congelado->ntextos) return GDR_ERR_ARGS;
    *out = g.congelado->textos[i];
    return GDR_OK;
}

uint32_t GDR_Descartes(void) { return g.congelado->descartes; }
uint32_t GDR_SegsUsados(void) { return g.congelado->nsegs; }
