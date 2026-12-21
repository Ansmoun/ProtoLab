/* gui_sdf.h — iconos vectoriales SDF con glow neon (C99, sin malloc).
 * El caller provee la distancia firmada y el buffer RGBA8 de salida.
 */
#ifndef GUI_SDF_H
#define GUI_SDF_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef float (*GUISdfFn)(float x, float y, void *ctx);

/* size 1..256; cap >= size*size*4. Devuelve 0 en éxito, -1 en error.
 * No escribe nada si el buffer es insuficiente o los argumentos son
 * inválidos. Mismo SDF + color + glowRate → mismos bytes. */
int GUISdfRaster(uint32_t size, const float color[3], float glowRate,
                 GUISdfFn sdf, void *ctx, uint8_t *outRgba, uint32_t cap);

#ifdef __cplusplus
}
#endif

#endif /* GUI_SDF_H */
