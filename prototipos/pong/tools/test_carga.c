/* test_carga — M2-3 (S5): test de carga del paquete jugable.
 *
 * Monta el .gpk exportado por pack_tool (gpack, GPK2) y verifica CADA
 * entrada byte a byte contra el fichero original en assets/: tamaño,
 * memcmp completo y FNV-1a calculado por nuestro lado (cruce doble con
 * la integridad interna del formato). Sale 0 solo si TODO coincide.
 *
 * Uso: test_carga <paquete.gpk> <directorio-assets>
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>

#include "gpack.h"

static uint64_t fnv1a(const unsigned char* b, size_t n) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (size_t i = 0; i < n; i++) {
        h ^= b[i];
        h *= 0x100000001b3ull;
    }
    return h;
}

static unsigned char* lee_fichero(const char* path, size_t* out_n) {
    struct stat st;
    if (stat(path, &st) != 0) return NULL;
    unsigned char* buf = malloc((size_t)st.st_size);
    if (!buf) return NULL;
    FILE* f = fopen(path, "rb");
    if (!f) { free(buf); return NULL; }
    size_t n = fread(buf, 1, (size_t)st.st_size, f);
    fclose(f);
    if (n != (size_t)st.st_size) { free(buf); return NULL; }
    *out_n = n;
    return buf;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "uso: %s <paquete.gpk> <dir-assets>\n", argv[0]);
        return 2;
    }
    size_t pk_n = 0;
    unsigned char* pk = lee_fichero(argv[1], &pk_n);
    if (!pk) { fprintf(stderr, "no leo el paquete %s\n", argv[1]); return 2; }

    GPKPack* p = GPK_Mount(pk, (uint32_t)pk_n);
    if (!p) { fprintf(stderr, "GPK_Mount fallo\n"); return 2; }

    uint32_t n = GPK_Count(p);
    uint32_t ok = 0;
    uint64_t bytes = 0;
    for (uint32_t i = 0; i < n; i++) {
        char nombre[256];
        uint32_t nl = GPK_NameLen(p, i);
        if (nl >= sizeof nombre) continue;
        memcpy(nombre, GPK_Name(p, i), nl);
        nombre[nl] = '\0';

        char ruta[512];
        snprintf(ruta, sizeof ruta, "%s/%s", argv[2], nombre);
        size_t dn = 0;
        unsigned char* disk = lee_fichero(ruta, &dn);
        if (!disk) {
            printf("FALLO: %s no esta en el directorio de origen\n", nombre);
            continue;
        }
        uint32_t pn = GPK_Size(p, i);
        const void* pd = GPK_Data(p, i);
        int igual = (pn == (uint32_t)dn) &&
                    memcmp(pd, disk, dn) == 0 &&
                    fnv1a((const unsigned char*)pd, pn) ==
                        fnv1a(disk, dn);
        if (igual) {
            ok++;
            bytes += dn;
        } else {
            printf("FALLO: %s difiere del original\n", nombre);
        }
        free(disk);
    }

    printf("gexport: %u/%u entradas verificadas byte a byte (%llu bytes, "
           "paquete %zu)\n",
           ok, n, (unsigned long long)bytes, pk_n);
    GPK_Unmount(p);
    free(pk);
    return (ok == n && n > 0) ? 0 : 1;
}
