#ifndef GSCENE_H
#define GSCENE_H

#include <stddef.h>
#include <stdint.h>

#define GSC_VERSION "gscene v0.1.0"
#define GSC_MAX_NODES 64
#define GSC_NAME_MAX 32

#ifdef __cplusplus
extern "C" {
#endif

typedef struct GSCVec3 {
    float x;
    float y;
    float z;
} GSCVec3;

typedef struct GSCQuat {
    float x;
    float y;
    float z;
    float w;
} GSCQuat;

typedef struct GSCTransform {
    GSCVec3 position;
    GSCQuat rotation;
    GSCVec3 scale;
} GSCTransform;

typedef struct GSCMat4 {
    float m[16];
} GSCMat4;

typedef struct GSCNodeDef {
    const char *name;
    int parent;
    GSCTransform local;
} GSCNodeDef;

typedef struct GSCStats {
    uint32_t nodesRegistered;
    uint32_t walks;
    uint32_t nodesVisited;
    uint32_t errors;
} GSCStats;

typedef int (*GSCWalkFn)(int id, uint32_t depth, void *user);

enum {
    GSC_OK = 0,
    GSC_ERR_INVALID = -1,
    GSC_ERR_FULL = -2,
    GSC_ERR_CYCLE = -3,
    GSC_ERR_STATE = -4,
    GSC_ERR_CALLBACK = -5
};

int GSC_Init(void);
void GSC_Shutdown(void);
int GSC_AddNode(const GSCNodeDef *def);
int GSC_SetParent(int id, int parent);
int GSC_Attach(int id, int target);
int GSC_SetLocal(int id, GSCTransform local);
int GSC_GetLocal(int id, GSCTransform *out);
int GSC_GetWorld(int id, GSCMat4 *out);
int GSC_Walk(int root, GSCWalkFn fn, void *user);
int GSC_IsDirty(int id);
void GSC_ClearDirty(int id);
void GSC_ClearAllDirty(void);
int GSC_Count(void);
const char *GSC_Name(int id);
int GSC_Dump(char *buf, int cap);
const GSCStats *GSC_Stats(void);

#ifdef __cplusplus
}
#endif

#endif
