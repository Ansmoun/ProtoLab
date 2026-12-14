#ifndef RLIGHT3D_H
#define RLIGHT3D_H

// rlight3d v0.3 — componente de iluminacion retro 3D sobre rlight_core.
// Tecnica Diablo 1 (2.5D): charcos de luz acumulados en una rejilla del
// plano del suelo (con estela al moverse) + billboards aditivos en la
// posicion de cada luz + velo de oscuridad uniforme en pantalla.
//
// Uso dentro del frame:
//   BeginMode3D(cam);
//       ...dibuja tu escena (suelo incluido)...
//       RL3D_ApplyFloor();            // charcos de luz aditivos sobre el suelo
//       RL3D_ApplyGlows(cam);         // billboards aditivos (opcional)
//   EndMode3D();
//   RL3D_ApplyVeil();                 // velo de oscuridad en pantalla
//
// Ver docs/ANALISIS-RETRO.md.

#include "rlight_core.h"

#ifndef RL3D_GLOW
#define RL3D_GLOW 0.35f // fuerza del billboard aditivo (0 = sin billboards)
#endif

#ifndef RL3D_POOL_GAIN
#define RL3D_POOL_GAIN 2.0f // ganancia del charco de luz (atraviesa el velo)
#endif

#ifndef RL3D_VEIL
#define RL3D_VEIL 0.5f // fraccion de 'ambient' que oscurece la pantalla
#endif

// Rectangulo de mundo cubierto por la rejilla del suelo (y = 0).
void RL3D_Init(float minX, float minZ, float maxX, float maxZ, int cells, Color ambient);
void RL3D_Shutdown(void);

void RL3D_SetAmbient(Color c);
void RL3D_SetQuality(int levels);      // 0 = suave; n = n escalones retro
void RL3D_SetTrail(float persistence); // 0 = sin estela (defecto); 0.9 = larga

int  RL3D_AddLight(Vector3 pos, float radius, Color color, float intensity);
int  RL3D_AddTorch(Vector3 pos, float radius, Color color, float intensity, float flicker);
void RL3D_RemoveLight(int id);
void RL3D_ClearLights(void);
RLLight *RL3D_Get(int id);

void RL3D_ApplyFloor(void);        // dentro de BeginMode3D, tras la escena
void RL3D_ApplyGlows(Camera cam);  // dentro de BeginMode3D, tras ApplyFloor
void RL3D_ApplyVeil(void);         // fuera de BeginMode3D (pantalla)

#endif // RLIGHT3D_H
