/* pack_tool — empaquetador de directorios a .gpk (herramienta, POSIX).
 * Uso: pack_tool <directorio> <salida.gpk>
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

int main(int argc, char** argv)
{
    if (argc != 3) {
        fprintf(stderr, "uso: %s <directorio> <salida.gpk>\n", argv[0]);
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
    printf("%s -> %s: %s (%u bytes)\n", argv[1], argv[2], GPK_StrError(rc),
           GPKB_TotalSize(b));
    GPKB_Free(b);
    return (rc == 0) ? 0 : 1;
}
