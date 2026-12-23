/* ganim_cal3d.h — C API para Cal3D (skeletal animation C++).
 *
 * Fachada C puro sobre Cal3D. El backend C++ vive en ganim_cal3d.cpp.
 * El resto del motor solo ve esta API C.
 *
 * Compilar el backend:
 *   g++ -std=c++11 -I vendor/cal3d/include -c src/ganim_cal3d.cpp \
 *       -o build/ganim_cal3d.o
 *
 * Enlazar:
 *   g++ ... build/ganim_cal3d.o vendor/cal3d/lib/libcal3d.a -o app
 */
#ifndef GANIM_CAL3D_H
#define GANIM_CAL3D_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GAN_Cal3DResult {
    GAN_CAL3D_OK = 0,
    GAN_CAL3D_ERR_FILE = -1,
    GAN_CAL3D_ERR_FORMAT = -2,
    GAN_CAL3D_ERR_MISMATCH = -3
} GAN_Cal3DResult;

/* Skeleton (formato XML .xsf) */
int GAN_Cal3D_LoadSkeleton(const char* path);
int GAN_Cal3D_GetBoneCount(void);
const char* GAN_Cal3D_GetBoneName(int index);
void GAN_Cal3D_FreeSkeleton(void);

/* Animation (formato XML .xaf) */
int GAN_Cal3D_LoadAnimation(const char* path);
int GAN_Cal3D_GetTrackCount(void);
float GAN_Cal3D_GetDuration(void);
const char* GAN_Cal3D_GetAnimationName(void);
void GAN_Cal3D_FreeAnimation(void);

/* Validación de compatibilidad skeleton/animación */
bool GAN_Cal3D_Compatible(void);

/* Error último */
const char* GAN_Cal3D_GetLastError(void);

#ifdef __cplusplus
}
#endif

#endif /* GANIM_CAL3D_H */
