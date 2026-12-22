/* demo_gassets — validación de las bases adoptadas para el pipeline de recursos (P-02).
 *
 * REGLA DE ADOPCIÓN (admin 2026-12-15): base externa madura + capa fina amigable.
 * Bases adoptadas (MIT / dominio público, vendored en ../vendor/):
 *   - miniz (zip = formato del contenedor .pak: stdio familiar, herramientas existentes)
 *   - cgltf (glTF = asset de autor; nuestro compilado intermedio se deriva de él)
 *
 * Oráculos:
 *   1. empaquetar 3 payloads en un .pak (zip)      -> 3 entradas, nombres exactos
 *   2. leer de vuelta por nombre y verificar bytes -> contenido íntegro
 *   3. recorte/seek del contenedor (entry offset)  -> lectura directa sin descomprimir
 *   4. parsear un glTF mínimo con cgltf            -> 2 nodos, 1 malla, atributos POSITION
 *   5. error controlado: .pak corrupto             -> fallo detectable, no crash
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "miniz.h"
#define CGLTF_IMPLEMENTATION
#include "cgltf.h"

static int failures = 0;
#define CHECK(cond, msg) do { int _ok = !!(cond); printf("  %s: %s\n", _ok ? "PASS " : "FALLO", msg); if (!_ok) failures++; } while (0)

int main(void) {
    printf("== demo gassets — bases miniz(.pak) + cgltf(glTF) (headless) ==\n");
    const char *PAK = "build/demo.pak";

    /* 1. empaquetar 3 payloads en el contenedor */
    const char *names[3] = { "textures/heroe.tex", "sonidos/paso.wav", "escenas/nivel1.gw" };
    const char *payloads[3] = { "PIXELS-hero-128x128", "RIFFxxxxWAVEfmt-paso", "GWORLD-nivel1{tiles:32x32}" };
    int lens[3] = { 19, 20, 26 };
    mz_zip_archive zip = {0};
    memset(&zip, 0, sizeof zip);
    CHECK(mz_zip_writer_init_file(&zip, PAK, 0), "1a. contenedor .pak inicializado");
    for (int i = 0; i < 3; i++)
        CHECK(mz_zip_writer_add_mem(&zip, names[i], payloads[i], (size_t)lens[i], MZ_DEFAULT_COMPRESSION) != 0, "1b. entrada añadida");
    mz_zip_writer_finalize_archive(&zip);
    mz_zip_writer_end(&zip);

    /* 2. leer de vuelta por nombre */
    mz_zip_archive rz = {0};
    memset(&rz, 0, sizeof rz);
    CHECK(mz_zip_reader_init_file(&rz, PAK, 0), "2a. .pak reabierto");
    int ok_bytes = 1;
    for (int i = 0; i < 3; i++) {
        size_t sz = 0;
        void *data = mz_zip_reader_extract_file_to_heap(&rz, names[i], &sz, 0);
        if (!data || sz != (size_t)lens[i] || memcmp(data, payloads[i], sz) != 0) ok_bytes = 0;
        free(data);
    }
    CHECK(ok_bytes, "2b. los 3 payloads íntegros tras el ciclo empaquetar/leer");

    /* 3. estadísticas del contenedor sin descomprimir */
    CHECK(mz_zip_reader_get_num_files(&rz) == 3, "3a. 3 entradas listadas");
    mz_zip_archive_file_stat st;
    CHECK(mz_zip_reader_file_stat(&rz, 1, &st) && strcmp(st.m_filename, "sonidos/paso.wav") == 0, "3b. entry[1] = sonidos/paso.wav");
    mz_zip_reader_end(&rz);

    /* 4. glTF mínimo parseado con cgltf */
    const char *GLTF = "build/demo.gltf";
    FILE *f = fopen(GLTF, "wb");
    fprintf(f,
        "{\"asset\":{\"version\":\"2.0\"},"
        "\"scenes\":[{\"nodes\":[0,1]}],\"scene\":0,"
        "\"nodes\":[{\"name\":\"heroe\",\"mesh\":0,\"translation\":[1,2,3]},{\"name\":\"sombra\"}],"
        "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0},\"indices\":1}]}],"
        "\"buffers\":[{\"uri\":\"demo.bin\",\"byteLength\":36}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":36}],"
        "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
        "{\"bufferView\":0,\"componentType\":5123,\"count\":3,\"type\":\"SCALAR\"}]}");
    fclose(f);
    cgltf_options opts = {0};
    cgltf_data *gltf = NULL;
    cgltf_result res = cgltf_parse_file(&opts, GLTF, &gltf);
    CHECK(res == cgltf_result_success, "4a. glTF parseado");
    int ok_gltf = gltf &&
        gltf->nodes_count == 2 && strcmp(gltf->nodes[0].name, "heroe") == 0 &&
        gltf->meshes_count == 1 && gltf->meshes[0].primitives_count == 1 &&
        gltf->meshes[0].primitives[0].attributes_count == 1 &&
        gltf->meshes[0].primitives[0].attributes[0].type == cgltf_attribute_type_position &&
        gltf->nodes[0].translation[1] == 2.0f;
    CHECK(ok_gltf, "4b. 2 nodos, 1 malla, atributo POSITION, traducción del nodo");
    cgltf_free(gltf);

    /* 5. contenedor corrupto: fallo detectable */
    FILE *bad = fopen("build/corrupto.pak", "wb");
    fwrite("NO-ES-UN-PAK-1234567890", 1, 23, bad);
    fclose(bad);
    mz_zip_archive bz = {0};
    memset(&bz, 0, sizeof bz);
    int failure_detectado = (mz_zip_reader_init_file(&bz, "build/corrupto.pak", 0) == 0);
    CHECK(failure_detectado, "5. .pak corrupto detectado sin crash");
    if (failure_detectado) mz_zip_reader_end(&bz);

    printf("== resultados: %d fallos ==\n", failures);
    return failures ? 1 : 0;
}
