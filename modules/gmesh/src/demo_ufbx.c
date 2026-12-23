/* demo_ufbx.c — Demo de carga de modelo FBX usando ufbx.
 *
 * ufbx es un loader de FBX single-file en C portable.
 * Soporta: mallas, skinning, blend shapes, animaciones, cámaras, luces.
 *
 * Compilar (desde modules/gmesh/):
 *   gcc -std=c99 -I vendor/ufbx src/demo_ufbx.c vendor/ufbx/ufbx.c \
 *       -o build/demo_ufbx -lm
 *
 * Ejecutar:
 *   ./build/demo_ufbx <ruta/a/modelo.fbx>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define UFBX_IMPLEMENTATION
#include "ufbx.h"

int main(int argc, char** argv)
{
    if (argc < 2) {
        printf("Uso: %s <archivo.fbx>\n", argv[0]);
        return 1;
    }

    const char* path = argv[1];
    printf("=== ufbx FBX Loader Demo ===\n\n");
    printf("Cargando: %s\n\n", path);

    ufbx_error error;
    ufbx_scene* scene = ufbx_load_file(path, NULL, &error);
    if (!scene) {
        printf("Error: %s\n", error.description.data);
        return 1;
    }

    printf("Escena cargada:\n");
    printf("  Meshes:      %zu\n", scene->meshes.count);
    printf("  Nodes:       %zu\n", scene->nodes.count);
    printf("  Materials:   %zu\n", scene->materials.count);
    printf("  Textures:    %zu\n", scene->textures.count);
    printf("  Animaciones: %zu\n", scene->anim_stacks.count);
    printf("  Skins:       %zu\n", scene->skin_deformers.count);
    printf("  Cameras:     %zu\n", scene->cameras.count);
    printf("  Lights:      %zu\n", scene->lights.count);
    printf("\n");

    /* Listar meshes */
    for (size_t i = 0; i < scene->meshes.count; i++) {
        ufbx_mesh* mesh = scene->meshes.data[i];
        printf("  Mesh[%zu]: %s\n", i, mesh->name.data);
        printf("    Vertices: %zu, Triángulos: %zu\n",
               mesh->num_vertices, mesh->num_triangles);
        printf("    Tiene UVs: %s, Tiene normales: %s\n",
               mesh->vertex_uv.exists ? "sí" : "no",
               mesh->vertex_normal.exists ? "sí" : "no");
    }

    /* Listar animaciones */
    if (scene->anim_stacks.count > 0) {
        printf("\n  Animaciones:\n");
        for (size_t i = 0; i < scene->anim_stacks.count; i++) {
            ufbx_anim_stack* stack = scene->anim_stacks.data[i];
            double dur = stack->time_end - stack->time_begin;
            printf("    [%zu]: %s (%.2f s)\n",
                   i, stack->name.data, dur);
        }
    }

    ufbx_free_scene(scene);
    printf("\n=== Demo completada ===\n");
    return 0;
}
