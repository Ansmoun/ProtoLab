/* ganim_ozz.h — C API para ozz-animation (skeletal animation C++17).
 *
 * Fachada C puro sobre ozz-animation. El backend C++ vive en ganim_ozz.cpp.
 * El resto del motor solo ve esta API C.
 *
 * Compilar el backend:
 *   g++ -std=c++17 -I vendor/ozz/include -c src/ganim_ozz.cpp \
 *       -o build/ganim_ozz.o
 *
 * Enlazar:
 *   g++ ... build/ganim_ozz.o vendor/ozz/lib/libozz_animation_r.a \
 *       vendor/ozz/lib/libozz_base_r.a -o app
 */
#ifndef GANIM_OZZ_H
#define GANIM_OZZ_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GAN_OzzResult {
    GAN_OZZ_OK = 0,
    GAN_OZZ_ERR_FILE = -1,
    GAN_OZZ_ERR_FORMAT = -2,
    GAN_OZZ_ERR_MISMATCH = -3
} GAN_OzzResult;

/* Skeleton */
int GAN_Ozz_LoadSkeleton(const char* path);
int GAN_Ozz_GetBoneCount(void);
const char* GAN_Ozz_GetBoneName(int index);
int GAN_Ozz_GetBoneParent(int index);
void GAN_Ozz_FreeSkeleton(void);

/* Animation */
int GAN_Ozz_LoadAnimation(const char* path);
int GAN_Ozz_GetTrackCount(void);
float GAN_Ozz_GetDuration(void);
void GAN_Ozz_FreeAnimation(void);

/* Validación de compatibilidad skeleton/animación */
bool GAN_Ozz_Compatible(void);

/* Error último */
const char* GAN_Ozz_GetLastError(void);

#ifdef __cplusplus
}
#endif

#endif /* GANIM_OZZ_H */
