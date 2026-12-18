#ifndef GDEMO_H
#define GDEMO_H

#include <stddef.h>
#include <stdint.h>

#define GDM_VERSION "gdemo v0.1.0"
#define GDM_MAX_SCENES 8
#define GDM_MAX_STEPS 64
#define GDM_NAME_MAX 32
#define GDM_PATH_MAX 256
#define GDM_LOG_CAP 16384

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GDMMode {
    GDM_MODE_AUTO = 0,
    GDM_MODE_LIST = 1,
    GDM_MODE_SHOT = 2
} GDMMode;

typedef enum GDMEvent {
    GDM_EVENT_INIT = 0,
    GDM_EVENT_STEP = 1,
    GDM_EVENT_SHUTDOWN = 2
} GDMEvent;

typedef int (*GDMCallback)(GDMEvent event, uint32_t step, void *user);

typedef struct GDMSceneDef {
    const char *name;
    uint32_t steps;
    GDMCallback callback;
    void *user;
} GDMSceneDef;

typedef struct GDMStats {
    uint32_t scenesRegistered;
    uint32_t scenesRun;
    uint32_t stepsRun;
    uint32_t callbacks;
    uint32_t errors;
    uint32_t logDropped;
} GDMStats;

enum {
    GDM_OK = 0,
    GDM_ERR_INVALID = -1,
    GDM_ERR_FULL = -2,
    GDM_ERR_DUPLICATE = -3,
    GDM_ERR_NO_SCENES = -4,
    GDM_ERR_CALLBACK = -5,
    GDM_ERR_STATE = -6
};

int GDM_Init(void);
void GDM_Shutdown(void);
int GDM_AddScene(const GDMSceneDef *def);
int GDM_ParseArgs(int argc, char **argv);
GDMMode GDM_GetMode(void);
const char *GDM_GetShotPath(void);
int GDM_Run(void);
int GDM_List(char *buf, int cap);
int GDM_Log(char *buf, int cap);
int GDM_Profile(char *buf, int cap);
const GDMStats *GDM_GetStats(void);

#ifdef __cplusplus
}
#endif

#endif
