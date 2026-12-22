#include "gui_sdf.h"

#include <math.h>
#include <stddef.h>

static float gui_sdf_smooth(float a, float b, float x) {
    float t = (x - a) / (b - a);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

static float gui_sdf_clamp01(float x) {
    if (x < 0.0f) return 0.0f;
    if (x > 1.0f) return 1.0f;
    return x;
}

static uint8_t gui_sdf_byte(float x) {
    return (uint8_t)(gui_sdf_clamp01(x) * 255.0f + 0.5f);
}

int GUISdfRaster(uint32_t size, const float color[3], float glowRate,
                 GUISdfFn sdf, void *ctx, uint8_t *outRgba, uint32_t cap) {
    if (size == 0u || size > 256u || !color || !sdf || !outRgba ||
        !isfinite(glowRate) || glowRate <= 0.0f)
        return -1;
    uint64_t need = (uint64_t)size * size * 4u;
    if (need > cap || need > 256u * 256u * 4u) return -1;
    for (uint32_t c = 0; c < 3; c++)
        if (!isfinite(color[c])) return -1;

    float inv = 2.0f / (float)size;
    for (uint32_t py = 0; py < size; py++) {
        for (uint32_t px = 0; px < size; px++) {
            float x = ((float)px + 0.5f) * inv - 1.0f;
            float y = 1.0f - ((float)py + 0.5f) * inv;
            float d = sdf(x, y, ctx);
            if (!isfinite(d)) d = 1.0f;
            float fill = 1.0f - gui_sdf_smooth(-0.01f, 0.03f, d);
            float glow = expf(-fmaxf(d, 0.0f) * glowRate);
            float core = (1.0f - gui_sdf_smooth(-0.045f, 0.005f, d)) * 0.58f;
            float alpha = gui_sdf_clamp01(fill + glow * 0.25f);
            uint8_t *p = outRgba + ((size_t)py * size + px) * 4u;
            for (uint32_t c = 0; c < 3; c++) {
                float v = color[c] * (glow * 0.76f + fill * 0.78f) + core;
                p[c] = gui_sdf_byte(v);
            }
            p[3] = gui_sdf_byte(alpha);
        }
    }
    return 0;
}
