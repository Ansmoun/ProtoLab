/* gshadows — mapas de sombras direccionales (F3 #11, catálogo §6.10).
 * Capa matemática headless: splits log-uniformes, base de luz ortonormal,
 * fit del slice de cámara con texel snap, matrices world->shadow por
 * cascada, selección de cascada y test de receptor con bias. El raster
 * del mapa es del backend. Sin raylib, sin malloc, determinista.
 */
#ifndef GSHADOWS_H
#define GSHADOWS_H

#include <stddef.h>
#include <stdint.h>

#define GSH_MAX_CASCADAS 3      /* techo del catálogo: 2-3 */
#define GSH_MAPA_DEF     1024

typedef struct {
    float dir[3];        /* dirección de la luz (hacia la escena), no cero */
    float esquinas[8][3];/* frustum de cámara en mundo: 0-3 near, 4-7 far */
    float cerca, lejos;  /* distancias de vista del frustum (near/far) */
    uint32_t cascadas;   /* 2..3 */
    uint32_t mapa;       /* 0 = 1024 */
    float lambda;        /* 0 = splits uniformes, 1 = logarítmicos */
    float bias_const;    /* default 0.0015 (profundidad [0,1]) */
    float bias_slope;    /* escala por pendiente, default 1.0 */
} GSH_Config;

typedef struct { float m[16]; } GSH_Mat;   /* column-major */

typedef struct {
    uint32_t ncascadas;
    uint32_t mapa;
    float    split[GSH_MAX_CASCADAS + 1];  /* distancias de vista, asc */
    GSH_Mat  vista_luz;
    GSH_Mat  proj[GSH_MAX_CASCADAS];
    GSH_Mat  total[GSH_MAX_CASCADAS];      /* proj*vista: world->shadow */
    float    texel[GSH_MAX_CASCADAS];      /* tamaño de texel en mundo */
} GSH_Resultado;

typedef enum {
    GSH_OK = 0,
    GSH_ERR_ARGS,
    GSH_ERR_LLENO
} GSH_Result;

GSH_Result GSH_Calcular(const GSH_Config* c, GSH_Resultado* out);
uint32_t   GSH_CascadaDe(const GSH_Resultado* r, float z_vista);
GSH_Result GSH_Coord(const GSH_Resultado* r, uint32_t cascada,
                     const float p[3], float uvz[3]);
int        GSH_EnSombra(const GSH_Config* c, float z_mapa,
                        float z_recibido, float pendiente);
const char* GSH_ResultStr(GSH_Result r);

#endif /* GSHADOWS_H */
