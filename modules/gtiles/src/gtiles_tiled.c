/* gtiles_tiled — cargador de mapas JSON de Tiled (M2-2/R7).
 *
 * Parseador JSON mínimo (C99, sin dependencias) para el SUBCONJUNTO que
 * emite Tiled en "Exportar como JSON" (formato de mapa .tmj/.json):
 *   map    { width, height, tilewidth, tileheight, layers[], tilesets[] }
 *   layer  { type:"tilelayer", width, height, data[] (gids + bits de flip) }
 *   tileset{ firstgid, columns, imagewidth, imageheight, margin, spacing,
 *            tiles[] { id, properties[{name,value}] } }
 * Contratos del módulo que se respetan: UNA textura (el PRIMER tileset),
 * capas tilelayer de tamaño mapa (hasta GTL capa máx.), sin I/O — el HOST
 * lee el archivo y pasa el texto. Los bits de flip de Tiled (0x80000000 H,
 * 0x40000000 V, 0x20000000 D) se mapean a GTL_FLIP_H/V/ROT90. Las celdas
 * se resuelven a tiles locales perezosamente (gid - firstgid), con coords
 * de atlas calculadas del tileset (margin/spacing/columns).
 * Propiedades reconocidas por tile: "solid" (bool) y "oneway" (bool).
 * Errores por cadena en `err`, jamás exit; devuelve NULL si falla.
 */
#include "gtiles.h"
#include "gtiles_tiled.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------- parser --- */

typedef struct {
    const char* p;
    const char* end;
    char err[128];
    int  failed;
} Jp;

static void jfail(Jp* j, const char* msg)
{
    if (!j->failed) {
        j->failed = 1;
        snprintf(j->err, sizeof j->err, "%.100s", msg);
    }
}

static void jskip(Jp* j)
{
    while (j->p < j->end && isspace((unsigned char)*j->p)) j->p++;
}

static int jpeek(Jp* j)
{
    jskip(j);
    return j->p < j->end ? (unsigned char)*j->p : -1;
}

static int jeat(Jp* j, char c)
{
    if (jpeek(j) == (unsigned char)c) { j->p++; return 1; }
    return 0;
}

static int jstring(Jp* j, char* out, size_t cap)
{
    if (!jeat(j, '"')) { jfail(j, "se esperaba string"); return 0; }
    size_t n = 0;
    while (j->p < j->end && *j->p != '"') {
        char c = *j->p++;
        if (c == '\\' && j->p < j->end) {
            char e = *j->p++;
            switch (e) {
            case 'n': c = '\n'; break;
            case 't': c = '\t'; break;
            case 'r': c = '\r'; break;
            case 'b': c = '\b'; break;
            case 'f': c = '\f'; break;
            default: c = e; /* \uXXXX no soportado: se deja el carácter   */
            }
        }
        if (n + 1 < cap) out[n++] = c;
    }
    if (!jeat(j, '"')) { jfail(j, "string sin cerrar"); return 0; }
    out[n] = 0;
    return 1;
}

static double jnumber(Jp* j)
{
    jskip(j);
    char* endp = NULL;
    double v = strtod(j->p, &endp);
    if (endp == j->p) { jfail(j, "se esperaba número"); return 0.0; }
    j->p = endp;
    return v;
}

/* escalar: string | true | false | null | número */
static int jscalar(Jp* j, char* out, size_t cap, double* num, int* isnum)
{
    int c = jpeek(j);
    *isnum = 0;
    if (c == '"') return jstring(j, out, cap);
    if (j->p + 5 <= j->end && !strncmp(j->p, "false", 5)) { j->p += 5; snprintf(out, cap, "false"); return 1; }
    if (j->p + 4 <= j->end && !strncmp(j->p, "true", 4))  { j->p += 4; snprintf(out, cap, "true"); return 1; }
    if (j->p + 4 <= j->end && !strncmp(j->p, "null", 4))  { j->p += 4; out[0] = 0; return 1; }
    if (c == '-' || isdigit(c)) {
        *num = jnumber(j);
        *isnum = 1;
        return 1;
    }
    jfail(j, "valor no soportado");
    return 0;
}

/* salta cualquier valor anidado (objeto/array/escalar) */
static int jskip_value(Jp* j)
{
    int c = jpeek(j);
    if (c == '{') {
        j->p++;
        if (jeat(j, '}')) return 1;
        for (;;) {
            char key[64];
            if (!jstring(j, key, sizeof key) || !jeat(j, ':')) return 0;
            if (!jskip_value(j)) return 0;
            if (jeat(j, ',')) continue;
            if (jeat(j, '}')) return 1;
            jfail(j, "objeto mal formado");
            return 0;
        }
    }
    if (c == '[') {
        j->p++;
        if (jeat(j, ']')) return 1;
        for (;;) {
            if (!jskip_value(j)) return 0;
            if (jeat(j, ',')) continue;
            if (jeat(j, ']')) return 1;
            jfail(j, "array mal formado");
            return 0;
        }
    }
    char tmp[64];
    double num;
    int isnum;
    return jscalar(j, tmp, sizeof tmp, &num, &isnum);
}


/* ------------------------------------------------- ayudas de carga --- */

#define GTL_TILED_MAX_LAYERS 8
#define MAX_PROPS 16

/* propiedades diferidas: llegan ANTES de que exista el mundo (Tiled
 * escribe "layers" antes que "tilesets" por orden alfabético de claves) */
typedef struct {
    int    tid;
    int    np;
    char   pname[MAX_PROPS][24];
    char   pstr[MAX_PROPS][32];
    double pnum[MAX_PROPS];
    int    ptipo[MAX_PROPS];
} PropDiff;

static PropDiff g_props[64];
static int     g_nprops = 0;

static void props_defer(int tid, int np, char (*pname)[24],
                        char (*pstr)[32], const double* pnum, const int* ptipo)
{
    if (g_nprops >= 64) return;
    PropDiff* d = &g_props[g_nprops++];
    d->tid = tid;
    d->np = np;
    for (int i = 0; i < np; i++) {
        snprintf(d->pname[i], sizeof d->pname[i], "%s", pname[i]);
        snprintf(d->pstr[i], sizeof d->pstr[i], "%s", pstr[i]);
        d->pnum[i] = pnum[i];
        d->ptipo[i] = ptipo[i];
    }
}

static void props_flush(GTLWorld* w)
{
    for (int i = 0; i < g_nprops; i++) {
        PropDiff* d = &g_props[i];
        if (d->tid < 0) continue;
        uint16_t tile = (uint16_t)(d->tid + 1); /* local 0-based → 1..N    */
        for (int k = 0; k < d->np; k++) {
            char vbuf[32];
            if (d->ptipo[k]) {
                /* bool/número de Tiled llega como número; 0=false           */
                snprintf(vbuf, sizeof vbuf, "%s", d->pnum[k] != 0 ? "true" : "false");
            } else {
                snprintf(vbuf, sizeof vbuf, "%s", d->pstr[k]);
            }
            if (!strcmp(d->pname[k], "solid"))
                GTL_SetSolid(w, tile, !strcmp(vbuf, "true"), false);
            else if (!strcmp(d->pname[k], "oneway"))
                GTL_SetSolid(w, tile, true, !strcmp(vbuf, "true"));
        }
    }
}

/* asegura que exista el tile local i (0-based → id 1..N) con sus coords
 * de atlas calculadas del tileset (margin/spacing/columns)              */
static void tile_asegurar(GTLWorld* w, uint16_t local, int cols, int tw,
                          int th, int margin, int spacing)
{
    if (!w) return;
    for (int i = 0; i <= (int)local; i++) {
        if (GTL_Tile(w, (uint16_t)(i + 1))) continue; /* ya existe          */
        int col = i % cols, row = i / cols;
        if (GTL_AddTile(w, (int16_t)(margin + col * (tw + spacing)),
                        (int16_t)(margin + row * (th + spacing))) == GTL_EMPTY)
            return;
    }
}

/* ---------------------------------------------------------------- carga --- */

#define GID_FLIP_H 0x80000000u
#define GID_FLIP_V 0x40000000u
#define GID_FLIP_D 0x20000000u
#define GID_MASK   0x0FFFFFFFu

/* capa diferida: gids crudos hasta conocer el mundo */
typedef struct {
    uint32_t* gid;
    int cells;
    int lw, lh;
} LayerDiff;

GTLWorld* GTL_FromTiledJson(const char* text, size_t len, char* err, size_t errcap)
{
    Jp j = { text, text + len, { 0 }, 0 };
    GTLWorld* w = NULL;
    LayerDiff layers[GTL_TILED_MAX_LAYERS];
    int ncapas = 0;
    int mapW = 0, mapH = 0, tileW = 0, tileH = 0;
    int ts_first = -1, ts_cols = 0, ts_imgw = 0, ts_imgh = 0;
    int ts_margin = 0, ts_spacing = 0;

    if (err && errcap) err[0] = 0;
    memset(layers, 0, sizeof layers);
    g_nprops = 0;

    if (jpeek(&j) != '{') { jfail(&j, "no es un objeto JSON"); goto failure; }
    j.p++;

    if (jeat(&j, '}')) { jfail(&j, "mapa vacío"); goto failure; }
    for (;;) {
        char key[64];
        if (!jstring(&j, key, sizeof key) || !jeat(&j, ':')) goto failure;

        if (!strcmp(key, "width")) mapW = (int)jnumber(&j);
        else if (!strcmp(key, "height")) mapH = (int)jnumber(&j);
        else if (!strcmp(key, "tilewidth")) tileW = (int)jnumber(&j);
        else if (!strcmp(key, "tileheight")) tileH = (int)jnumber(&j);

        else if (!strcmp(key, "tilesets")) {
            if (!jeat(&j, '[')) { jfail(&j, "tilesets sin array"); goto failure; }
            if (!jeat(&j, ']')) {
                if (!jeat(&j, '{')) { jfail(&j, "tileset sin objeto"); goto failure; }
                if (!jeat(&j, '}')) {
                    for (;;) {
                        char tk[64];
                        if (!jstring(&j, tk, sizeof tk) || !jeat(&j, ':')) goto failure;
                        if (!strcmp(tk, "firstgid")) ts_first = (int)jnumber(&j);
                        else if (!strcmp(tk, "columns")) ts_cols = (int)jnumber(&j);
                        else if (!strcmp(tk, "imagewidth")) ts_imgw = (int)jnumber(&j);
                        else if (!strcmp(tk, "imageheight")) ts_imgh = (int)jnumber(&j);
                        else if (!strcmp(tk, "margin")) ts_margin = (int)jnumber(&j);
                        else if (!strcmp(tk, "spacing")) ts_spacing = (int)jnumber(&j);
                        else if (!strcmp(tk, "tiles")) {
                            if (!jeat(&j, '[')) { jfail(&j, "tiles sin array"); goto failure; }
                            if (!jeat(&j, ']')) {
                                for (;;) {
                                    int tid = -1;
                                    char pname[MAX_PROPS][24];
                                    char pstr[MAX_PROPS][32];
                                    double pnum[MAX_PROPS];
                                    int ptipo[MAX_PROPS]; /* 0 texto, 1 número */
                                    int np = 0;
                                    if (!jeat(&j, '{')) { jfail(&j, "tile sin objeto"); goto failure; }
                                    if (!jeat(&j, '}')) {
                                        for (;;) {
                                            char ik[32];
                                            if (!jstring(&j, ik, sizeof ik) || !jeat(&j, ':')) goto failure;
                                            if (!strcmp(ik, "id")) tid = (int)jnumber(&j);
                                            else if (!strcmp(ik, "properties")) {
                                                if (!jeat(&j, '[')) { jfail(&j, "properties sin array"); goto failure; }
                                                if (!jeat(&j, ']')) {
                                                    for (;;) {
                                                        if (np < MAX_PROPS) {
                                                            if (!jeat(&j, '{')) { jfail(&j, "property sin objeto"); goto failure; }
                                                            for (;;) {
                                                                char pk[32];
                                                                if (!jstring(&j, pk, sizeof pk) || !jeat(&j, ':')) goto failure;
                                                                if (!strcmp(pk, "name"))
                                                                    jstring(&j, pname[np], sizeof pname[0]);
                                                                else if (!strcmp(pk, "value"))
                                                                    jscalar(&j, pstr[np], sizeof pstr[0], &pnum[np], &ptipo[np]);
                                                                else if (!jskip_value(&j)) goto failure;
                                                                if (jeat(&j, ',')) continue;
                                                                if (jeat(&j, '}')) break;
                                                                jfail(&j, "property mal formada"); goto failure;
                                                            }
                                                            np++;
                                                        } else if (!jskip_value(&j)) goto failure;
                                                        if (jeat(&j, ',')) continue;
                                                        if (jeat(&j, ']')) break;
                                                        jfail(&j, "properties mal formadas"); goto failure;
                                                    }
                                                }
                                            }
                                            else if (!jskip_value(&j)) goto failure;
                                            if (jeat(&j, ',')) continue;
                                            if (jeat(&j, '}')) break;
                                            jfail(&j, "tile mal formado"); goto failure;
                                        }
                                    }
                                    /* la property se aplica tras crear el mundo */
                                    if (tid >= 0) props_defer(tid, np, pname, pstr, pnum, ptipo);
                                    if (jeat(&j, ',')) continue;
                                    if (jeat(&j, ']')) break;
                                    jfail(&j, "tiles mal formados"); goto failure;
                                }
                            }
                        }
                        else if (!jskip_value(&j)) goto failure;
                        if (jeat(&j, ',')) continue;
                        if (jeat(&j, '}')) break;
                        jfail(&j, "tileset mal formado"); goto failure;
                    }
                }
                while (jeat(&j, ',')) { /* tilesets extra: descartados */
                    if (!jskip_value(&j)) goto failure;
                }
                if (!jeat(&j, ']')) { jfail(&j, "tilesets sin cerrar"); goto failure; }
            }
        }

        else if (!strcmp(key, "layers")) {
            if (!jeat(&j, '[')) { jfail(&j, "layers sin array"); goto failure; }
            if (!jeat(&j, ']')) {
                for (;;) {
                    int is_tilelayer = 0, lw = 0, lh = 0;
                    uint32_t* gids = NULL;
                    int ngids = 0, capgids = 0;
                    if (!jeat(&j, '{')) { jfail(&j, "layer sin objeto"); goto failure; }
                    if (!jeat(&j, '}')) {
                        for (;;) {
                            char ik[32];
                            if (!jstring(&j, ik, sizeof ik) || !jeat(&j, ':')) goto failure;
                            if (!strcmp(ik, "type")) {
                                char t[24];
                                if (!jstring(&j, t, sizeof t)) goto failure;
                                is_tilelayer = !strcmp(t, "tilelayer");
                            }
                            else if (!strcmp(ik, "width")) lw = (int)jnumber(&j);
                            else if (!strcmp(ik, "height")) lh = (int)jnumber(&j);
                            else if (!strcmp(ik, "data")) {
                                if (!jeat(&j, '[')) { jfail(&j, "data sin array"); goto failure; }
                                if (!jeat(&j, ']')) {
                                    for (;;) {
                                        if (ngids == capgids) {
                                            capgids = capgids ? capgids * 2 : 256;
                                            gids = realloc(gids, (size_t)capgids * sizeof(uint32_t));
                                            if (!gids) { jfail(&j, "sin memoria"); goto failure; }
                                        }
                                        gids[ngids++] = (uint32_t)jnumber(&j);
                                        if (jeat(&j, ',')) continue;
                                        if (jeat(&j, ']')) break;
                                        jfail(&j, "data mal formada"); goto failure;
                                    }
                                }
                            }
                            else if (!jskip_value(&j)) goto failure;
                            if (jeat(&j, ',')) continue;
                            if (jeat(&j, '}')) break;
                            jfail(&j, "layer mal formado"); goto failure;
                        }
                    }
                    if (is_tilelayer && gids && ncapas < GTL_TILED_MAX_LAYERS) {
                        /* la validación lw/lh va al FINAL: Tiled escribe
                         * "layers" antes que "width" del mapa              */
                        layers[ncapas].gid = gids;
                        layers[ncapas].cells = ngids;
                        layers[ncapas].lw = lw;
                        layers[ncapas].lh = lh;
                        ncapas++;
                    } else {
                        free(gids);
                    }
                    if (jeat(&j, ',')) continue;
                    if (jeat(&j, ']')) break;
                    jfail(&j, "layers mal formados"); goto failure;
                }
            }
        }

        else if (!jskip_value(&j)) goto failure;

        if (jeat(&j, ',')) continue;
        if (jeat(&j, '}')) break;
        jfail(&j, "mapa mal formado");
        goto failure;
    }

    if (mapW <= 0 || mapH <= 0 || tileW <= 0 || tileH <= 0 || ts_first < 0
        || ts_cols <= 0 || ts_imgw <= 0 || ts_imgh <= 0) {
        jfail(&j, "faltan campos del mapa o del tileset");
        goto failure;
    }

    {
        GTLConfig cfg;
        memset(&cfg, 0, sizeof cfg);
        cfg.mapW = (uint16_t)mapW;
        cfg.mapH = (uint16_t)mapH;
        int ncap_ok = 0;
        for (int l = 0; l < ncapas; l++)
            if (layers[l].lw == mapW && layers[l].lh == mapH) ncap_ok++;
        cfg.layerCount = (uint8_t)(ncap_ok > 0 ? ncap_ok : 1);
        cfg.texId = 1;
        cfg.tileW = (uint16_t)tileW;
        cfg.tileH = (uint16_t)tileH;
        cfg.margin = (uint16_t)ts_margin;
        cfg.spacing = (uint16_t)ts_spacing;
        cfg.atlasW = (uint16_t)ts_imgw;
        cfg.atlasH = (uint16_t)ts_imgh;
        w = GTL_New(&cfg);
        if (!w) { jfail(&j, "no se pudo crear el mundo"); goto failure; }
    }

    /* capas → celdas                                                       */
    int layer_idx = 0;
    for (int l = 0; l < ncapas; l++) {
        if (layers[l].lw != mapW || layers[l].lh != mapH) {
            free(layers[l].gid);
            layers[l].gid = NULL;
            continue;
        }
        for (int c = 0; c < layers[l].cells && c < mapW * mapH; c++) {
            uint32_t g = layers[l].gid[c];
            if (!g) continue;
            uint8_t mask = 0;
            if (g & GID_FLIP_H) mask |= GTL_FLIP_H;
            if (g & GID_FLIP_V) mask |= GTL_FLIP_V;
            if (g & GID_FLIP_D) mask |= GTL_ROT90;
            uint32_t local = (g & GID_MASK);
            if (local < (uint32_t)ts_first) continue;
            local -= (uint32_t)ts_first;
            if (local >= GTL_MAX_TILES) continue;
            /* tile local existe (1..N) o se crea con su coords de atlas    */
            tile_asegurar(w, (uint16_t)local, ts_cols, tileW, tileH,
                          ts_margin, ts_spacing);
            GTL_SetTile(w, (uint8_t)layer_idx, (uint16_t)(c % mapW),
                        (uint16_t)(c / mapW), (uint16_t)(local + 1), mask);
        }
        layer_idx++;
        free(layers[l].gid);
        layers[l].gid = NULL;
    }

    /* propiedades diferidas → solid/oneway (los tiles ya existen)          */
    props_flush(w);

    if (err && errcap && j.failed) snprintf(err, errcap, "%s", j.err);
    if (j.failed) { GTL_Free(w); return NULL; }
    return w;

failure:
    for (int l = 0; l < ncapas; l++) free(layers[l].gid);
    GTL_Free(w);
    if (err && errcap) snprintf(err, errcap, "%s", j.err[0] ? j.err : "JSON inválido");
    return NULL;
}
