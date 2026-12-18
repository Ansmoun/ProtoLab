#include "gdemo.h"
#include "gtest.h"

#include <stdio.h>
#include <string.h>

typedef struct FuzzUser {
    int type;
    uint32_t failStep;
} FuzzUser;

typedef struct Modelo {
    int rc;
    uint32_t scenesRegistered;
    uint32_t scenesRun;
    uint32_t stepsRun;
    uint32_t callbacks;
    uint32_t errors;
} Modelo;

static int fuzz_cb(GDMEvent event, uint32_t step, void *user)
{
    FuzzUser *u = (FuzzUser *)user;
    if (event == GDM_EVENT_INIT && u->type == 2) return 9;
    if (event == GDM_EVENT_STEP && u->type == 3 && step == u->failStep) return 7;
    if (event == GDM_EVENT_SHUTDOWN && u->type == 4) return 4;
    return 0;
}

static void model_run(const uint32_t *steps, const int *types,
                      const uint32_t *failSteps, uint32_t count, Modelo *m)
{
    uint32_t i;
    memset(m, 0, sizeof *m);
    m->scenesRegistered = count;
    m->rc = count == 0 ? GDM_ERR_NO_SCENES : GDM_OK;
    for (i = 0; i < count; i++) {
        uint32_t step;
        int failed = 0;
        int type = types[i];
        m->scenesRun++;
        if (type != 0) {
            m->callbacks++;
            if (type == 2) {
                m->errors++;
                m->rc = GDM_ERR_CALLBACK;
                break;
            }
        }
        for (step = 0; step < steps[i]; step++) {
            m->stepsRun++;
            if (type != 0) {
                m->callbacks++;
                if (type == 3 && step == failSteps[i]) {
                    m->errors++;
                    m->rc = GDM_ERR_CALLBACK;
                    failed = 1;
                    break;
                }
            }
        }
        if (type != 0) {
            m->callbacks++;
            if (type == 4) {
                m->errors++;
                m->rc = GDM_ERR_CALLBACK;
                break;
            }
        }
        if (failed) {
            m->rc = GDM_ERR_CALLBACK;
            break;
        }
    }
}

static uint64_t run_case(uint32_t a, uint32_t b, int *error)
{
    uint32_t steps[GDM_MAX_SCENES];
    uint32_t failSteps[GDM_MAX_SCENES];
    int types[GDM_MAX_SCENES];
    FuzzUser users[GDM_MAX_SCENES];
    uint32_t count = a % (GDM_MAX_SCENES + 1);
    uint32_t i;
    int rc;
    Modelo expected;
    const GDMStats *actual;
    char log[GDM_LOG_CAP];
    char profile[4096];
    int n;
    int pn;

    *error = 0;
    GDM_Shutdown();
    GDM_Init();
    for (i = 0; i < count; i++) {
        char name[16];
        GDMSceneDef def;
        steps[i] = (a ^ (b << (i % 8)) ^ (b >> (i % 5))) % 9;
        types[i] = (int)((b >> (i % 8)) % 5);
        failSteps[i] = steps[i] ? (a + b) % steps[i] : 0;
        users[i].type = types[i];
        users[i].failStep = failSteps[i];
        snprintf(name, sizeof name, "s%u", (unsigned)i);
        def.name = name;
        def.steps = steps[i];
        def.callback = types[i] == 0 ? NULL : fuzz_cb;
        def.user = &users[i];
        rc = GDM_AddScene(&def);
        if (rc != GDM_OK) {
            *error = 10;
            return 0;
        }
    }
    rc = GDM_Run();
    model_run(steps, types, failSteps, count, &expected);
    actual = GDM_GetStats();
    if (rc != expected.rc) *error = 1;
    if (!actual || actual->scenesRegistered != expected.scenesRegistered ||
        actual->scenesRun != expected.scenesRun ||
        actual->stepsRun != expected.stepsRun ||
        actual->callbacks != expected.callbacks ||
        actual->errors != expected.errors) {
        *error = 2;
    }
    n = GDM_Log(log, sizeof log);
    if (n < 0) *error = 3;
    pn = GDM_Profile(profile, sizeof profile);
    if (pn <= 0) *error = 5;
    return GT_Hash(log, (size_t)n) ^ GT_Hash(profile, (size_t)pn);
}

static int fz_iter(uint32_t caso, uint32_t a, uint32_t b, void *ud)
{
    int e1 = 0;
    int e2 = 0;
    uint64_t h1;
    uint64_t h2;
    (void)caso;
    (void)ud;
    h1 = run_case(a, b, &e1);
    if (e1) return e1;
    h2 = run_case(a, b, &e2);
    if (e2) return e2;
    if (h1 != h2) return 4;
    return 0;
}

int main(void)
{
    GTTester *t = GT_New("gdemo fuzz");
    GT_Fuzz(t, "fuzz 12k", 0x67444D6Fu, 12000, fz_iter, NULL);
    GT_Summary(t);
    {
        int rc = GT_ExitCode(t);
        GT_Free(t);
        return rc;
    }
}
