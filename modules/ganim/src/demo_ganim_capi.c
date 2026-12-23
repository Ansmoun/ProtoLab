/* demo_ganim_capi.c — Demo de la fachada C para ozz/Cal3D.
 *
 * Este demo es C puro. No incluye ningún header C++.
 * Los backends ozz/Cal3D están detrás de ganim_ozz.h y ganim_cal3d.h.
 *
 * Compilar (desde modules/ganim/):
 *   # Backend ozz (C++)
 *   g++ -std=c++17 -I vendor/ozz/include -c src/ganim_ozz.cpp -o build/ganim_ozz.o
 *   # Backend Cal3D (C++)
 *   g++ -std=c++11 -I vendor/cal3d/include -c src/ganim_cal3d.cpp -o build/ganim_cal3d.o
 *   # Demo C (se enlaza con g++ porque los backends son C++)
 *   g++ -std=c++11 -I src demo_ganim_capi.c build/ganim_ozz.o build/ganim_cal3d.o \
 *       vendor/ozz/lib/libozz_animation_r.a vendor/ozz/lib/libozz_base_r.a \
 *       vendor/cal3d/lib/libcal3d.a -o build/demo_ganim_capi
 *
 * Ejecutar:
 *   ./build/demo_ganim_capi <skeleton.ozz> <anim.ozz> <skeleton.xsf> <anim.xaf>
 */
#include <stdio.h>
#include <stdbool.h>

#include "ganim_ozz.h"
#include "ganim_cal3d.h"

int main(int argc, char** argv)
{
    if (argc < 5) {
        printf("Uso: %s <skeleton.ozz> <anim.ozz> <skeleton.xsf> <anim.xaf>\n", argv[0]);
        return 1;
    }

    printf("=== ganim C API Demo (fachada sobre ozz/Cal3D) ===\n\n");

    /* --- ozz-animation --- */
    printf("--- ozz-animation (vía ganim_ozz.h) ---\n");
    int ret = GAN_Ozz_LoadSkeleton(argv[1]);
    if (ret != GAN_OZZ_OK) {
        printf("Error cargando skeleton ozz: %s\n", GAN_Ozz_GetLastError());
        return 1;
    }
    printf("Skeleton ozz: %d bones\n", GAN_Ozz_GetBoneCount());
    for (int i = 0; i < GAN_Ozz_GetBoneCount() && i < 5; i++) {
        printf("  [%d]: %s (parent: %d)\n", i,
               GAN_Ozz_GetBoneName(i), GAN_Ozz_GetBoneParent(i));
    }
    if (GAN_Ozz_GetBoneCount() > 5) printf("  ... (%d más)\n", GAN_Ozz_GetBoneCount() - 5);

    ret = GAN_Ozz_LoadAnimation(argv[2]);
    if (ret != GAN_OZZ_OK) {
        printf("Error cargando animación ozz: %s\n", GAN_Ozz_GetLastError());
        return 1;
    }
    printf("Animación ozz: %d tracks, duración=%.3f s\n",
           GAN_Ozz_GetTrackCount(), GAN_Ozz_GetDuration());
    printf("Compatibilidad ozz: %s\n",
           GAN_Ozz_Compatible() ? "OK" : "MISMATCH");
    printf("\n");

    GAN_Ozz_FreeSkeleton();
    GAN_Ozz_FreeAnimation();

    /* --- Cal3D --- */
    printf("--- Cal3D (vía ganim_cal3d.h) ---\n");
    ret = GAN_Cal3D_LoadSkeleton(argv[3]);
    if (ret != GAN_CAL3D_OK) {
        printf("Error cargando skeleton Cal3D: %s\n", GAN_Cal3D_GetLastError());
        return 1;
    }
    printf("Skeleton Cal3D: %d bones\n", GAN_Cal3D_GetBoneCount());
    for (int i = 0; i < GAN_Cal3D_GetBoneCount() && i < 5; i++) {
        printf("  [%d]: %s\n", i, GAN_Cal3D_GetBoneName(i));
    }
    if (GAN_Cal3D_GetBoneCount() > 5) printf("  ... (%d más)\n", GAN_Cal3D_GetBoneCount() - 5);

    ret = GAN_Cal3D_LoadAnimation(argv[4]);
    if (ret != GAN_CAL3D_OK) {
        printf("Error cargando animación Cal3D: %s\n", GAN_Cal3D_GetLastError());
        return 1;
    }
    printf("Animación Cal3D: %s, %d tracks, duración=%.3f s\n",
           GAN_Cal3D_GetAnimationName(), GAN_Cal3D_GetTrackCount(),
           GAN_Cal3D_GetDuration());
    printf("Compatibilidad Cal3D: %s\n",
           GAN_Cal3D_Compatible() ? "OK" : "MISMATCH");
    printf("\n");

    GAN_Cal3D_FreeSkeleton();
    GAN_Cal3D_FreeAnimation();

    printf("=== Demo completada ===\n");
    return 0;
}
