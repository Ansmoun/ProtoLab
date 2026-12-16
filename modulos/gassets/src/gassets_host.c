/* gassets — HOST de ficheros (implementación): vigía por mtime con reloj
 * y lectura inyectables. Sin malloc tras Init; sin reloj del sistema
 * (el reloj entra por GA_HOST_StatFn). */
#define _POSIX_C_SOURCE 200809L /* st_mtim: mtime con nanosegundos */
#include "gassets_host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if !defined(GA_HOST_NO_POSIX) && (defined(__unix__) || defined(__APPLE__))
#include <sys/stat.h>
#define GA_HOST_HAVE_POSIX 1
#endif

#define GA_HOST_PATH_MAX 127

typedef struct {
    char     path[GA_HOST_PATH_MAX + 1];
    int      assetId;
    uint64_t lastMtime;
    uint8_t  seen;        /* ya observado al menos una vez presente */
} GAWatch;

static GAWatch       *g_watch    = NULL;
static uint8_t       *g_rbuf     = NULL;
static uint32_t       g_maxWatch = 0, g_nWatch = 0, g_bufCap = 0;
static uint32_t       g_errors   = 0;
static GA_HOST_StatFn g_statFn   = NULL;
static GA_HOST_ReadFn g_readFn   = NULL;
static char           g_herr[96];
static int            g_hinited  = 0;

static void hset_err(const char *m) { snprintf(g_herr, sizeof g_herr, "%s", m); }

#if defined(GA_HOST_HAVE_POSIX)
static int ga_host_real_stat(const char *path, uint64_t *mtimeOut)
{
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    /* nanosegundos (_POSIX_C_SOURCE 200809L): dos escrituras en el mismo
     * SEGUNDO se detectan igual (el visor regenera el fixture en vivo) */
    *mtimeOut = (uint64_t)st.st_mtim.tv_sec * 1000000000ull +
                (uint64_t)st.st_mtim.tv_nsec;
    return 0;
}

static int ga_host_real_read(const char *path, void *buf, uint32_t cap,
                             uint32_t *sizeOut)
{
    FILE *f = fopen(path, "rb");
    size_t n;
    if (!f) return -1;
    n = fread(buf, 1, cap, f);
    if (ferror(f)) { fclose(f); return -1; }
    fclose(f);
    *sizeOut = (uint32_t)n;
    return 0;
}
#endif

int GA_HOST_Init(const GA_HOST_Config *cfg)
{
    if (g_hinited || !cfg) return -1;
    g_maxWatch = cfg->maxWatched ? cfg->maxWatched : 256;
    g_bufCap   = cfg->readBufCap ? cfg->readBufCap : 64 * 1024;
    g_watch = (GAWatch *)calloc(g_maxWatch, sizeof(GAWatch));
    g_rbuf  = (uint8_t *)malloc(g_bufCap);
    if (!g_watch || !g_rbuf) { free(g_watch); free(g_rbuf);
        g_watch = NULL; g_rbuf = NULL; return -1; }
    g_nWatch = 0; g_errors = 0;
    g_statFn = NULL; g_readFn = NULL;
    g_herr[0] = '\0';
    g_hinited = 1;
    return 0;
}

void GA_HOST_Shutdown(void)
{
    if (!g_hinited) return;
    free(g_watch); free(g_rbuf);
    g_watch = NULL; g_rbuf = NULL;
    g_maxWatch = g_nWatch = g_bufCap = g_errors = 0;
    g_statFn = NULL; g_readFn = NULL;
    g_hinited = 0;
}

void GA_HOST_SetStatFn(GA_HOST_StatFn fn) { g_statFn = fn; }
void GA_HOST_SetReadFn(GA_HOST_ReadFn fn) { g_readFn = fn; }

int GA_HOST_Watch(const char *path)
{
    if (!g_hinited) { hset_err("host no iniciado"); return GA_ERR_ARG; }
    if (!path || !*path) { hset_err("path vacío"); return GA_ERR_ARG; }
    if (strlen(path) > GA_HOST_PATH_MAX) { hset_err("path demasiado largo");
                                           return GA_ERR_ARG; }
    for (uint32_t i = 0; i < g_nWatch; i++)
        if (strcmp(g_watch[i].path, path) == 0) { hset_err("ya vigilado");
                                                  return GA_ERR_ARG; }
    if (g_nWatch >= g_maxWatch) { hset_err("techo de vigilados agotado");
                                  return GA_ERR_FULL; }
    int id = GA_Id(path);
    if (id < 0) return id;              /* error del pipeline (con su mensaje) */
    GAWatch *w = &g_watch[g_nWatch++];
    memset(w, 0, sizeof *w);
    snprintf(w->path, sizeof w->path, "%s", path);
    w->assetId = id;
    return id;
}

static int ga_host_load(GAWatch *w, uint32_t *published)
{
    uint64_t mt = 0;
    uint32_t size = 0;
    GA_HOST_StatFn sf = g_statFn;
    GA_HOST_ReadFn rf = g_readFn;
    if (!sf) sf = ga_host_real_stat;
    if (!rf) rf = ga_host_real_read;
    if (sf(w->path, &mt) != 0) {
        if (w->seen) g_errors++;        /* ausente tras haber estado: cuenta */
        return -1;
    }
    if (w->seen && mt == w->lastMtime) return 0;   /* sin cambios: nada */
    if (rf(w->path, g_rbuf, g_bufCap, &size) != 0) {
        g_errors++;                     /* mtime avanzó pero leer falló: NO
                                           se actualiza lastMtime → reintenta
                                           en el siguiente tick */
        return -1;
    }
    w->lastMtime = mt;
    if (!w->seen) {
        w->seen = 1;
        GA_Publish(w->assetId, g_rbuf, size);      /* carga inicial: v1 */
        (*published)++;
        return 0;
    }
    uint32_t cur = 0;
    const void *cb = GA_Bytes(w->assetId, &cur);
    if (cb && cur == size && memcmp(cb, g_rbuf, size) == 0)
        return 0;                        /* touch sin cambios: SIN publish */
    GA_Publish(w->assetId, g_rbuf, size);
    (*published)++;
    return 0;
}

int GA_HOST_Tick(uint32_t *publishedOut)
{
    if (!g_hinited) { hset_err("host no iniciado"); return GA_ERR_ARG; }
    if (publishedOut) *publishedOut = 0;
    uint32_t pub = 0;
    for (uint32_t i = 0; i < g_nWatch; i++)
        ga_host_load(&g_watch[i], &pub);
    if (publishedOut) *publishedOut = pub;
    return GA_OK;
}

uint32_t GA_HOST_Watched(void) { return g_hinited ? g_nWatch : 0; }
uint32_t GA_HOST_Errors(void)  { return g_hinited ? g_errors : 0; }

const char *GA_HOST_GetError(void) { return g_herr; }
