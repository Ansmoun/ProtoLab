// rlt_core.c — nucleo de Telemetria: sin raylib, sin malloc, fuera del render.
// Fusion documentada en docs/ENGINE.md (Tracy/Remotery/stat x r_speeds/turtle).

#ifndef _WIN32
#define _POSIX_C_SOURCE 199309L
#endif

#include "rlt.h"
#include <string.h>

#ifndef _WIN32
#include <time.h>
#else
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#ifndef RLT_DISABLED

typedef struct {
    RLT_Channel ch[RLT_MAX_CHANNELS];
    int         n;
    // pila de scopes abiertos
    int         stackCh[RLT_MAX_DEPTH];
    double      stackT0[RLT_MAX_DEPTH];
    int         depth;
    // frame
    double      frameBudget;
    double      frameStart;
    double      frameMs;
    int         frameOver;
    long        frameNo;
    // reloj
    RLT_ClockFn clockFn;
    void       *clockUser;
    int         enabled;
    // captura
    FILE       *capFile;
    int         capPerFrame;
    int         capSummary;
    unsigned long checksum;
} RLT_State;

static RLT_State S;

static double rlt_default_clock(void *user)
{
    (void)user;
#ifndef _WIN32
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0;
#else
    static LARGE_INTEGER freq;
    LARGE_INTEGER c;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)freq.QuadPart * 1000.0;
#endif
}

static double rlt_now(void)
{
    return S.clockFn ? S.clockFn(S.clockUser) : rlt_default_clock(NULL);
}

static RLT_Channel *rlt_channel(const char *name, int type)
{
    for (int i = 0; i < S.n; i++)
        if (S.ch[i].type == type && strcmp(S.ch[i].name, name) == 0)
            return &S.ch[i];
    if (S.n >= RLT_MAX_CHANNELS) return NULL;
    RLT_Channel *c = &S.ch[S.n++];
    memset(c, 0, sizeof *c);
    snprintf(c->name, sizeof c->name, "%s", name);
    c->name[sizeof c->name - 1] = 0;
    c->type = type;
    return c;
}

static RLT_Channel *rlt_at(int id)
{
    if (id < 0 || id >= S.n) return NULL;
    return &S.ch[id];
}

void RLT_Init(double frameBudgetMs)
{
    memset(&S, 0, sizeof S);
    S.enabled = 1;
    S.frameBudget = frameBudgetMs;
}

void RLT_Shutdown(void)
{
    RLT_CaptureStop();
    memset(&S, 0, sizeof S);
}

void RLT_SetClock(RLT_ClockFn fn, void *user)
{
    S.clockFn = fn;
    S.clockUser = user;
}

void RLT_SetEnabled(int on) { S.enabled = on ? 1 : 0; }

void RLT_FrameBegin(void)
{
    if (!S.enabled) return;
    for (int i = 0; i < S.n; i++) {
        S.ch[i].frameMs = 0.0;
        S.ch[i].frameCount = 0;
    }
    S.depth = 0;              // el frame manda: lo colgado del frame anterior muere
    S.frameStart = rlt_now();
}

void RLT_FrameEnd(void)
{
    if (!S.enabled) return;
    double now = rlt_now();
    while (S.depth > 0) {            // el frame manda: cierra lo colgado CON su tiempo
        S.depth--;
        int id = S.stackCh[S.depth];
        double dt = now - S.stackT0[S.depth];
        if (dt < 0.0) dt = 0.0;
        RLT_Channel *c = rlt_at(id);
        if (c) c->frameMs += dt;
    }
    S.frameMs = now - S.frameStart;
    S.frameNo++;

    int over = (S.frameBudget > 0.0 && S.frameMs > S.frameBudget);
    for (int i = 0; i < S.n; i++) {
        RLT_Channel *c = &S.ch[i];
        int chOver = 0;
        double value = 0.0;
        if (c->type == RLT_SCOPE_CH) {
            value = c->frameMs;
            chOver = (c->budgetMs > 0.0 && c->frameMs > c->budgetMs);
        } else if (c->type == RLT_GAUGE_CH) {
            value = c->frameGauge;
        } else {
            value = (double)c->frameCount;
        }
        c->over = chOver;
        if (chOver) c->overCount++;
        if (c->type != RLT_COUNT_CH) {
            c->history[c->histHead] = (float)value;
            c->histHead = (c->histHead + 1) % RLT_HISTORY;
            if (c->histLen < RLT_HISTORY) c->histLen++;
            c->avgMs = c->avgMs + (value - c->avgMs) / (double)S.frameNo;
            if (value > c->maxMs) c->maxMs = value;
        }
        c->totalCount += c->frameCount;
        if (chOver) over = 1;
    }
    S.frameOver = over ? 1 : 0;

    // captura determinista: UNA linea por frame + checksum FNV-1a de la linea
    // formato: f;<frame>;<frameMs>;<over>;<name>:<payload>;...
    //   payload scope=<ms> | contador=c<count> | gauge=g<value>
    char row[8192];
    int p = snprintf(row, sizeof row, "f;%ld;%.3f;%d;", S.frameNo, S.frameMs, S.frameOver);
    for (int i = 0; i < S.n; i++) {
        RLT_Channel *c = &S.ch[i];
        int w;
        if (c->type == RLT_SCOPE_CH)
            w = snprintf(row + p, sizeof row - (size_t)p, "%s:%.3f/%ld;", c->name, c->frameMs, c->frameCount);
        else if (c->type == RLT_GAUGE_CH)
            w = snprintf(row + p, sizeof row - (size_t)p, "%s:g%.3f;", c->name, c->frameGauge);
        else
            w = snprintf(row + p, sizeof row - (size_t)p, "%s:c%ld;", c->name, c->frameCount);
        if (w < 0 || p + w >= (int)sizeof row - 1) { p = (int)sizeof row - 2; break; }
        p += w;
    }
    row[sizeof row - 2] = 0;
    strcat(row, "\n");
    unsigned long h = 2166136261ul;
    for (const char *q = row; *q; q++) { h ^= (unsigned char)*q; h *= 16777619ul; }
    S.checksum = h;
    if (S.capFile && S.capPerFrame) fputs(row, S.capFile);
}

int RLT_Begin(const char *name)
{
    if (!S.enabled || S.depth >= RLT_MAX_DEPTH) return -1;
    RLT_Channel *c = rlt_channel(name, RLT_SCOPE_CH);
    if (!c) return -1;
    c->frameCount++;          // cuantas veces se llamo este frame
    S.stackCh[S.depth] = (int)(c - S.ch);
    S.stackT0[S.depth] = rlt_now();
    S.depth++;
    return S.stackCh[S.depth - 1];
}

void RLT_End(void)
{
    if (!S.enabled || S.depth <= 0) return;
    S.depth--;
    int id = S.stackCh[S.depth];
    double dt = rlt_now() - S.stackT0[S.depth];
    if (dt < 0.0) dt = 0.0;
    RLT_Channel *c = rlt_at(id);
    if (c) c->frameMs += dt;
}

int RLT_Count(const char *name, int delta)
{
    if (!S.enabled) return -1;
    RLT_Channel *c = rlt_channel(name, RLT_COUNT_CH);
    if (!c) return -1;
    c->frameCount += delta;
    return (int)(c - S.ch);
}

int RLT_Gauge(const char *name, double value)
{
    if (!S.enabled) return -1;
    RLT_Channel *c = rlt_channel(name, RLT_GAUGE_CH);
    if (!c) return -1;
    c->frameGauge = value;
    return (int)(c - S.ch);
}

void RLT_Budget(const char *name, double ms)
{
    RLT_Channel *c = rlt_channel(name, RLT_SCOPE_CH);
    if (c) c->budgetMs = ms;
}

int RLT_N(void) { return S.n; }

int RLT_Get(int index, RLT_Info *out)
{
    RLT_Channel *c = rlt_at(index);
    if (!c || !out) return 0;
    out->name = c->name;
    out->type = c->type;
    out->ms = (c->type == RLT_GAUGE_CH) ? c->frameGauge : c->frameMs;
    out->count = c->frameCount;
    out->budgetMs = c->budgetMs;
    out->over = c->over;
    out->history = c->history;
    out->histLen = c->histLen;
    out->avgMs = c->avgMs;
    out->maxMs = c->maxMs;
    out->totalCount = c->totalCount;
    return 1;
}

int RLT_Find(const char *name)
{
    for (int i = 0; i < S.n; i++)
        if (strcmp(S.ch[i].name, name) == 0) return i;
    return -1;
}

double RLT_FrameMs(void) { return S.frameMs; }
int RLT_FrameOverBudget(void) { return S.frameOver; }

void RLT_CaptureStart(FILE *f, int mode)
{
    S.capFile = f;
    S.capPerFrame = (mode & RLT_CAP_PER_FRAME) ? 1 : 0;
    S.capSummary = (mode & RLT_CAP_SUMMARY) ? 1 : 0;
}

void RLT_CaptureStop(void)
{
    if (S.capFile && S.capSummary) {
        for (int i = 0; i < S.n; i++) {
            RLT_Channel *c = &S.ch[i];
            if (c->type == RLT_SCOPE_CH)
                fprintf(S.capFile, "s;%s;t;%ld;%.3f;%.3f;%ld;\n", c->name, S.frameNo,
                        c->avgMs, c->maxMs, c->overCount);
            else if (c->type == RLT_GAUGE_CH)
                fprintf(S.capFile, "s;%s;g;%ld;%.3f;%.3f;0;\n", c->name, S.frameNo,
                        c->avgMs, c->maxMs);
            else
                fprintf(S.capFile, "s;%s;c;%ld;\n", c->name, c->totalCount);
        }
    }
    S.capFile = NULL;
    S.capSummary = 0;
}

unsigned long RLT_FrameChecksum(void) { return S.checksum; }

#endif // RLT_DISABLED
