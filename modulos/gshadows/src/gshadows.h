#ifndef GSHADOWS_H
#define GSHADOWS_H

#include <stddef.h>
#include <stdint.h>

#define GSH_VERSION "gshadows v0.1.0"
#define GSH_MAX_MAP 1024
#define GSH_MAX_TRIANGLES 256
#define GSH_MAX_CASCADES 3

#ifdef __cplusplus
extern "C" {
#endif

typedef struct GSHVec3 {
    float x;
    float y;
    float z;
} GSHVec3;

typedef struct GSHTriangle {
    GSHVec3 v[3];
} GSHTriangle;

typedef struct GSHConfig {
    uint32_t size;
    GSHVec3 direction;
    float left;
    float right;
    float bottom;
    float top;
    float near;
    float far;
    float bias;
} GSHConfig;

typedef struct GSHStats {
    uint32_t trianglesRegistered;
    uint32_t trianglesBuilt;
    uint32_t clipped;
    uint32_t degenerate;
    uint32_t pixelsTested;
    uint32_t pixelsWritten;
    uint32_t builds;
} GSHStats;

enum {
    GSH_OK = 0,
    GSH_ERR_INVALID = -1,
    GSH_ERR_FULL = -2,
    GSH_ERR_STATE = -3
};

int GSH_Init(void);
void GSH_Shutdown(void);
int GSH_Config(const GSHConfig *cfg);
int GSH_SetTriangles(const GSHTriangle *triangles, uint32_t count);
int GSH_Build(void);
int GSH_Test(float x, float y, float z);
float GSH_DepthAt(uint32_t x, uint32_t y);
int GSH_Dump(char *buf, int cap);
const GSHStats *GSH_Stats(void);
int GSH_SetCascadeCount(uint32_t count);
int GSH_ConfigCascade(uint32_t index, const GSHConfig *cfg);
int GSH_BuildCascade(uint32_t index);
int GSH_BuildAll(void);
int GSH_TestCascade(uint32_t index, float x, float y, float z);
float GSH_DepthAtCascade(uint32_t index, uint32_t x, uint32_t y);
int GSH_DumpCascade(uint32_t index, char *buf, int cap);
const GSHStats *GSH_StatsCascade(uint32_t index);

#ifdef __cplusplus
}
#endif

#endif
