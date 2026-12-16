/* pack_tool — empaquetador y verificador de .gpk (herramienta, POSIX).
 * Uso:
 *   pack_tool <directorio> <salida.gpk>      empaqueta (GPK2, FNV-1a)
 *   pack_tool verify <paquete.gpk>           verifica integridad íntegra
 * Aplana rutas: assets/img/x.png -> assets_img_x.png (como el remap de
 * Godot, pero plano). Recursivo. Orden determinista (el builder ordena). */
#include "gpack.h"

#include <dirent.h>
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

int main(int argc, char** argv)
{
    if (argc == 3 && strcmp(argv[1], "verify") == 0)
        return verify_pack(argv[2]);
    if (argc != 3) {
        fprintf(stderr, "uso: %s <directorio> <salida.gpk> | %s verify <paquete.gpk>\n",
                argv[0], argv[0]);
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
