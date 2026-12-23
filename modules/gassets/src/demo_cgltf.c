/* demo_cgltf.c — Demo de carga de modelo glTF/GLB usando cgltf.
 *
 * cgltf es un parser glTF 2.0 single-file en C99.
 * Soporta: .gltf (JSON) y .glb (binario).
 *
 * Compilar (desde modules/gassets/):
 *   gcc -std=c99 -I vendor src/demo_cgltf.c -o build/demo_cgltf -lm
 *
 * Ejecutar:
 *   ./build/demo_cgltf <ruta/a/modelo.gltf|modelo.glb>
 */
#include <stdio.h>
#include <stdlib.h>

#define CGLTF_IMPLEMENTATION
#include "cgltf.h"

int main(int argc, char** argv)
{
    if (argc < 2) {
        printf("Uso: %s <archivo.gltf|archivo.glb>\n", argv[0]);
        return 1;
    }

    const char* path = argv[1];
    printf("=== cgltf glTF/GLB Loader Demo ===\n\n");
    printf("Cargando: %s\n\n", path);

    cgltf_options options = {0};
    cgltf_data* data = NULL;

    cgltf_result result = cgltf_parse_file(&options, path, &data);
    if (result != cgltf_result_success) {
        printf("Error al parsear: %d\n", result);
        return 1;
    }

    /* Cargar buffers externos (para .gltf con archivos .bin externos) */
    result = cgltf_load_buffers(&options, data, path);
    if (result != cgltf_result_success) {
        printf("Advertencia: no se pudieron cargar buffers: %d\n", result);
    }

    printf("Modelo cargado:\n");
    printf("  Meshes:      %zu\n", data->meshes_count);
    printf("  Materials:   %zu\n", data->materials_count);
    printf("  Accessors:   %zu\n", data->accessors_count);
    printf("  Buffers:     %zu\n", data->buffers_count);
    printf("  Images:      %zu\n", data->images_count);
    printf("  Textures:    %zu\n", data->textures_count);
    printf("  Skins:       %zu\n", data->skins_count);
    printf("  Cameras:     %zu\n", data->cameras_count);
    printf("  Lights:      %zu\n", data->lights_count);
    printf("  Animations:  %zu\n\n", data->animations_count);

    /* Listar meshes */
    for (cgltf_size i = 0; i < data->meshes_count; i++) {
        cgltf_mesh* mesh = &data->meshes[i];
        printf("  Mesh[%zu]: %s (%zu primitives)\n",
               i, mesh->name ? mesh->name : "(sin nombre)", mesh->primitives_count);
    }

    /* Listar animaciones */
    if (data->animations_count > 0) {
        printf("\n  Animaciones:\n");
        for (cgltf_size i = 0; i < data->animations_count; i++) {
            cgltf_animation* anim = &data->animations[i];
            printf("    [%zu]: %s (%zu channels)\n",
                   i, anim->name ? anim->name : "(sin nombre)", anim->channels_count);
        }
    }

    /* Validar */
    result = cgltf_validate(data);
    if (result != cgltf_result_success) {
        printf("\nAdvertencia: validación falló: %d\n", result);
    } else {
        printf("\nValidación: OK\n");
    }

    cgltf_free(data);
    printf("\n=== Demo completada ===\n");
    return 0;
}
