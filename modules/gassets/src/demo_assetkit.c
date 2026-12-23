/* demo_assetkit.c — Demo de carga de modelos usando AssetKit.
 *
 * AssetKit es una librería C para importación/exportación de assets 3D.
 * Soporta: glTF 2.0, GLB, COLLADA, OBJ, STL, PLY, 3MF, X3D, USD, Alembic.
 *
 * Compilar (desde modules/gassets/):
 *   gcc -std=c11 -I vendor/assetkit/include src/demo_assetkit.c \
 *       -L vendor/assetkit/lib -lassetkit -o build/demo_assetkit \
 *       -Wl,-rpath,$(pwd)/vendor/assetkit/lib
 *
 * Ejecutar:
 *   ./build/demo_assetkit <ruta/a/modelo>
 */
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>

#include <ak/assetkit.h>
#include <ak/instance.h>

static void print_node_tree(AkNode *node, unsigned depth) {
    while (node) {
        for (unsigned i = 0; i < depth; i++) printf("  ");
        uint32_t geom_count = 0;
        for (AkInstanceGeometry *g = node->geometry; g; g = (AkInstanceGeometry *)g->base.next)
            geom_count++;
        printf("node: %s geometries=%u\n",
               ak_nameOrUnnamed(node->name), geom_count);
        if (node->chld) print_node_tree(node->chld, depth + 1);
        node = node->next;
    }
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        printf("Uso: %s <archivo_modelo>\n", argv[0]);
        return 1;
    }

    const char* path = argv[1];
    printf("=== AssetKit Demo ===\n\n");
    printf("Cargando: %s\n\n", path);

    AkDoc* doc = NULL;
    AkResult result = ak_load(&doc, path, AK_FILE_TYPE_AUTO);
    if (result != AK_OK || !doc) {
        printf("Error: resultado=%d\n", result);
        return 1;
    }

    printf("Documento cargado:\n");
    printf("  Scenes:      %u\n", doc->lib.scenes.count);
    printf("  Nodes:       %u\n", doc->lib.nodes.count);
    printf("  Cameras:     %u\n", doc->lib.cameras.count);
    printf("  Lights:      %u\n", doc->lib.lights.count);
    printf("  Materials:   %u\n", doc->lib.materials.count);
    printf("  Animations:  %u\n", doc->lib.animations.count);
    printf("  Total anims: %zu\n\n", ak_animationsCount(doc));

    /* Listar scenes */
    if (doc->lib.scenes.count > 0) {
        printf("  Escenas:\n");
        uint64_t idx = 0;
        for (AkScene* s = doc->lib.scenes.first; s; s = s->next, idx++) {
            printf("    [%" PRIu64 "]: %s%s\n", idx,
                   ak_nameOrUnnamed(s->name),
                   s == doc->scene ? " (activa)" : "");
        }
        printf("\n  Árbol de nodos (scene activa):\n");
        print_node_tree(ak_sceneRoots(doc->scene), 1);
    }

    /* Listar materiales */
    if (doc->lib.materials.count > 0) {
        printf("\n  Materiales:\n");
        uint64_t idx = 0;
        for (AkMaterial* m = doc->lib.materials.first; m; m = m->next, idx++) {
            printf("    [%" PRIu64 "]: %s\n", idx, ak_nameOrUnnamed(m->name));
        }
    }

    ak_free(doc);
    printf("\n=== Demo completada ===\n");
    return 0;
}
