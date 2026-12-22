/* gdraw_core.c — núcleo de gdraw (F2 #8). Sin malloc, single-hilo,
 * determinista. Contratos: docs/DISENO.md. */
#include "gdraw.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    GDRPrim pool[GDR_MAX_PRIMS];
    int     nPers;   /* persistentes en pool[0..nPers) */
    int     nInst;   /* instantáneas en pool[nPers..nPers+nInst) */
    uint32_t nextId; /* ids persistentes: 1, 2, ... (0 = inválido) */
    GDRStats stats;
    int     inited;
    char    err[96];
} GDRState;

static GDRState gdr;

static void gdr_err(const char *m) { snprintf(gdr.err, sizeof gdr.err, "%s", m); }

static int color_ok(int r, int g, int b)
{
    return r >= 0 && r <= 255 && g >= 0 && g <= 255 && b >= 0 && b <= 255;
}

int GDR_Init(void)
{
    memset(&gdr, 0, sizeof gdr);
    gdr.inited = 1;
    gdr_err("ok");
    return GDR_OK;
}

void GDR_Shutdown(void)
{
    gdr.inited = 0;
    gdr.nPers = 0;
    gdr.nInst = 0;
    gdr.nextId = 0;
    memset(&gdr.stats, 0, sizeof gdr.stats);
    gdr_err("apagado");
}

int GDR_BeginFrame(void)
{
    if (!gdr.inited) { gdr_err("BeginFrame sin Init"); return GDR_ERR_ARG; }
    gdr.nInst = 0;
    gdr.stats.instantaneas = 0;
    gdr.stats.lineas = 0;
    gdr.stats.cajas = 0;
    gdr.stats.esferas = 0;
    gdr.stats.textos = 0;
    gdr.stats.dropped = 0;
    gdr.stats.persistentes = (uint32_t)gdr.nPers;
    gdr_err("ok");
    return GDR_OK;
}

static int hay_sitio(void)
{
    return gdr.nPers + gdr.nInst < GDR_MAX_PRIMS;
}

static GDRPrim *alta_comun(int type, int persistente, int r, int g, int b,
                           uint32_t *idOut)
{
    if (!hay_sitio()) {
        gdr.stats.dropped++;
        gdr.stats.droppedTotal++;
        gdr_err("pool de prims lleno");
        return NULL;
    }
    GDRPrim *p;
    if (persistente) {
        /* inserción al FINAL de la región persistente: desplaza las
         * instantáneas una posición a la derecha (región persistente
         * siempre al frente, orden de alta estable) */
        memmove(gdr.pool + gdr.nPers + 1, gdr.pool + gdr.nPers,
                sizeof(GDRPrim) * (size_t)gdr.nInst);
        p = &gdr.pool[gdr.nPers];
        gdr.nPers++;
        gdr.stats.persistentes = (uint32_t)gdr.nPers;
    } else {
        p = &gdr.pool[gdr.nPers + gdr.nInst];
        gdr.nInst++;
        gdr.stats.instantaneas = (uint32_t)gdr.nInst;
    }
    memset(p, 0, sizeof *p);
    p->type = type;
    p->persistente = (uint8_t)(persistente ? 1 : 0);
    p->r = (uint8_t)r; p->g = (uint8_t)g; p->b = (uint8_t)b;
    if (persistente) {
        p->id = ++gdr.nextId;
        if (idOut) *idOut = p->id;
    } else if (idOut) {
        *idOut = 0;
    }
    gdr.stats.addedTotal++;
    return p;
}

static int punto_ok(float x, float y, float z)
{
    return isfinite(x) && isfinite(y) && isfinite(z);
}

static int alta(int type, int persistente, int r, int g, int b, uint32_t *idOut)
{
    if (!gdr.inited) { gdr_err("alta sin Init"); return GDR_ERR_ARG; }
    if (!color_ok(r, g, b)) { gdr_err("color fuera de 0..255"); return GDR_ERR_ARG; }
    GDRPrim *p = alta_comun(type, persistente, r, g, b, idOut);
    if (!p) return GDR_ERR_FULL;
    return idOut && *idOut ? (int)*idOut : (gdr.nPers + gdr.nInst - 1);
}

int GDR_Linea(float ax, float ay, float az, float bx, float by, float bz,
              int r, int g, int b)
{
    if (!punto_ok(ax, ay, az) || !punto_ok(bx, by, bz)) {
        gdr_err("línea con NaN/inf"); return GDR_ERR_ARG;
    }
    uint32_t id = 0;
    int rc = alta(GDR_T_LINEA, 0, r, g, b, &id);
    if (rc < 0) return rc;
    GDRPrim *p = &gdr.pool[gdr.nPers + gdr.nInst - 1];
    p->a[0] = ax; p->a[1] = ay; p->a[2] = az;
    p->b2[0] = bx; p->b2[1] = by; p->b2[2] = bz;
    gdr.stats.lineas++;
    return gdr.nPers + gdr.nInst - 1;
}

static int alta_caja(float minx, float miny, float minz, float maxx,
                     float maxy, float maxz, int r, int g, int b, int pers)
{
    if (!punto_ok(minx, miny, minz) || !punto_ok(maxx, maxy, maxz)) {
        gdr_err("caja con NaN/inf"); return GDR_ERR_ARG;
    }
    uint32_t id = 0;
    int rc = alta(GDR_T_AABB, pers, r, g, b, &id);
    if (rc < 0) return rc;
    GDRPrim *p = pers ? &gdr.pool[gdr.nPers - 1]
                      : &gdr.pool[gdr.nPers + gdr.nInst - 1];
    p->a[0] = minx; p->a[1] = miny; p->a[2] = minz;
    p->b2[0] = maxx; p->b2[1] = maxy; p->b2[2] = maxz;
    if (pers) { gdr.stats.persistentes = (uint32_t)gdr.nPers; }
    gdr.stats.cajas++;
    return rc;
}

int GDR_AABB(float minx, float miny, float minz, float maxx, float maxy,
             float maxz, int r, int g, int b)
{
    return alta_caja(minx, miny, minz, maxx, maxy, maxz, r, g, b, 0);
}

static int alta_obb(float x, float y, float z, float hx, float hy, float hz,
                    const float ejes[9], int r, int g, int b, int pers)
{
    if (!punto_ok(x, y, z) || !isfinite(hx) || !isfinite(hy) || !isfinite(hz)
        || hx <= 0.0f || hy <= 0.0f || hz <= 0.0f) {
        gdr_err("OBB con centro/extents inválidos"); return GDR_ERR_ARG;
    }
    if (!ejes) { gdr_err("OBB sin ejes"); return GDR_ERR_ARG; }
    for (int e = 0; e < 3; e++) {
        float nx = ejes[e * 3], ny = ejes[e * 3 + 1], nz = ejes[e * 3 + 2];
        float len = sqrtf(nx * nx + ny * ny + nz * nz);
        if (!(fabsf(len - 1.0f) <= 1e-3f)) {
            gdr_err("OBB con eje |n| != 1"); return GDR_ERR_ARG;
        }
    }
    uint32_t id = 0;
    int rc = alta(GDR_T_OBB, pers, r, g, b, &id);
    if (rc < 0) return rc;
    GDRPrim *p = pers ? &gdr.pool[gdr.nPers - 1]
                      : &gdr.pool[gdr.nPers + gdr.nInst - 1];
    p->a[0] = x; p->a[1] = y; p->a[2] = z;
    p->b2[0] = hx; p->b2[1] = hy; p->b2[2] = hz;
    memcpy(p->ejes, ejes, sizeof p->ejes);
    gdr.stats.cajas++;
    return rc;
}

int GDR_OBB(float x, float y, float z, float hx, float hy, float hz,
            const float ejes[9], int r, int g, int b)
{
    return alta_obb(x, y, z, hx, hy, hz, ejes, r, g, b, 0);
}

static int alta_esfera(float x, float y, float z, float radio, int segmentos,
                       int r, int g, int b, int pers)
{
    if (!punto_ok(x, y, z) || !isfinite(radio) || radio <= 0.0f) {
        gdr_err("esfera con centro/radio inválidos"); return GDR_ERR_ARG;
    }
    if (segmentos < 3 || segmentos > GDR_MAX_LADOS) {
        gdr_err("esfera con segmentos fuera de [3,64]"); return GDR_ERR_ARG;
    }
    uint32_t id = 0;
    int rc = alta(GDR_T_ESFERA, pers, r, g, b, &id);
    if (rc < 0) return rc;
    GDRPrim *p = pers ? &gdr.pool[gdr.nPers - 1]
                      : &gdr.pool[gdr.nPers + gdr.nInst - 1];
    p->a[0] = x; p->a[1] = y; p->a[2] = z;
    p->b2[0] = radio; p->b2[1] = 0.0f; p->b2[2] = 0.0f;
    p->radio = radio;
    p->segmentos = segmentos;
    gdr.stats.esferas++;
    return rc;
}

int GDR_Esfera(float x, float y, float z, float radio, int segmentos,
               int r, int g, int b)
{
    return alta_esfera(x, y, z, radio, segmentos, r, g, b, 0);
}

static int alta_texto(float x, float y, float z, const char *txt, int r,
                      int g, int b, int pers)
{
    if (!punto_ok(x, y, z)) { gdr_err("texto con ancla NaN/inf"); return GDR_ERR_ARG; }
    if (!txt) { gdr_err("texto NULL"); return GDR_ERR_ARG; }
    uint32_t id = 0;
    int rc = alta(GDR_T_TEXTO, pers, r, g, b, &id);
    if (rc < 0) return rc;
    GDRPrim *p = pers ? &gdr.pool[gdr.nPers - 1]
                      : &gdr.pool[gdr.nPers + gdr.nInst - 1];
    p->a[0] = x; p->a[1] = y; p->a[2] = z;
    size_t n = strlen(txt);
    if (n > GDR_MAX_TEXT - 1) n = GDR_MAX_TEXT - 1;
    memcpy(p->texto, txt, n);
    memset(p->texto + n, 0, (size_t)GDR_MAX_TEXT - n);
    gdr.stats.textos++;
    return rc;
}

int GDR_Texto(float x, float y, float z, const char *txt, int r, int g, int b)
{
    return alta_texto(x, y, z, txt, r, g, b, 0);
}

int GDR_LineaP(float ax, float ay, float az, float bx, float by, float bz,
               int r, int g, int b)
{
    if (!punto_ok(ax, ay, az) || !punto_ok(bx, by, bz)) {
        gdr_err("líneaP con NaN/inf"); return GDR_ERR_ARG;
    }
    uint32_t id = 0;
    int rc = alta(GDR_T_LINEA, 1, r, g, b, &id);
    if (rc < 0) return rc;
    GDRPrim *p = &gdr.pool[gdr.nPers - 1];
    p->a[0] = ax; p->a[1] = ay; p->a[2] = az;
    p->b2[0] = bx; p->b2[1] = by; p->b2[2] = bz;
    gdr.stats.lineas++;
    return (int)id;
}

int GDR_AABBP(float minx, float miny, float minz, float maxx, float maxy,
              float maxz, int r, int g, int b)
{
    return alta_caja(minx, miny, minz, maxx, maxy, maxz, r, g, b, 1);
}

int GDR_OBBP(float x, float y, float z, float hx, float hy, float hz,
             const float ejes[9], int r, int g, int b)
{
    return alta_obb(x, y, z, hx, hy, hz, ejes, r, g, b, 1);
}

int GDR_EsferaP(float x, float y, float z, float radio, int segmentos,
                int r, int g, int b)
{
    return alta_esfera(x, y, z, radio, segmentos, r, g, b, 1);
}

int GDR_TextoP(float x, float y, float z, const char *txt, int r, int g, int b)
{
    return alta_texto(x, y, z, txt, r, g, b, 1);
}

int GDR_Borra(uint32_t id)
{
    if (!gdr.inited || id == 0) { gdr_err("Borra: id inválido"); return GDR_ERR_ARG; }
    for (int i = 0; i < gdr.nPers; i++) {
        if (gdr.pool[i].id == id) {
            /* compacta: persistents posteriores + instantáneas se corren una
             * posición a la izquierda (las regiones son contiguas) */
            memmove(gdr.pool + i, gdr.pool + i + 1,
                    sizeof(GDRPrim) *
                        (size_t)(gdr.nPers - 1 - i + gdr.nInst));
            gdr.nPers--;
            gdr.stats.persistentes = (uint32_t)gdr.nPers;
            return GDR_OK;
        }
    }
    gdr_err("Borra: id no existe (¿era instantánea?)");
    return GDR_ERR_ARG;
}

int GDR_Count(void) { return gdr.nPers + gdr.nInst; }

int GDR_GetPrim(int i, GDRPrim *out)
{
    if (!out || i < 0 || i >= gdr.nPers + gdr.nInst) {
        gdr_err("GetPrim: índice/puntero malo"); return GDR_ERR_ARG;
    }
    *out = gdr.pool[i];
    return GDR_OK;
}

const GDRStats *GDR_Stats(void) { return gdr.inited ? &gdr.stats : NULL; }

const char *GDR_GetError(void) { return gdr.err; }
