#ifndef RLIGHT_CORE_H
#define RLIGHT_CORE_H

// rlight_core v0.3 — nucleo reciclable del motor de iluminacion retro.
// Compartido por los componentes 2D (rlight2d) y 3D (rlight3d):
// luz comun, rejilla de niveles con estela, cuantizacion y gradiente.
// Ver docs/ANALISIS-RETRO.md.

#include "raylib.h"

#ifndef RL_MAX_LIGHTS
#define RL_MAX_LIGHTS 32
#endif
#define RL_GRAD_SIZE 256

// Luz compartida:
//   - 2D: x,y en pixeles de pantalla (z sin uso), radius en pixeles.
//   - 3D: x,z en unidades de mundo sobre el plano del suelo, y = altura,
//     radius en unidades de mundo.
typedef struct {
    bool active;
    float x, y, z;
    float radius;
    Color color;
    float intensity;      // 0..1
    float flicker;        // 0 = estable; 0.1..0.3 = antorcha
    float flickerSpeed;
    float seed;
} RLLight;

// Factor de parpadeo de una luz en el instante time (1 = sin cambio).
float RLC_Flicker(const RLLight *l, float time);

// Rejilla de luz acumulada. Acumulacion por MAXIMO (la luz estatica conserva
// su falloff exacto) + decaimiento por frame = estela al moverse.
typedef struct {
    int w, h;
    unsigned char *level; // nivel de luz 0..255 por celda
    unsigned char *cr, *cg, *cb; // color acumulado (capa aditiva 3D)
    int decay;            // 0..256 por frame; 0 = sin estela (limpieza total)
} RLGrid;

void RLC_InitGrid(RLGrid *g, int w, int h);
void RLC_FreeGrid(RLGrid *g);

// Llamar una vez por frame ANTES de splattear: aplica la estela (decae lo del
// frame anterior) o limpia si decay = 0.
void RLC_Frame(RLGrid *g);

// Estampa una luz radial en la rejilla (coordenadas de CELDA, centro c,cy,
// radio r en celdas). dy = altura extra en celdas (3D); 0 en 2D.
void RLC_Splat(RLGrid *g, float cx, float cy, float r, Color c,
               float intensity, float dy);

// Cuantiza los niveles en 'levels' escalones (0 = suave). Look retro.
void RLC_Quantize(RLGrid *g, int levels);

// Empaquetados a buffer RGBA (w*h*4, lo reserva el componente):
//   Veil: velo de oscuridad para blending alpha (rgb = ambiente,
//         a = oscuridad restante).
//   Glow: charco de luz para blending aditivo (rgb = color acumulado*gain,
//         a = nivel). gain > 1 para que el charco atraviese el velo.
void RLC_PackVeil(RLGrid *g, Color ambient, unsigned char *rgba);
void RLC_PackGlow(RLGrid *g, unsigned char *rgba, float gain);

// Degradado radial 256x256 para el brillo aditivo (generar UNA vez).
Texture2D RLC_GenGradient(int quality);

#endif // RLIGHT_CORE_H
