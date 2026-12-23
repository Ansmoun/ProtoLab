/* demo_tinyobj.c — Demo de carga de modelo OBJ usando tinyobjloader-c.
 *
 * tinyobjloader-c es un loader OBJ header-only en C99 puro.
 * Soporta: vértices, normales, texcoords, caras, materiales (.mtl).
 *
 * Compilar (desde modules/gmesh/):
 *   gcc -std=c99 -I vendor/tinyobjloader-c src/demo_tinyobj.c \
 *       -o build/demo_tinyobj -lm
 *
 * Ejecutar:
 *   ./build/demo_tinyobj <ruta/a/modelo.obj>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TINYOBJ_LOADER_C_IMPLEMENTATION
#include "tinyobj_loader_c.h"

/* Callback para leer archivos (OBJ y MTL) */
static void file_reader(void* ctx, const char* filename, int is_mtl,
                        const char* obj_filename, char** buf, size_t* len) {
    (void)ctx; (void)is_mtl; (void)obj_filename;
    FILE* f = fopen(filename, "rb");
    if (!f) { *buf = NULL; *len = 0; return; }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    *buf = (char*)malloc(size);
    *len = fread(*buf, 1, size, f);
    fclose(f);
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        printf("Uso: %s <archivo.obj>\n", argv[0]);
        return 1;
    }

    const char* path = argv[1];
    printf("=== tinyobjloader-c OBJ Loader Demo ===\n\n");
    printf("Cargando: %s\n\n", path);

    tinyobj_attrib_t attrib;
    tinyobj_attrib_init(&attrib);

    tinyobj_shape_t* shapes = NULL;
    size_t num_shapes = 0;
    tinyobj_material_t* materials = NULL;
    size_t num_materials = 0;

    int ret = tinyobj_parse_obj(&attrib, &shapes, &num_shapes,
                                 &materials, &num_materials,
                                 path, file_reader, NULL,
                                 TINYOBJ_FLAG_TRIANGULATE);
    if (ret != TINYOBJ_SUCCESS) {
        printf("Error: código %d\n", ret);
        return 1;
    }

    printf("Modelo cargado:\n");
    printf("  Vértices:    %u\n", attrib.num_vertices);
    printf("  Normales:    %u\n", attrib.num_normals);
    printf("  Texcoords:   %u\n", attrib.num_texcoords);
    printf("  Caras:       %u\n", attrib.num_faces);
    printf("  Shapes:      %zu\n", num_shapes);
    printf("  Materiales:  %zu\n\n", num_materials);

    /* Listar shapes */
    for (size_t i = 0; i < num_shapes; i++) {
        printf("  Shape[%zu]: %s (offset=%u, len=%u)\n",
               i, shapes[i].name ? shapes[i].name : "(sin nombre)",
               shapes[i].face_offset, shapes[i].length);
    }

    /* Listar materiales */
    if (num_materials > 0) {
        printf("\n  Materiales:\n");
        for (size_t i = 0; i < num_materials; i++) {
            printf("    [%zu]: %s\n", i,
                   materials[i].name ? materials[i].name : "(sin nombre)");
            printf("        diffuse: (%.2f, %.2f, %.2f)\n",
                   materials[i].diffuse[0], materials[i].diffuse[1],
                   materials[i].diffuse[2]);
        }
    }

    tinyobj_attrib_free(&attrib);
    tinyobj_shapes_free(shapes, num_shapes);
    tinyobj_materials_free(materials, num_materials);

    printf("\n=== Demo completada ===\n");
    return 0;
}
