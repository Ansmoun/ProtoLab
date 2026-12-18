/* gpack_core.c — núcleo del módulo gpack (C99 puro). */
#include "gpack.h"

#include <stdlib.h>
#include <string.h>

#define GPK_MAGIC     0x314B5047u /* "GPK1" little-endian                   */
#define GPK_VERSION   2u   /* v2: + checksum FNV-1a por entrada          */
#define GPK_ENTRY_HDR 14u /* nameLen u16 + size u32 + offset u32 + fnv u32 */
#define GPK_ENTRY_HDR_V1 10u
#define GPK_ALIGN     16u
#define GPK_MAX_NAME  255u
#define GPK_HDR_SIZE  16u

typedef struct GPKEntryB {
    char     name[GPK_MAX_NAME + 1];
    uint8_t* data;
    uint32_t size;
    uint32_t offset; /* relativo al inicio de datos (se fija al escribir) */
} GPKEntryB;

struct GPKBuilder {
    GPKEntryB* entries;
    uint32_t   count, cap;
    uint64_t   dataSize;
};

struct GPKPack {
    const uint8_t* buf;     /* buffer del host (no propio)                  */
    uint32_t       size;
    uint32_t       count;
    uint32_t       tableOff; /* inicio de la tabla                          */
    uint32_t       dataOff;  /* inicio del blob                             */
    uint32_t       version;  /* 1 o 2                                       */
    uint32_t       entryHdr; /* 10 (v1) o 14 (v2)                           */
    uint32_t*      entryOff; /* offset de tabla de CADA entrada: el walk de
                              * validación del mount lo deja precalculado y
                              * toda consulta es O(1) (F0: Verify era O(n²)) */
};

/* -------------------------------------------------------------- errores */

const char* GPK_StrError(int code)
{
    switch (code) {
    case 0:  return "ok";
    case -1: return "argumento inválido";
    case -2: return "sin memoria";
    case -3: return "nombre duplicado";
    case -4: return "cabecera inválida";
    case -5: return "paquete truncado";
    default: return "error desconocido";
    }
}

/* ------------------------------------------------------------ builder */

GPKBuilder* GPKB_New(void)
{
    return (GPKBuilder*)calloc(1, sizeof(GPKBuilder));
}

void GPKB_Free(GPKBuilder* b)
{
    if (!b)
        return;
    for (uint32_t i = 0; i < b->count; i++)
        free(b->entries[i].data);
    free(b->entries);
    free(b);
}

static int entry_cmp(const void* a, const void* b)
{
    return strcmp(((const GPKEntryB*)a)->name, ((const GPKEntryB*)b)->name);
}

int GPKB_Add(GPKBuilder* b, const char* name, const void* data, uint32_t size)
{
    if (!b || !name || !name[0] || strlen(name) > GPK_MAX_NAME)
        return -1;
    if (!data && size > 0)
        return -1;
    if (strchr(name, '/'))
        return -1; /* nombres planos: el empaquetador aplana rutas           */

    /* duplicado: rechazado (el orden llega al escribir, no aquí)           */
    for (uint32_t i = 0; i < b->count; i++)
        if (strcmp(b->entries[i].name, name) == 0)
            return -3;

    if (b->count == b->cap) {
        uint32_t nc = b->cap ? b->cap * 2 : 16;
        GPKEntryB* ne = (GPKEntryB*)realloc(b->entries, nc * sizeof(GPKEntryB));
        if (!ne)
            return -2;
        b->entries = ne;
        b->cap = nc;
    }

    GPKEntryB* e = &b->entries[b->count];
    strcpy(e->name, name);
    e->size = size;
    e->offset = 0;
    if (size > 0) {
        e->data = (uint8_t*)malloc(size);
        if (!e->data)
            return -2;
        memcpy(e->data, data, size);
    } else {
        e->data = NULL;
    }
    b->count++;
    b->dataSize += (uint64_t)((size + GPK_ALIGN - 1) & ~(GPK_ALIGN - 1));
    return 0;
}

static void wr_u16(FILE* f, uint16_t v)
{
    fputc(v & 0xFF, f);
    fputc((v >> 8) & 0xFF, f);
}

static void wr_u32(FILE* f, uint32_t v)
{
    fputc(v & 0xFF, f);
    fputc((v >> 8) & 0xFF, f);
    fputc((v >> 16) & 0xFF, f);
    fputc((v >> 24) & 0xFF, f);
}

static uint32_t gpk_fnv1a(const void* data, uint32_t size);

static uint32_t table_size(uint32_t count)
{
    return GPK_HDR_SIZE + count * GPK_ENTRY_HDR;
}

uint32_t GPKB_TotalSize(GPKBuilder* b)
{
    if (!b)
        return 0;
    uint32_t tbl = table_size(b->count);
    for (uint32_t i = 0; i < b->count; i++)
        tbl += (uint32_t)strlen(b->entries[i].name);
    uint32_t dataStart = (tbl + GPK_ALIGN - 1) & ~(GPK_ALIGN - 1);
    return dataStart + (uint32_t)b->dataSize;
}

int GPKB_Write(GPKBuilder* b, FILE* out)
{
    if (!b || !out)
        return -1;

    /* orden determinista: por nombre (búsqueda binaria en el lector)      */
    qsort(b->entries, b->count, sizeof(GPKEntryB), entry_cmp);

    uint32_t tbl = table_size(b->count);
    for (uint32_t i = 0; i < b->count; i++)
        tbl += (uint32_t)strlen(b->entries[i].name);
    uint32_t dataStart = (tbl + GPK_ALIGN - 1) & ~(GPK_ALIGN - 1);

    wr_u32(out, GPK_MAGIC);
    wr_u32(out, GPK_VERSION);
    wr_u32(out, b->count);
    wr_u32(out, dataStart);

    uint32_t off = 0;
    for (uint32_t i = 0; i < b->count; i++) {
        GPKEntryB* e = &b->entries[i];
        uint32_t nlen = (uint32_t)strlen(e->name);
        wr_u16(out, (uint16_t)nlen);
        fwrite(e->name, 1, nlen, out);
        wr_u32(out, e->size);
        wr_u32(out, off);
        wr_u32(out, gpk_fnv1a(e->data, e->size));
        e->offset = off;
        off += (e->size + GPK_ALIGN - 1) & ~(GPK_ALIGN - 1);
    }

    for (uint32_t p = tbl; p < dataStart; p++)
        fputc(0, out); /* padding: tabla (termina en tbl) hasta dataStart     */

    for (uint32_t i = 0; i < b->count; i++) {
        GPKEntryB* e = &b->entries[i];
        if (e->size)
            fwrite(e->data, 1, e->size, out);
        for (uint32_t p = e->size; p < ((e->size + GPK_ALIGN - 1) & ~(GPK_ALIGN - 1)); p++)
            fputc(0, out); /* padding de cada archivo                          */
    }
    return 0;
}

/* -------------------------------------------------------------- lector */

static uint32_t rd_u32(const uint8_t* p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

GPKPack* GPK_Mount(const void* buf, uint32_t size)
{
    if (!buf || size < GPK_HDR_SIZE)
        return NULL;

    const uint8_t* b = (const uint8_t*)buf;
    if (rd_u32(b) != GPK_MAGIC)
        return NULL;
    uint32_t version = rd_u32(b + 4);
    if (version != 1u && version != GPK_VERSION)
        return NULL; /* solo GPK1 y GPK2 */
    uint32_t entryHdr = (version == 1u) ? GPK_ENTRY_HDR_V1 : GPK_ENTRY_HDR;

    uint32_t count = rd_u32(b + 8);
    uint32_t dataOff = rd_u32(b + 12);
    if (dataOff > size || dataOff < GPK_HDR_SIZE)
        return NULL;

    uint32_t tbl = GPK_HDR_SIZE;
    GPKPack* p = (GPKPack*)calloc(1, sizeof(GPKPack));
    if (!p)
        return NULL;
    if (count > 0) {
        p->entryOff = (uint32_t*)calloc(count, sizeof(uint32_t));
        if (!p->entryOff) {
            free(p);
            return NULL;
        }
    }
    for (uint32_t i = 0; i < count; i++) {
        if (tbl + entryHdr > dataOff) {
            free(p->entryOff); /* truncado                                 */
            free(p);
            return NULL;
        }
        p->entryOff[i] = tbl;
        uint16_t nlen = (uint16_t)(b[tbl] | (b[tbl + 1] << 8));
        tbl += entryHdr + nlen;
    }

    p->buf = b;
    p->size = size;
    p->count = count;
    p->tableOff = GPK_HDR_SIZE;
    p->dataOff = dataOff;
    p->version = version;
    p->entryHdr = entryHdr;
    return p;
}

void GPK_Unmount(GPKPack* p)
{
    if (!p)
        return;
    free(p->entryOff);
    free(p);
}

uint32_t GPK_Count(const GPKPack* p)
{
    return p ? p->count : 0;
}

/* acceso directo a la entrada i en la tabla (offset precalculado: O(1))  */
static const uint8_t* entry_at(const GPKPack* p, uint32_t i, uint16_t* nlen,
                               uint32_t* size, uint32_t* off)
{
    const uint8_t* e = p->buf + p->entryOff[i];
    *nlen = (uint16_t)(e[0] | (e[1] << 8));
    /* tras el nombre (sin NUL) vienen size u32 y offset u32 (y fnv en v2)  */
    *size = rd_u32(e + 2 + *nlen);
    *off = rd_u32(e + 2 + *nlen + 4);
    return e + 2;
}

const char* GPK_Name(const GPKPack* p, uint32_t i)
{
    if (!p || i >= p->count)
        return NULL;
    uint16_t nlen;
    uint32_t size, off;
    const uint8_t* name = entry_at(p, i, &nlen, &size, &off);
    /* los nombres NO llevan NUL: el buffer del host debe dar para uno más;
     * garantizado porque el constructor escribió exactamente esta tabla    */
    return (const char*)name;
}

uint32_t GPK_NameLen(const GPKPack* p, uint32_t i)
{
    if (!p || i >= p->count)
        return 0;
    uint16_t nlen;
    uint32_t size, off;
    entry_at(p, i, &nlen, &size, &off);
    return nlen;
}

uint32_t GPK_Size(const GPKPack* p, uint32_t i)
{
    if (!p || i >= p->count)
        return 0;
    uint16_t nlen;
    uint32_t size, off;
    entry_at(p, i, &nlen, &size, &off);
    return size;
}

const void* GPK_Data(const GPKPack* p, uint32_t i)
{
    if (!p || i >= p->count)
        return NULL;
    uint16_t nlen;
    uint32_t size, off;
    entry_at(p, i, &nlen, &size, &off);
    if (off + size > p->size - p->dataOff)
        return NULL; /* truncado                                            */
    return p->buf + p->dataOff + off;
}

static int name_cmp(const char* a, uint32_t alen, const char* b)
{
    /* comparación acotada: los nombres NO terminan en NUL en el paquete   */
    for (uint32_t i = 0; i < alen; i++) {
        if (b[i] == '\0')
            return 1;
        if ((uint8_t)a[i] != (uint8_t)b[i])
            return ((uint8_t)a[i] < (uint8_t)b[i]) ? -1 : 1;
    }
    return (b[alen] == '\0') ? 0 : -1;
}

int32_t GPK_Find(const GPKPack* p, const char* name)
{
    if (!p || !name || p->count == 0)
        return -1;
    uint32_t lo = 0, hi = p->count;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        uint16_t nlen;
        uint32_t size, off;
        const char* n = (const char*)entry_at(p, mid, &nlen, &size, &off);
        int c = name_cmp(n, nlen, name);
        if (c == 0)
            return (int32_t)mid;
        if (c < 0)
            lo = mid + 1;
        else
            hi = mid;
    }
    return -1;
}

int32_t GPK_FindPrefix(const GPKPack* p, const char* prefix, uint32_t len)
{
    if (!p || !prefix || p->count == 0)
        return -1;
    uint32_t lo = 0, hi = p->count;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        uint16_t nlen;
        uint32_t size, off;
        const char* n = (const char*)entry_at(p, mid, &nlen, &size, &off);
        uint32_t m = (nlen < len) ? nlen : len;
        int c = 0;
        for (uint32_t i = 0; i < m; i++) {
            if ((uint8_t)n[i] != (uint8_t)prefix[i]) {
                c = ((uint8_t)n[i] < (uint8_t)prefix[i]) ? -1 : 1;
                break;
            }
        }
        if (c == 0)
            c = (nlen < len) ? -1 : (nlen > len) ? 1 : 0;
        if (c < 0)
            lo = mid + 1;
        else
            hi = mid;
    }
    if (lo >= p->count)
        return -1;
    uint16_t nlen;
    uint32_t size, off;
    const char* n = (const char*)entry_at(p, lo, &nlen, &size, &off);
    if (nlen < len)
        return -1;
    for (uint32_t i = 0; i < len; i++) {
        if ((uint8_t)n[i] != (uint8_t)prefix[i])
            return -1;
    }
    return (int32_t)lo;
}

/* --------------------------------------------------- integridad (v0.2) */

static uint32_t gpk_fnv1a(const void* data, uint32_t size)
{
    const uint8_t* d = (const uint8_t*)data;
    uint32_t h = 2166136261u;
    for (uint32_t i = 0; i < size; i++) {
        h ^= d[i];
        h *= 16777619u;
    }
    return h;
}

uint32_t GPK_Fnv1a(const void* data, uint32_t size)
{
    return (data || size == 0) ? gpk_fnv1a(data, size) : 0;
}

uint32_t GPK_Version(const GPKPack* p)
{
    return p ? p->version : 0;
}

uint32_t GPK_Checksum(const GPKPack* p, uint32_t i)
{
    if (!p || p->version < 2u || i >= p->count)
        return 0;
    uint16_t nlen;
    uint32_t size, off;
    const uint8_t* name = entry_at(p, i, &nlen, &size, &off);
    return rd_u32(name + nlen + 8);
}

int GPK_Verify(const GPKPack* p)
{
    if (!p)
        return -1;
    if (p->version < 2u)
        return 0; /* GPK1: sin checksums que verificar */
    for (uint32_t i = 0; i < p->count; i++) {
        uint16_t nlen;
        uint32_t size, off;
        entry_at(p, i, &nlen, &size, &off);
        const void* d = GPK_Data(p, i);
        if (!d)
            return (int)(i + 1);
        if (gpk_fnv1a(d, size) != GPK_Checksum(p, i))
            return (int)(i + 1);
    }
    return 0;
}
