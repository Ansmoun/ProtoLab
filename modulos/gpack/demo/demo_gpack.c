/* demo_gpack.c — demo de 6 fases del módulo gpack (sin ventana):
 * el ciclo completo de export: construir paquete, escribir a disco,
 * releer como lo haría el juego, y verificar. Sale 0 solo si TODO pasó. */
#include "gpack.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int fases_ok = 0, fases_tot = 0;

#define INICIO(n) fases_tot++; printf("F%d %s: ", n, #n)
#define OK(cond)                                                        \
    do {                                                                \
        if (cond) { fases_ok++; printf("OK\n"); }                       \
        else printf("FALLO\n");                                         \
    } while (0)

#define PKG "/tmp/gpk_demo.gpk"

static uint8_t disco[512 * 1024];

int main(void)
{
    /* F1: construir el "juego" en memoria y escribir el paquete            */
    {
        INICIO(1);
        GPKBuilder* b = GPKB_New();
        char mapa[3000], config[256];
        for (int i = 0; i < 3000; i++)
            mapa[i] = (char)('a' + (i % 26));
        strcpy(config, "ancho=320\nalto=180\nidioma=es\n");
        uint8_t audio[1000];
        memset(audio, 0x77, sizeof(audio));
        GPKB_Add(b, "mapa_principal.bin", mapa, sizeof(mapa));
        GPKB_Add(b, "config.txt", config, (uint32_t)strlen(config));
        GPKB_Add(b, "musica.raw", audio, sizeof(audio));
        FILE* f = fopen(PKG, "wb");
        bool ok = f != NULL && GPKB_Write(b, f) == 0;
        fclose(f);
        /* el tamaño escrito EXACTO al presupuestado (TotalSize)            */
        FILE* g = fopen(PKG, "rb");
        size_t n = g ? fread(disco, 1, sizeof(disco), g) : 0;
        if (g)
            fclose(g);
        ok = ok && n == GPKB_TotalSize(b);
        printf("(%u bytes, 3 archivos) ", (unsigned)n);
        OK(ok);
        GPKB_Free(b);
    }

    /* F2: el juego monta el paquete y carga sus recursos                   */
    {
        INICIO(2);
        GPKPack* p = GPK_Mount(disco, (uint32_t)sizeof(disco));
        bool ok = p != NULL && GPK_Count(p) == 3;
        int32_t i = GPK_Find(p, "config.txt");
        ok = ok && i >= 0;
        const char* cfg = (const char*)GPK_Data(p, (uint32_t)i);
        ok = ok && cfg && strncmp(cfg, "ancho=320", 9) == 0;
        i = GPK_Find(p, "mapa_principal.bin");
        ok = ok && GPK_Size(p, (uint32_t)i) == 3000;
        const char* m = (const char*)GPK_Data(p, (uint32_t)i);
        ok = ok && m && m[0] == 'a' && m[2999] == (char)('a' + (2999 % 26));
        GPK_Unmount(p);
        OK(ok);
    }

    /* F3: orden y búsqueda binaria (tabla ordenada por nombre)             */
    {
        INICIO(3);
        GPKPack* p = GPK_Mount(disco, (uint32_t)sizeof(disco));
        bool ok = GPK_Find(p, "config.txt") < GPK_Find(p, "mapa_principal.bin")
               && GPK_Find(p, "mapa_principal.bin") < GPK_Find(p, "musica.raw")
               && GPK_Find(p, "zzz.no") == -1;
        /* búsqueda binaria: log2(3) comparaciones como máximo              */
        ok = ok && GPK_Find(p, "musica.raw") == 2;
        GPK_Unmount(p);
        OK(ok);
    }

    /* F4: hot-swap — un segundo paquete con un parche                      */
    {
        INICIO(4);
        GPKBuilder* parche = GPKB_New();
        const char* cfg2 = "ancho=640\nalto=360\nidioma=es\n";
        GPKB_Add(parche, "config.txt", cfg2, (uint32_t)strlen(cfg2));
        FILE* f = fopen("/tmp/gpk_parche.gpk", "wb");
        GPKB_Write(parche, f);
        fclose(f);
        FILE* g = fopen("/tmp/gpk_parche.gpk", "rb");
        size_t n = fread(disco, 1, sizeof(disco), g); /* reutiliza buffer    */
        fclose(g);
        GPKPack* p = GPK_Mount(disco, (uint32_t)n);
        bool ok = GPK_Count(p) == 1;
        const char* cfg = (const char*)GPK_Data(p, 0);
        ok = ok && cfg && strncmp(cfg, "ancho=640", 9) == 0;
        GPK_Unmount(p);
        GPKB_Free(parche);
        OK(ok);
        /* restaurar el paquete grande para F5/F6                           */
        f = fopen(PKG, "rb");
        n = fread(disco, 1, sizeof(disco), f);
        fclose(f);
    }

    /* F5: corrupción — magic pisado se rechaza, no se cuelga               */
    {
        INICIO(5);
        disco[0] = 'X';
        GPKPack* p = GPK_Mount(disco, (uint32_t)sizeof(disco));
        bool ok = p == NULL;
        disco[0] = 'G';
        disco[100] ^= 0xFF; /* byte del blob corrupto: el mount PASA (el       */
        /* formato es checksum-less por diseño v1: la integridad es de la  */
        /* capa de transporte; documentado en docs/MOTOR.md)               */
        p = GPK_Mount(disco, (uint32_t)sizeof(disco));
        ok = ok && p != NULL;
        GPK_Unmount(p);
        OK(ok);
    }

    /* F6: coste — montar y buscar 100k veces                               */
    {
        INICIO(6);
        clock_t t0 = clock();
        uint32_t suma = 0;
        for (int i = 0; i < 100000; i++) {
            GPKPack* p = GPK_Mount(disco, (uint32_t)sizeof(disco));
            suma += (uint32_t)GPK_Find(p, "musica.raw");
            GPK_Unmount(p);
        }
        double ms = 1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC;
        bool ok = suma == 2u * 100000u && ms < 500.0;
        printf("(100k mount+find %.1f ms) ", ms);
        OK(ok);
    }

    remove(PKG);
    printf("\ngpack demo: %d/%d fases OK\n", fases_ok, fases_tot);
    return (fases_ok == fases_tot) ? 0 : 1;
}
