#ifndef RLIGHT2D_H
#define RLIGHT2D_H

// rlight2d v0.3 — componente de iluminacion retro 2D sobre rlight_core.
// Uso: dibuja tu escena y llama RL2D_Composite() antes de EndDrawing().
// Ver docs/ANALISIS-RETRO.md.

#include "rlight_core.h"

#ifndef RL2D_GLOW
#define RL2D_GLOW 0.4f // fuerza del brillo aditivo de color (0 = sin brillo)
#endif

void RL2D_Init(int screenW, int screenH, float scale, Color ambient);
void RL2D_Shutdown(void);

void RL2D_SetAmbient(Color c);
void RL2D_SetQuality(int levels);      // 0 = suave; n = n escalones retro
void RL2D_SetTrail(float persistence); // 0 = sin estela (defecto); 0.9 = larga

int  RL2D_AddLight(Vector2 pos, float radius, Color color, float intensity);
int  RL2D_AddTorch(Vector2 pos, float radius, Color color, float intensity, float flicker);
void RL2D_RemoveLight(int id);
void RL2D_ClearLights(void);
RLLight *RL2D_Get(int id);

// Velo de oscuridad + brillo de color, en coordenadas de pantalla.
void RL2D_Composite(void);

#endif // RLIGHT2D_H
