// golden_diff — comparacion por PIXEL de dos capturas (tests de oro GPU).
// Uso: golden_diff a.png b.png [tol] [maxPct]
//   tol    = diferencia maxima tolerada por canal (defecto 0)
//   maxPct = % maximo de pixeles que pueden exceder tol (defecto 0 = ninguno)
// Sale 0 si la captura esta DENTRO del umbral; 1 si no; 2 si hay error.
// Solo CPU: usa LoadImage de raylib (el mismo decodificador del motor).
#include "raylib.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "uso: %s a.png b.png [tol] [maxPct]\n", argv[0]);
        return 2;
    }
    int tol = (argc > 3) ? atoi(argv[3]) : 0;
    double maxPct = (argc > 4) ? atof(argv[4]) : 0.0;

    Image a = LoadImage(argv[1]);
    Image b = LoadImage(argv[2]);
    if (!a.data || !b.data) {
        fprintf(stderr, "FALLO: no se pudo cargar %s / %s\n", argv[1], argv[2]);
        return 2;
    }
    if (a.width != b.width || a.height != b.height) {
        printf("GOLDEN FALLO tamano: %dx%d vs %dx%d\n",
               a.width, a.height, b.width, b.height);
        return 1;
    }
    // comparar en RGBA8 (normaliza formatos)
    Color *ca = LoadImageColors(a);
    Color *cb = LoadImageColors(b);
    long n = (long)a.width * a.height;
    long changed = 0;
    int maxd = 0;
    for (long i = 0; i < n; i++) {
        int dr = abs((int)ca[i].r - (int)cb[i].r);
        int dg = abs((int)ca[i].g - (int)cb[i].g);
        int db = abs((int)ca[i].b - (int)cb[i].b);
        int d = (dr > dg) ? dr : dg;
        if (db > d) d = db;
        if (d > maxd) maxd = d;
        if (d > tol) changed++;
    }
    double pct = 100.0 * (double)changed / (double)n;
    printf("GOLDEN pixeles=%ld maxDif=%d fueraDeTol=%ld (%.4f%%, umbral %.4f%%)\n",
           n, maxd, changed, pct, maxPct);
    UnloadImageColors(ca);
    UnloadImageColors(cb);
    UnloadImage(a);
    UnloadImage(b);
    return (pct <= maxPct) ? 0 : 1;
}
