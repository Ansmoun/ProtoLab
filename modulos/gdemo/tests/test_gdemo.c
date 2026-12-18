#include "gdemo.h"
#include "gtest.h"

#include <stdio.h>
#include <string.h>

typedef struct Rec {
    int initCount;
    int stepCount;
    int shutdownCount;
    uint32_t stepSum;
    int failEvent;
    uint32_t failStep;
    int code;
} Rec;

static int rec_cb(GDMEvent event, uint32_t step, void *user)
{
    Rec *r = (Rec *)user;
    if (event == GDM_EVENT_INIT) {
        r->initCount = 1;
        r->stepCount = 0;
        r->shutdownCount = 0;
        r->stepSum = 0;
        if (r->failEvent == GDM_EVENT_INIT) return r->code;
    } else if (event == GDM_EVENT_STEP) {
        r->stepCount++;
        r->stepSum += step;
        if (r->failEvent == GDM_EVENT_STEP && step == r->failStep) return r->code;
    } else {
        r->shutdownCount++;
        if (r->failEvent == GDM_EVENT_SHUTDOWN) return r->code;
    }
    return 0;
}

static void add_def(GDMSceneDef *def, const char *name, uint32_t steps,
                    GDMCallback cb, void *user)
{
    def->name = name;
    def->steps = steps;
    def->callback = cb;
    def->user = user;
}

int main(void)
{
    GTTester *t = GT_New("gdemo oraculo");
    GDMSceneDef def;
    Rec rec;
    const GDMStats *stats;
    char buf[4096];
    char buf2[4096];
    uint64_t h1;

    GT_CheckEqI64(t, GDM_Run(), GDM_ERR_STATE, "run sin init = state");
    GT_CheckEqI64(t, GDM_Init(), GDM_OK, "init");
    GT_Check(t, GDM_GetStats() != NULL, "stats disponibles tras init");
    GT_CheckEqI64(t, (int)GDM_GetMode(), GDM_MODE_AUTO, "modo default auto");
    GT_Check(t, GDM_GetShotPath() == NULL, "shot path default NULL");
    GT_CheckEqI64(t, GDM_Run(), GDM_ERR_NO_SCENES, "run sin escenas");

    memset(&rec, 0, sizeof rec);
    rec.failEvent = -1;
    add_def(&def, "alpha", 2, rec_cb, &rec);
    GT_CheckEqI64(t, GDM_AddScene(&def), GDM_OK, "add alpha");
    add_def(&def, "beta", 1, NULL, NULL);
    GT_CheckEqI64(t, GDM_AddScene(&def), GDM_OK, "add beta null callback");
    add_def(&def, "alpha", 0, NULL, NULL);
    GT_CheckEqI64(t, GDM_AddScene(&def), GDM_ERR_DUPLICATE, "duplicate alpha");
    GT_CheckEqI64(t, GDM_AddScene(NULL), GDM_ERR_INVALID, "add NULL def");
    add_def(&def, NULL, 0, NULL, NULL);
    GT_CheckEqI64(t, GDM_AddScene(&def), GDM_ERR_INVALID, "add name NULL");
    add_def(&def, "", 0, NULL, NULL);
    GT_CheckEqI64(t, GDM_AddScene(&def), GDM_ERR_INVALID, "add name vacio");
    add_def(&def, "too-long", GDM_MAX_STEPS + 1, NULL, NULL);
    GT_CheckEqI64(t, GDM_AddScene(&def), GDM_ERR_INVALID, "add steps sobre limite");
    stats = GDM_GetStats();
    GT_CheckEqU64(t, stats->scenesRegistered, 2, "registry conserva 2 escenas");

    {
        char *argsAuto[] = {"prog", "--auto"};
        char *argsList[] = {"prog", "--list"};
        char *argsShot[] = {"prog", "--shot", "demo/captura_final.png"};
        char *argsMissing[] = {"prog", "--shot"};
        char *argsUnknown[] = {"prog", "--unknown"};
        char *argsConflict[] = {"prog", "--shot", "x", "--auto"};
        GT_CheckEqI64(t, GDM_ParseArgs(2, argsAuto), GDM_OK, "parse auto");
        GT_CheckEqI64(t, (int)GDM_GetMode(), GDM_MODE_AUTO, "mode auto");
        GT_CheckEqI64(t, GDM_ParseArgs(2, argsList), GDM_OK, "parse list tras auto");
        GT_CheckEqI64(t, (int)GDM_GetMode(), GDM_MODE_LIST, "mode list");
        GT_CheckEqI64(t, GDM_ParseArgs(3, argsShot), GDM_OK, "parse shot tras list");
        GT_CheckEqI64(t, (int)GDM_GetMode(), GDM_MODE_SHOT, "mode shot");
        GT_Check(t, GDM_GetShotPath() != NULL &&
                  strcmp(GDM_GetShotPath(), "demo/captura_final.png") == 0,
                  "shot path tras list");
        GT_CheckEqI64(t, GDM_ParseArgs(2, argsMissing), GDM_ERR_INVALID,
                      "shot sin path");
        GT_CheckEqI64(t, GDM_ParseArgs(2, argsUnknown), GDM_ERR_INVALID,
                      "opcion desconocida");
        GT_CheckEqI64(t, GDM_ParseArgs(4, argsConflict), GDM_ERR_INVALID,
                      "modos contradictorios en una linea");
        GT_CheckEqI64(t, (int)GDM_GetMode(), GDM_MODE_SHOT, "error no cambia mode");
    }

    GDM_Shutdown();
    GDM_Init();
    memset(&rec, 0, sizeof rec);
    rec.failEvent = -1;
    add_def(&def, "alpha", 2, rec_cb, &rec);
    GT_CheckEqI64(t, GDM_AddScene(&def), GDM_OK, "run add alpha");
    add_def(&def, "beta", 1, NULL, NULL);
    GT_CheckEqI64(t, GDM_AddScene(&def), GDM_OK, "run add beta");
    {
        char *argsShot[] = {"prog", "--shot", "demo/captura_final.png"};
        GT_CheckEqI64(t, GDM_ParseArgs(3, argsShot), GDM_OK, "parse shot");
        GT_CheckEqI64(t, (int)GDM_GetMode(), GDM_MODE_SHOT, "mode shot");
        GT_Check(t, GDM_GetShotPath() != NULL &&
                  strcmp(GDM_GetShotPath(), "demo/captura_final.png") == 0,
                  "shot path exacto");
    }
    GT_CheckEqI64(t, GDM_Run(), GDM_OK, "run compuesta");
    stats = GDM_GetStats();
    GT_CheckEqU64(t, stats->scenesRun, 2, "scenesRun=2");
    GT_CheckEqU64(t, stats->stepsRun, 3, "stepsRun=3");
    GT_CheckEqU64(t, stats->callbacks, 4, "callbacks=4 (beta null)");
    GT_CheckEqU64(t, stats->errors, 0, "errores=0");
    GT_Check(t, rec.initCount == 1 && rec.stepCount == 2 &&
              rec.shutdownCount == 1 && rec.stepSum == 1,
              "callbacks alpha exactos");
    {
        const char *expected =
            "scene=alpha event=init\n"
            "scene=alpha step=0\n"
            "scene=alpha step=1\n"
            "scene=alpha event=shutdown\n"
            "scene=beta event=init\n"
            "scene=beta step=0\n"
            "scene=beta event=shutdown\n";
        int n = GDM_Log(buf, sizeof buf);
        GT_Check(t, n == (int)strlen(expected) && strcmp(buf, expected) == 0,
                 "traza exacta init/step/shutdown");
        GT_GoldenText(t, "tests/golden/traza_v1.txt", buf);
        h1 = GT_Hash(buf, (size_t)n);
        GT_CheckEqI64(t, GDM_Run(), GDM_OK, "segunda run");
        GT_Check(t, GDM_Log(buf2, sizeof buf2) == n &&
                  GT_Hash(buf2, (size_t)n) == h1,
                  "H2 dos runs byte a byte");
        GT_Check(t, rec.initCount == 1 && rec.stepCount == 2 &&
                  rec.shutdownCount == 1 && rec.stepSum == 1,
                  "callbacks resetados por init en segunda run");
    }
    {
        const char *expectedList =
            "scene=0 name=alpha steps=2\n"
            "scene=1 name=beta steps=1\n";
        int n = GDM_List(buf, sizeof buf);
        GT_Check(t, n == (int)strlen(expectedList) &&
                  strcmp(buf, expectedList) == 0,
                  "list exacto en orden de registro");
        memset(buf, 0, sizeof buf);
        n = GDM_List(buf, 28);
        GT_Check(t, n == 27 && strcmp(buf, "scene=0 name=alpha steps=2\n") == 0,
                 "list cap 28 corta limpio por linea");
        memset(buf, 0, sizeof buf);
        n = GDM_List(buf, 27);
        GT_Check(t, n == 0 && buf[0] == '\0', "list cap 27 no parcial");
        GT_CheckEqI64(t, GDM_List(NULL, 10), 0, "list NULL = 0");
        GT_CheckEqI64(t, GDM_Log(NULL, 10), 0, "log NULL = 0");
    }
    {
        char *argsAuto[] = {"prog", "--auto"};
        int n;
        GT_CheckEqI64(t, GDM_ParseArgs(2, argsAuto), GDM_OK, "parse auto para perfil");
        n = GDM_Profile(buf, sizeof buf);
        GT_Check(t, n > 0 && (size_t)n == strlen(buf), "perfil devuelve strlen");
        GT_GoldenText(t, "tests/golden/perfil_v1.txt", buf);
        GT_CheckEqI64(t, GDM_Profile(NULL, 10), 0, "perfil NULL = 0");
        memset(buf2, 0, sizeof buf2);
        n = GDM_Profile(buf2, 16);
        GT_Check(t, n >= 0 && n < 16 && buf2[n] == '\0', "perfil cap chico limpio");
    }

    GDM_Shutdown();
    GDM_Init();
    memset(&rec, 0, sizeof rec);
    rec.failEvent = GDM_EVENT_STEP;
    rec.failStep = 1;
    rec.code = 7;
    add_def(&def, "alpha", 2, rec_cb, &rec);
    GT_CheckEqI64(t, GDM_AddScene(&def), GDM_OK, "error add");
    GT_CheckEqI64(t, GDM_Run(), GDM_ERR_CALLBACK, "step error detiene run");
    stats = GDM_GetStats();
    GT_CheckEqU64(t, stats->scenesRun, 1, "error scenesRun=1");
    GT_CheckEqU64(t, stats->stepsRun, 2, "error stepsRun=2");
    GT_CheckEqU64(t, stats->callbacks, 4, "error callbacks incluyen shutdown");
    GT_CheckEqU64(t, stats->errors, 1, "error errors=1");
    GT_Check(t, rec.shutdownCount == 1, "shutdown tras error de step");
    GT_Check(t, GDM_Log(buf, sizeof buf) > 0 &&
              strstr(buf, "event=error phase=step code=7") != NULL &&
              strstr(buf, "event=shutdown") != NULL,
              "traza de error de step");

    GDM_Shutdown();
    GDM_Init();
    memset(&rec, 0, sizeof rec);
    rec.failEvent = GDM_EVENT_INIT;
    rec.code = 9;
    add_def(&def, "alpha", 2, rec_cb, &rec);
    GT_CheckEqI64(t, GDM_AddScene(&def), GDM_OK, "init error add");
    GT_CheckEqI64(t, GDM_Run(), GDM_ERR_CALLBACK, "init error detiene run");
    stats = GDM_GetStats();
    GT_CheckEqU64(t, stats->stepsRun, 0, "init error stepsRun=0");
    GT_CheckEqU64(t, stats->callbacks, 1, "init error callbacks=1");
    GT_CheckEqU64(t, stats->errors, 1, "init error errors=1");
    GT_Check(t, rec.shutdownCount == 0, "init error no llama shutdown");

    GDM_Shutdown();
    GDM_Init();
    memset(&rec, 0, sizeof rec);
    rec.failEvent = GDM_EVENT_SHUTDOWN;
    rec.code = 4;
    add_def(&def, "alpha", 2, rec_cb, &rec);
    GT_CheckEqI64(t, GDM_AddScene(&def), GDM_OK, "shutdown error add");
    GT_CheckEqI64(t, GDM_Run(), GDM_ERR_CALLBACK, "shutdown error detiene run");
    stats = GDM_GetStats();
    GT_CheckEqU64(t, stats->stepsRun, 2, "shutdown error stepsRun=2");
    GT_CheckEqU64(t, stats->errors, 1, "shutdown error errors=1");
    GT_Check(t, GDM_Log(buf, sizeof buf) > 0 &&
              strstr(buf, "event=error phase=shutdown code=4") != NULL,
              "traza de error de shutdown");

    GDM_Shutdown();
    GDM_Init();
    {
        int i;
        for (i = 0; i < GDM_MAX_SCENES; i++) {
            char name[16];
            snprintf(name, sizeof name, "s%d", i);
            add_def(&def, name, 0, NULL, NULL);
            GT_CheckEqI64(t, GDM_AddScene(&def), GDM_OK, "fill scene");
        }
        add_def(&def, "s8", 0, NULL, NULL);
        GT_CheckEqI64(t, GDM_AddScene(&def), GDM_ERR_FULL, "nueva escena con tabla llena");
        add_def(&def, "s0", 0, NULL, NULL);
        GT_CheckEqI64(t, GDM_AddScene(&def), GDM_ERR_DUPLICATE,
                      "duplicate prioritaire sobre full");
    }

    GDM_Shutdown();
    GDM_Init();
    {
        char longName[64];
        char prefix[GDM_NAME_MAX];
        memset(longName, 'x', sizeof longName);
        longName[sizeof longName - 1] = '\0';
        add_def(&def, longName, 0, NULL, NULL);
        GT_CheckEqI64(t, GDM_AddScene(&def), GDM_OK, "nombre largo truncado");
        memcpy(prefix, longName, GDM_NAME_MAX - 1);
        prefix[GDM_NAME_MAX - 1] = '\0';
        add_def(&def, prefix, 0, NULL, NULL);
        GT_CheckEqI64(t, GDM_AddScene(&def), GDM_ERR_DUPLICATE,
                      "duplicado por forma truncada");
    }

    GDM_Shutdown();
    GDM_Init();
    {
        char longPath[GDM_PATH_MAX + 1];
        char *argsLong[] = {"prog", "--shot", longPath};
        memset(longPath, 'a', sizeof longPath);
        longPath[sizeof longPath - 1] = '\0';
        GT_CheckEqI64(t, GDM_ParseArgs(3, argsLong), GDM_ERR_INVALID,
                      "path demasiado largo");
    }

    GDM_Shutdown();
    GDM_Init();
    {
        int i;
        for (i = 0; i < GDM_MAX_SCENES; i++) {
            char name[16];
            snprintf(name, sizeof name, "b%d", i);
            add_def(&def, name, GDM_MAX_STEPS, NULL, NULL);
            GT_CheckEqI64(t, GDM_AddScene(&def), GDM_OK, "budget add");
        }
        {
            const int runs = 1000;
            double t0 = GT_NowMs();
            int rc = 0;
            int j;
            for (j = 0; j < runs; j++) {
                int r = GDM_Run();
                if (r != GDM_OK) rc = r;
            }
            GT_CheckEqI64(t, rc, GDM_OK, "budget runs ok");
            GT_Budget(t, "run 8 escenas x 64 steps", (GT_NowMs() - t0) / runs, 0.20);
        }
        {
            const int runs = 1000;
            double t0 = GT_NowMs();
            int j;
            for (j = 0; j < runs; j++) GDM_List(buf, sizeof buf);
            GT_Budget(t, "list 8 escenas", (GT_NowMs() - t0) / runs, 0.02);
        }
    }

    GT_Summary(t);
    {
        int rc = GT_ExitCode(t);
        GT_Free(t);
        return rc;
    }
}
