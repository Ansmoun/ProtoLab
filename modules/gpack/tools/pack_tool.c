/* pack_tool — empaquetador y verificador de .gpk (herramienta, POSIX).
 * Uso:
 *   pack_tool <directorio> <salida.gpk>      empaqueta (GPK2, FNV-1a)
 *   pack_tool verify <paquete.gpk>           verifica integridad íntegra
 *   pack_tool extract <paquete.gpk> <dir>    vuelca las entradas a disco
 *   pack_tool list <paquete.gpk>             lista entradas (índice/tamaño)
 *   pack_tool manifest <p.gpk> <salida.txt>  manifiesto (índice/tamaño/FNV)
 *   pack_tool up2 <p.gpk> <salida.gpk>       reescribe GPK1 como GPK2
 * Aplana rutas: assets/img/x.png -> assets_img_x.png (como el remap de
 * Godot, pero plano). Recursivo. Orden determinista (el builder ordena). */
#include "gpack.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int add_dir(GPKBuilder* b, const char* path, const char* prefix)
{
    DIR* d = opendir(path);
    if (!d)
        return -1;
    struct dirent* de;
    while ((de = readdir(d)) != NULL) {
        if (de->d_name[0] == '.')
            continue;
        char full[1024];
        snprintf(full, sizeof(full), "%s/%s", path, de->d_name);
        struct stat st;
        if (stat(full, &st) != 0)
            continue;
        /* nombre plano relativo: sub_archivo.ext ('/' -> '_')             */
        char flat[512];
        if (prefix[0])
            snprintf(flat, sizeof(flat), "%s_%s", prefix, de->d_name);
        else
            snprintf(flat, sizeof(flat), "%s", de->d_name);
        if (S_ISDIR(st.st_mode)) {
            add_dir(b, full, flat);
            continue;
        }
        FILE* f = fopen(full, "rb");
        if (!f)
            continue;
        static uint8_t buf[4 * 1024 * 1024];
        size_t n = fread(buf, 1, sizeof(buf), f);
        fclose(f);
        GPKB_Add(b, flat, buf, (uint32_t)n);
    }
    closedir(d);
    return 0;
}

static int verify_pack(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "no puedo leer %s\n", path);
        return 1;
    }
    static uint8_t buf[64 * 1024 * 1024];
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    GPKPack* p = GPK_Mount(buf, (uint32_t)n);
    if (!p) {
        fprintf(stderr, "%s: cabecera inválida o truncado\n", path);
        return 1;
    }
    uint32_t ver = GPK_Version(p);
    printf("%s: GPK%u, %u entradas\n", path, (unsigned)ver,
           (unsigned)GPK_Count(p));
    int v = GPK_Verify(p);
    if (ver >= 2 && v != 0) {
        fprintf(stderr, "%s: ENTRADA CORRUPTA #%d\n", path, v - 1);
        GPK_Unmount(p);
        return 1;
    }
    printf("%s: %s\n", path,
           ver >= 2 ? "íntegro (FNV-1a verificado por entrada)"
                    : "íntegro (GPK1 sin checksums que verificar)");
    GPK_Unmount(p);
    return 0;
}

static int up2_pack(const char* path, const char* outpath)
{
    FILE* f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "no puedo leer %s\n", path);
        return 1;
    }
    static uint8_t buf[64 * 1024 * 1024];
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    GPKPack* p = GPK_Mount(buf, (uint32_t)n);
    if (!p) {
        fprintf(stderr, "%s: cabecera inválida o truncado\n", path);
        return 1;
    }
    uint32_t ver = GPK_Version(p);
    if (ver >= 2) {
        fprintf(stderr, "%s: ya es GPK%u (nada que hacer)\n", path,
                (unsigned)ver);
        GPK_Unmount(p);
        return 1;
    }
    GPKBuilder* b = GPKB_New();
    uint32_t count = GPK_Count(p);
    for (uint32_t i = 0; i < count; i++) {
        char nm[1024];
        uint32_t nl = GPK_NameLen(p, i);
        if (nl >= sizeof(nm)) {
            fprintf(stderr, "nombre demasiado largo: #%u\n", i);
            GPKB_Free(b);
            GPK_Unmount(p);
            return 1;
        }
        memcpy(nm, GPK_Name(p, i), nl);
        nm[nl] = '\0';
        if (GPKB_Add(b, nm, GPK_Data(p, i), GPK_Size(p, i)) != 0) {
            fprintf(stderr, "no puedo añadir %s\n", nm);
            GPKB_Free(b);
            GPK_Unmount(p);
            return 1;
        }
    }
    FILE* o = fopen(outpath, "wb");
    if (!o) {
        fprintf(stderr, "no puedo escribir %s\n", outpath);
        GPKB_Free(b);
        GPK_Unmount(p);
        return 1;
    }
    int rc = GPKB_Write(b, o);
    fclose(o);
    printf("%s -> %s: %s (%u entradas, ahora GPK2 con FNV-1a)\n", path,
           outpath, GPK_StrError(rc), (unsigned)count);
    GPKB_Free(b);
    GPK_Unmount(p);
    return (rc == 0) ? 0 : 1;
}

static int list_pack(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "no puedo leer %s\n", path);
        return 1;
    }
    static uint8_t buf[64 * 1024 * 1024];
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    GPKPack* p = GPK_Mount(buf, (uint32_t)n);
    if (!p) {
        fprintf(stderr, "%s: cabecera inválida o truncado\n", path);
        return 1;
    }
    uint32_t count = GPK_Count(p);
    uint64_t total = 0;
    printf("%s: GPK%u, %u entradas\n", path, (unsigned)GPK_Version(p),
           (unsigned)count);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t sz = GPK_Size(p, i);
        total += sz;
        printf("[%u] %8u  %.*s\n", (unsigned)i, (unsigned)sz,
               (int)GPK_NameLen(p, i), GPK_Name(p, i));
    }
    printf("total: %llu bytes en %u entradas\n",
           (unsigned long long)total, (unsigned)count);
    GPK_Unmount(p);
    return 0;
}

static int extract_pack(const char* path, const char* destdir)
{
    FILE* f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "no puedo leer %s\n", path);
        return 1;
    }
    static uint8_t buf[64 * 1024 * 1024];
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    GPKPack* p = GPK_Mount(buf, (uint32_t)n);
    if (!p) {
        fprintf(stderr, "%s: cabecera inválida o truncado\n", path);
        return 1;
    }
    uint32_t ver = GPK_Version(p);
    int v = GPK_Verify(p);
    if (ver >= 2 && v != 0) {
        fprintf(stderr, "%s: ENTRADA CORRUPTA #%d (no extraigo)\n", path, v - 1);
        GPK_Unmount(p);
        return 1;
    }
    if (mkdir(destdir, 0777) != 0 && errno != EEXIST) {
        fprintf(stderr, "no puedo crear %s\n", destdir);
        GPK_Unmount(p);
        return 1;
    }
    uint32_t ok = 0;
    for (uint32_t i = 0; i < GPK_Count(p); i++) {
        char full[1024];
        uint32_t nl = GPK_NameLen(p, i);
        if (nl >= sizeof(full) - sizeof(destdir) - 2) {
            fprintf(stderr, "nombre demasiado largo: #%u\n", i);
            continue;
        }
        snprintf(full, sizeof(full), "%s/%.*s", destdir, (int)nl,
                 GPK_Name(p, i));
        FILE* o = fopen(full, "wb");
        if (!o) {
            fprintf(stderr, "no puedo escribir %s\n", full);
            continue;
        }
        uint32_t sz = GPK_Size(p, i);
        fwrite(GPK_Data(p, i), 1, sz, o);
        fclose(o);
        ok++;
    }
    uint32_t total = GPK_Count(p);
    printf("%s -> %s: %u/%u entradas extraídas (%s)\n", path, destdir,
           (unsigned)ok, (unsigned)total,
           ver >= 2 ? "GPK2 íntegro" : "GPK1");
    GPK_Unmount(p);
    return (ok == total) ? 0 : 1;
}

/* manifiesto determinista: por entrada índice, tamaño, FNV-1a hex y
 * nombre plano; cabecera con versión, nº de entradas y bytes de datos. */
static int manifest_pack(const char* path, const char* outpath)
{
    FILE* f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "no puedo leer %s\n", path);
        return 1;
    }
    static uint8_t buf[64 * 1024 * 1024];
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    GPKPack* p = GPK_Mount(buf, (uint32_t)n);
    if (!p) {
        fprintf(stderr, "%s: cabecera inválida o truncado\n", path);
        return 1;
    }
    FILE* o = fopen(outpath, "w");
    if (!o) {
        fprintf(stderr, "no puedo escribir %s\n", outpath);
        GPK_Unmount(p);
        return 1;
    }
    uint32_t count = GPK_Count(p);
    uint64_t total = 0;
    for (uint32_t i = 0; i < count; i++)
        total += GPK_Size(p, i);
    fprintf(o, "GPK%u %u entradas %llu bytes de datos\n",
            (unsigned)GPK_Version(p), (unsigned)count,
            (unsigned long long)total);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t fnv = (GPK_Version(p) >= 2) ? GPK_Checksum(p, i) : 0;
        fprintf(o, "[%u] %8u %08x %.*s\n", (unsigned)i,
                (unsigned)GPK_Size(p, i), (unsigned)fnv,
                (int)GPK_NameLen(p, i), GPK_Name(p, i));
    }
    fclose(o);
    printf("%s -> %s: manifiesto de %u entradas (%llu bytes)\n", path,
           outpath, (unsigned)count, (unsigned long long)total);
    GPK_Unmount(p);
    return 0;
}

int main(int argc, char** argv)
{
    if (argc == 3 && strcmp(argv[1], "list") == 0)
        return list_pack(argv[2]);
    if (argc == 4 && strcmp(argv[1], "up2") == 0)
        return up2_pack(argv[2], argv[3]);
    if (argc == 4 && strcmp(argv[1], "extract") == 0)
        return extract_pack(argv[2], argv[3]);
    if (argc == 4 && strcmp(argv[1], "manifest") == 0)
        return manifest_pack(argv[2], argv[3]);
    if (argc == 3 && strcmp(argv[1], "verify") == 0)
        return verify_pack(argv[2]);
    if (argc != 3) {
        fprintf(stderr, "uso: %s <dir> <salida.gpk> | %s verify <p.gpk> | %s extract <p.gpk> <dir> | %s list <p.gpk> | %s manifest <p.gpk> <salida.txt>\n",
                argv[0], argv[0], argv[0], argv[0], argv[0]);
        return 1;
    }
    GPKBuilder* b = GPKB_New();
    if (add_dir(b, argv[1], "") != 0) {
        fprintf(stderr, "no puedo leer %s\n", argv[1]);
        return 1;
    }
    FILE* out = fopen(argv[2], "wb");
    if (!out) {
        fprintf(stderr, "no puedo escribir %s\n", argv[2]);
        return 1;
    }
    int rc = GPKB_Write(b, out);
    fclose(out);
    printf("%s -> %s: %s (%u bytes, GPK2)\n", argv[1], argv[2],
           GPK_StrError(rc), GPKB_TotalSize(b));
    GPKB_Free(b);
    return (rc == 0) ? 0 : 1;
}
