// compare.c — comparador de capturas de Telemetria: detecta regresiones
// entre dos corridas (baseline vs actual). Para capturas con reloj REAL
// (demo F4) la comparacion es por TOLERANCIA; para capturas deterministas
// la puerta sigue siendo diff byte a byte del oraculo.
//
// Uso: compare baseline.txt actual.txt [tol_pct]     (defecto tol 5.0%)
// Salida: tabla por canal con max delta; exit 1 si alguna regression.
// Reglas: contadores exactos; scopes/gauges con tolerancia relativa a la
// linea base mas un suelo absoluto de 0.05 ms (ruido de reloj).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define MAXN 256
#define LINE 16384

typedef struct { char name[64]; int type; double avg, max; long total; long over; } Sum;

static int nSums; static Sum sums[MAXN];
static long framesA = -1, framesB = -1;

static Sum *find_sum(const char *name, int make, int type)
{
    for (int i = 0; i < nSums; i++)
        if (!strcmp(sums[i].name, name)) return &sums[i];
    if (!make || nSums >= MAXN) return NULL;
    Sum *s = &sums[nSums++];
    memset(s, 0, sizeof *s);
    snprintf(s->name, sizeof s->name, "%s", name);
    s->type = type;
    return s;
}

// lee SOLO las lineas de resumen (s;...) de una captura
static void load_summary(const char *path, long *frames)
{
    FILE *f = fopen(path, "r");
    if (!f) { fprintf(stderr, "compare: no se pudo abrir %s\n", path); exit(2); }
    char line[LINE];
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "f;", 2) == 0) { (*frames)++; continue; }
        if (strncmp(line, "s;", 2) != 0) continue;
        char name[64]; char kind;
        if (sscanf(line, "s;%63[^;];%c;", name, &kind) != 2) continue;
        if (kind == 'c') {
            long total; sscanf(line, "s;%*[^;];c;%ld;", &total);
            Sum *s = find_sum(name, 1, 'c'); if (s) s->total = total;
        } else {
            double avg, max; long over = 0, framesC = 0;
            sscanf(line, "s;%*[^;];%*c;%ld;%lf;%lf;%ld;", &framesC, &avg, &max, &over);
            Sum *s = find_sum(name, 1, kind); if (s) { s->avg = avg; s->max = max; s->over = over; }
        }
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "uso: compare baseline actual [tol_pct]\n"); return 2; }
    double tol = (argc > 3) ? atof(argv[3]) : 5.0;
    long fa = 0, fb = 0;
    load_summary(argv[1], &fa);
    long nBaseline = nSums;
    Sum base[MAXN]; memcpy(base, sums, sizeof(Sum) * nSums);
    nSums = 0;
    load_summary(argv[2], &fb);
    (void)framesA; (void)framesB;

    printf("%-16s %-5s %10s %10s %8s  %s\n", "canal", "tipo", "base avg", "actual", "delta%", "aviso");
    int regress = 0;
    if (fa != fb) { regress++; printf("REGRESION: numero de frames distinto (base %ld vs actual %ld)\n", fa, fb); }
    for (int j = 0; j < nBaseline; j++) {          // canales que DESAPARECIERON
        Sum *b = &base[j];
        Sum *s = NULL;
        for (int i = 0; i < nSums; i++)
            if (!strcmp(sums[i].name, b->name)) { s = &sums[i]; break; }
        if (!s) { regress++; printf("%-16s %-5s %10.3f %10s %8s  REGRESION (canal ausente)\n", b->name, b->type == 'c' ? "c" : b->type == 'g' ? "g" : "t", b->avg, "-", "-"); }
    }
    for (int i = 0; i < nSums; i++) {
        Sum *s = &sums[i];
        Sum *b = NULL;
        for (int j = 0; j < nBaseline; j++)
            if (!strcmp(base[j].name, s->name)) { b = &base[j]; break; }
        if (!b) { printf("%-16s %-5s %10s %10.3f %8s  NUEVO canal\n", s->name, s->type == 'c' ? "c" : s->type == 'g' ? "g" : "t", "-", s->avg, "-"); continue; }
        if (s->type == 'c') {
            if (s->total != b->total) { regress++; printf("%-16s %-5s %10ld %10ld %8s  REGRESION (contador exacto)\n", s->name, "c", b->total, s->total, "-"); }
            else printf("%-16s %-5s %10ld %10ld %8s  ok\n", s->name, "c", b->total, s->total, "-");
        } else {
            double floorMs = 0.05;
            double delta = s->avg - b->avg;
            double pct = (fabs(b->avg) > 1e-9) ? (delta / b->avg * 100.0) : 0.0;
            int bad = (delta > floorMs) && (pct > tol);
            if (bad) regress++;
            printf("%-16s %-5s %10.3f %10.3f %7.1f%%  %s\n", s->name, s->type == 'g' ? "g" : "t",
                   b->avg, s->avg, pct, bad ? "REGRESION" : "ok");
        }
    }
    printf("frames: base %ld vs actual %ld | %s\n", fa, fb, regress ? "REGRESION DETECTADA" : "sin regresiones");
    return regress ? 1 : 0;
}
