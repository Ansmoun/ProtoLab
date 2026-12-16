/* gen_golden_gtld.c — genera el blob de referencia GTLD1 (determinista).
 * Uso: gen_golden_gtld <salida.bin>                                    */
#include "gtiles.h"

#include <stdio.h>

int main(int argc, char** argv)
{
    if (argc != 2) {
        fprintf(stderr, "uso: %s <salida.bin>\n", argv[0]);
        return 1;
    }
    GTLWorld* w = GTL_New(&(GTLConfig){ .mapW = 20, .mapH = 20,
        .layerCount = 2, .texId = 3, .tileW = 8, .tileH = 8,
        .margin = 0, .spacing = 0, .atlasW = 32, .atlasH = 32 });
    if (!w)
        return 1;
    uint16_t tA = GTL_AddTile(w, 0, 0);
    uint16_t tB = GTL_AddTile(w, 1, 0);
    uint16_t tC = GTL_AddTile(w, 2, 1);
    GTL_SetSolid(w, tA, true, false);
    GTL_SetSolid(w, tB, true, true);
    const uint16_t frames[2] = { tC, tA };
    GTL_SetAnim(w, tC, 4.0f, frames, 2);
    GTL_Fill(w, 0, 0, 15, 19, 15, tA, 0);
    GTL_Fill(w, 1, 2, 10, 12, 10, tB, GTL_FLIP_V);
    GTL_SetTile(w, 0, 7, 7, tC, GTL_ROT90);
    static uint8_t blob[16384];
    uint32_t tam = 0;
    if (GTL_Save(w, blob, sizeof(blob), &tam) != 0) {
        fprintf(stderr, "GTL_Save fallo\n");
        return 1;
    }
    FILE* f = fopen(argv[1], "wb");
    if (!f) {
        fprintf(stderr, "no puedo escribir %s\n", argv[1]);
        return 1;
    }
    fwrite(blob, 1, tam, f);
    fclose(f);
    printf("golden GTLD1: %u bytes -> %s\n", (unsigned)tam, argv[1]);
    GTL_Free(w);
    return 0;
}
