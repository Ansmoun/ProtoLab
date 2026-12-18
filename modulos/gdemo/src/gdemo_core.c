#include "gdemo.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

typedef struct GDMSceneSlot {
    char name[GDM_NAME_MAX];
    uint32_t steps;
    GDMCallback callback;
    void *user;
} GDMSceneSlot;

static GDMSceneSlot g_scenes[GDM_MAX_SCENES];
static uint32_t g_sceneCount;
static int g_inited;
static GDMMode g_mode;
static int g_modeExplicit;
static char g_shotPath[GDM_PATH_MAX];
static char g_log[GDM_LOG_CAP];
static size_t g_logLen;
static GDMStats g_stats;

static void log_line(const char *fmt, ...)
{
    char line[256];
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= sizeof line) {
        g_stats.logDropped++;
        return;
    }
    if (g_logLen + (size_t)n >= GDM_LOG_CAP) {
        g_stats.logDropped++;
        return;
    }
    memcpy(g_log + g_logLen, line, (size_t)n + 1);
    g_logLen += (size_t)n;
}

static int callback_error(uint32_t scene, const char *phase, int code)
{
    g_stats.errors++;
    log_line("scene=%s event=error phase=%s code=%d\n",
             g_scenes[scene].name, phase, code);
    return GDM_ERR_CALLBACK;
}

static void reset_run(void)
{
    g_log[0] = '\0';
    g_logLen = 0;
    g_stats.scenesRun = 0;
    g_stats.stepsRun = 0;
    g_stats.callbacks = 0;
    g_stats.errors = 0;
    g_stats.logDropped = 0;
}

int GDM_Init(void)
{
    memset(g_scenes, 0, sizeof g_scenes);
    memset(g_shotPath, 0, sizeof g_shotPath);
    memset(&g_stats, 0, sizeof g_stats);
    g_sceneCount = 0;
    g_log[0] = '\0';
    g_logLen = 0;
    g_mode = GDM_MODE_AUTO;
    g_modeExplicit = 0;
    g_inited = 1;
    return GDM_OK;
}

void GDM_Shutdown(void)
{
    memset(g_scenes, 0, sizeof g_scenes);
    memset(g_shotPath, 0, sizeof g_shotPath);
    memset(&g_stats, 0, sizeof g_stats);
    g_sceneCount = 0;
    g_log[0] = '\0';
    g_logLen = 0;
    g_mode = GDM_MODE_AUTO;
    g_modeExplicit = 0;
    g_inited = 0;
}

int GDM_AddScene(const GDMSceneDef *def)
{
    GDMSceneSlot *slot;
    size_t n;
    uint32_t i;

    if (!g_inited) return GDM_ERR_STATE;
    if (!def || !def->name || def->name[0] == '\0' ||
        def->steps > GDM_MAX_STEPS) {
        return GDM_ERR_INVALID;
    }
    n = strlen(def->name);
    if (n >= GDM_NAME_MAX) n = GDM_NAME_MAX - 1;
    for (i = 0; i < g_sceneCount; i++) {
        if (strlen(g_scenes[i].name) == n &&
            memcmp(g_scenes[i].name, def->name, n) == 0) {
            return GDM_ERR_DUPLICATE;
        }
    }
    if (g_sceneCount >= GDM_MAX_SCENES) return GDM_ERR_FULL;
    slot = &g_scenes[g_sceneCount];
    memcpy(slot->name, def->name, n);
    slot->name[n] = '\0';
    slot->steps = def->steps;
    slot->callback = def->callback;
    slot->user = def->user;
    g_sceneCount++;
    g_stats.scenesRegistered = g_sceneCount;
    return GDM_OK;
}

int GDM_ParseArgs(int argc, char **argv)
{
    GDMMode mode = g_mode;
    int explicitMode = 0;
    char path[GDM_PATH_MAX];
    int i;

    if (!g_inited) return GDM_ERR_STATE;
    if (argc < 0 || (argc > 0 && !argv)) return GDM_ERR_INVALID;
    memcpy(path, g_shotPath, sizeof path);
    for (i = 1; i < argc; i++) {
        const char *arg = argv[i];
        GDMMode next;
        if (!arg) return GDM_ERR_INVALID;
        if (strcmp(arg, "--auto") == 0) {
            next = GDM_MODE_AUTO;
        } else if (strcmp(arg, "--list") == 0) {
            next = GDM_MODE_LIST;
        } else if (strcmp(arg, "--shot") == 0) {
            size_t n;
            if (i + 1 >= argc || !argv[i + 1] || argv[i + 1][0] == '\0') {
                return GDM_ERR_INVALID;
            }
            n = strlen(argv[i + 1]);
            if (n >= GDM_PATH_MAX) return GDM_ERR_INVALID;
            next = GDM_MODE_SHOT;
            memcpy(path, argv[i + 1], n + 1);
            i++;
        } else {
            return GDM_ERR_INVALID;
        }
        if (explicitMode && mode != next) return GDM_ERR_INVALID;
        mode = next;
        explicitMode = 1;
    }
    if (mode == GDM_MODE_SHOT && path[0] == '\0') return GDM_ERR_INVALID;
    g_mode = mode;
    g_modeExplicit = explicitMode;
    if (mode == GDM_MODE_SHOT) {
        memcpy(g_shotPath, path, sizeof g_shotPath);
    } else {
        g_shotPath[0] = '\0';
    }
    return GDM_OK;
}

GDMMode GDM_GetMode(void)
{
    return g_mode;
}

const char *GDM_GetShotPath(void)
{
    return g_inited && g_shotPath[0] != '\0' ? g_shotPath : NULL;
}

int GDM_Run(void)
{
    uint32_t i;

    if (!g_inited) return GDM_ERR_STATE;
    reset_run();
    if (g_sceneCount == 0) return GDM_ERR_NO_SCENES;
    for (i = 0; i < g_sceneCount; i++) {
        GDMSceneSlot *scene = &g_scenes[i];
        uint32_t step;
        int failed = 0;

        g_stats.scenesRun++;
        log_line("scene=%s event=init\n", scene->name);
        if (scene->callback) {
            int rc;
            g_stats.callbacks++;
            rc = scene->callback(GDM_EVENT_INIT, 0, scene->user);
            if (rc != 0) return callback_error(i, "init", rc);
        }
        for (step = 0; step < scene->steps; step++) {
            g_stats.stepsRun++;
            log_line("scene=%s step=%u\n", scene->name, (unsigned)step);
            if (scene->callback) {
                int rc;
                g_stats.callbacks++;
                rc = scene->callback(GDM_EVENT_STEP, step, scene->user);
                if (rc != 0) {
                    callback_error(i, "step", rc);
                    failed = 1;
                    break;
                }
            }
        }
        log_line("scene=%s event=shutdown\n", scene->name);
        if (scene->callback) {
            int rc;
            g_stats.callbacks++;
            rc = scene->callback(GDM_EVENT_SHUTDOWN, scene->steps, scene->user);
            if (rc != 0) return callback_error(i, "shutdown", rc);
        }
        if (failed) return GDM_ERR_CALLBACK;
    }
    return GDM_OK;
}

int GDM_List(char *buf, int cap)
{
    size_t used = 0;
    uint32_t i;

    if (!g_inited || !buf || cap <= 0) return 0;
    buf[0] = '\0';
    for (i = 0; i < g_sceneCount; i++) {
        char line[256];
        int n = snprintf(line, sizeof line, "scene=%u name=%s steps=%u\n",
                         (unsigned)i, g_scenes[i].name,
                         (unsigned)g_scenes[i].steps);
        if (n < 0 || (size_t)n >= sizeof line) break;
        if (used + (size_t)n >= (size_t)cap) break;
        memcpy(buf + used, line, (size_t)n + 1);
        used += (size_t)n;
    }
    return (int)used;
}

int GDM_Log(char *buf, int cap)
{
    size_t pos = 0;
    size_t used = 0;

    if (!g_inited || !buf || cap <= 0) return 0;
    while (pos < g_logLen) {
        const char *newline = memchr(g_log + pos, '\n', g_logLen - pos);
        size_t lineLen = newline
            ? (size_t)(newline - (g_log + pos)) + 1
            : g_logLen - pos;
        if (used + lineLen >= (size_t)cap) break;
        memcpy(buf + used, g_log + pos, lineLen);
        used += lineLen;
        pos += lineLen;
    }
    buf[used] = '\0';
    return (int)used;
}

static void profile_line(char *buf, int cap, size_t *used, const char *fmt, ...)
{
    char line[256];
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= sizeof line) return;
    if (*used + (size_t)n >= (size_t)cap) {
        buf[*used] = '\0';
        return;
    }
    memcpy(buf + *used, line, (size_t)n + 1);
    *used += (size_t)n;
}

int GDM_Profile(char *buf, int cap)
{
    const char *mode = "auto";
    size_t used = 0;
    uint32_t i;
    if (!g_inited || !buf || cap <= 0) return 0;
    if (g_mode == GDM_MODE_LIST) mode = "list";
    if (g_mode == GDM_MODE_SHOT) mode = "shot";
    buf[0] = '\0';
    profile_line(buf, cap, &used,
                 "mode=%s registered=%u runScenes=%u runSteps=%u callbacks=%u errors=%u dropped=%u\n",
                 mode, (unsigned)g_stats.scenesRegistered,
                 (unsigned)g_stats.scenesRun, (unsigned)g_stats.stepsRun,
                 (unsigned)g_stats.callbacks, (unsigned)g_stats.errors,
                 (unsigned)g_stats.logDropped);
    for (i = 0; i < g_sceneCount; i++) {
        profile_line(buf, cap, &used, "scene=%u name=%s steps=%u\n",
                     (unsigned)i, g_scenes[i].name, (unsigned)g_scenes[i].steps);
    }
    buf[used] = '\0';
    return (int)used;
}

const GDMStats *GDM_GetStats(void)
{
    return g_inited ? &g_stats : NULL;
}
