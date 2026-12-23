#include "../../modules/gmesh/src/gmesh.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void* read_asset(const char* name, size_t* out_size)
{
    const char* prefixes[] = { "", "../../" };
    char path[512];
    for (size_t i = 0; i < sizeof(prefixes) / sizeof(prefixes[0]); i++) {
        snprintf(path, sizeof(path), "%sprototypes/fps/assets/%s", prefixes[i], name);
        FILE* f = fopen(path, "rb");
        if (!f) continue;
        void* data = NULL;
        size_t size = 0;
        if (fseek(f, 0, SEEK_END) == 0) {
            long length = ftell(f);
            if (length > 0 && fseek(f, 0, SEEK_SET) == 0) {
                data = malloc((size_t)length);
                if (data && fread(data, 1, (size_t)length, f) == (size_t)length)
                    size = (size_t)length;
                else {
                    free(data);
                    data = NULL;
                }
            }
        }
        fclose(f);
        if (data) {
            *out_size = size;
            return data;
        }
    }
    return NULL;
}

static int check_loaded_asset(const char* name, int min_textures)
{
    size_t size = 0;
    void* data = read_asset(name, &size);
    if (!data) {
        fprintf(stderr, "no se pudo leer %s\n", name);
        return 0;
    }

    int id = GME_MeshCreate(name);
    int ok = id >= 0 && GME_LoadGLB(id, 0, data, size) == GME_OK;
    free(data);
    if (!ok) {
        fprintf(stderr, "GME_LoadGLB(%s): %s\n", name, GME_GetError());
        if (id >= 0) GME_MeshDestroy(id);
        return 0;
    }

    const GMELodInfo* info = GME_GetLODInfo(id, 0);
    int range_count = GME_GetMaterialRangeCount(id, 0);
    int material_count = GME_GetMaterialCount(id, 0);
    int texture_count = GME_GetTextureCount(id, 0);
    const GME_MaterialRange* ranges = GME_GetMaterialRanges(id, 0);
    printf("%s: ranges=%d materials=%d textures=%d verts=%u indices=%u\n",
           name, range_count, material_count, texture_count,
           info ? info->vertCount : 0, info ? info->indexCount : 0);
    if (!info || range_count < 2 || texture_count < min_textures ||
        material_count < min_textures || !ranges) ok = 0;

    uint32_t covered = 0;
    for (int i = 0; ok && i < range_count; i++) {
        const GME_MaterialRange* range = &ranges[i];
        if (range->index_start < 0 || range->index_count <= 0 ||
            (uint32_t)range->index_start + (uint32_t)range->index_count > info->indexCount ||
            range->material_id >= material_count || range->material_id < -1) {
            ok = 0;
            break;
        }
        covered += (uint32_t)range->index_count;
        int texture_id = range->material_id >= 0
            ? GME_GetMaterialTexture(id, 0, range->material_id) : -1;
        if (texture_id >= texture_count || texture_id < -1) ok = 0;
    }
    if (!info || covered != info->indexCount) ok = 0;

    for (int i = 0; ok && i < texture_count; i++) {
        const GME_Texture* texture = GME_GetTexture(id, 0, i);
        if (!texture || !texture->rgba8 || texture->width <= 0 || texture->height <= 0)
            ok = 0;
    }
    if (!ok) fprintf(stderr, "validacion de metadatos falló para %s\n", name);
    GME_MeshDestroy(id);
    return ok;
}

int main(void)
{
    if (GME_Init() != GME_OK) return 1;
    int ok = check_loaded_asset("weapon_ak47.glb", 2) &&
             check_loaded_asset("props_barriles_cajas.glb", 4);
    GME_Shutdown();
    if (!ok) return 1;
    puts("gmesh textures: PASS");
    return 0;
}
