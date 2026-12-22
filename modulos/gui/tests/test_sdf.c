#include "gui_sdf.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int g_pass, g_fail;

#define CHECK(cond) do { \
    if (cond) g_pass++; \
    else { g_fail++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
} while (0)

static float circle_sdf(float x, float y, void *ctx) {
    float r = ctx ? *(const float *)ctx : 0.6f;
    return sqrtf(x * x + y * y) - r;
}

int main(void) {
    enum { SIZE = 32, BYTES = SIZE * SIZE * 4 };
    static uint8_t a[BYTES], b[BYTES];
    float color[3] = { 0.2f, 0.9f, 1.0f };
    float radius = 0.6f;

    CHECK(GUISdfRaster(SIZE, color, 7.2f, circle_sdf, &radius, a, sizeof a) == 0);
    CHECK(GUISdfRaster(SIZE, color, 7.2f, circle_sdf, &radius, b, sizeof b) == 0);
    CHECK(memcmp(a, b, sizeof a) == 0);
    CHECK(a[(16 * SIZE + 16) * 4 + 3] == 255);
    CHECK(a[3] == 0);

    memset(a, 0xA5, sizeof a);
    CHECK(GUISdfRaster(SIZE, color, 7.2f, circle_sdf, &radius, a, 10) == -1);
    CHECK(a[0] == 0xA5);
    CHECK(GUISdfRaster(0, color, 7.2f, circle_sdf, &radius, a, sizeof a) == -1);
    CHECK(GUISdfRaster(SIZE, color, 0.0f, circle_sdf, &radius, a, sizeof a) == -1);
    CHECK(GUISdfRaster(SIZE, NULL, 7.2f, circle_sdf, &radius, a, sizeof a) == -1);
    CHECK(GUISdfRaster(SIZE, color, 7.2f, NULL, &radius, a, sizeof a) == -1);

    radius = 0.6f;
    CHECK(GUISdfRaster(SIZE, color, 7.2f, circle_sdf, &radius, a, sizeof a) == 0);
    radius = 0.3f;
    CHECK(GUISdfRaster(SIZE, color, 7.2f, circle_sdf, &radius, b, sizeof b) == 0);
    CHECK(memcmp(a, b, sizeof a) != 0);

    for (uint32_t size = 1; size <= 64; size++) {
        uint8_t small[64 * 64 * 4];
        CHECK(GUISdfRaster(size, color, 5.0f, circle_sdf, &radius,
                           small, size * size * 4) == 0);
    }

    printf("gui-sdf: %d checks, %d fallos\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
