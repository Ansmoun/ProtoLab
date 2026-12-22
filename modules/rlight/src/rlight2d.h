#ifndef RLIGHT2D_H
#define RLIGHT2D_H

// rlight2d v0.4 — componente de iluminacion retro 2D sobre rlight_core.
// Luces como componentes (punto/spot, estilo Quake, fade) + oclusores que
// proyectan sombras reales en el velo + emisores que se dibujan sobre el velo.
//
// Orden por frame:
//   BeginDrawing();
//       ...tu escena...
//       RL2D_ApplyDarkness();   // velo con sombras (oculta la escena)
//       ...tus emisores...      // lava, braseros, neon: se ven auto-iluminados
//       RL2D_ApplyGlows();      // brillo aditivo de color por luz
//   EndDrawing();
// (RL2D_Composite() = ApplyDarkness + ApplyGlows, para el caso sin emisores.)
//
// Ver docs/ENGINE.md y docs/ANALYSIS-RETRO.md.

#include "rlight_core.h"

#ifndef RL2D_GLOW
#define RL2D_GLOW 0.4f // fuerza del brillo aditivo de color (0 = sin brillo)
#endif

void RL2D_Init(int screenW, int screenH, float scale, Color ambient);
void RL2D_Shutdown(void);

void RL2D_SetAmbient(Color c);
void RL2D_SetQuality(int levels);      // 0 = suave; n = n escalones retro
void RL2D_SetSmooth(bool on);          // lightmap bilinear (defecto) o bloques retro
void RL2D_SetTrail(float persistence); // 0 = sin estela (defecto); 0.9 = larga

int  RL2D_AddLight(Vector2 pos, float radius, Color color, float intensity);
int  RL2D_AddTorch(Vector2 pos, float radius, Color color, float intensity, float flicker);
void RL2D_RemoveLight(int id);
void RL2D_ClearLights(void);
RLLight *RL2D_Get(int id);

// componentes de la luz
void RL2D_Move(int id, Vector2 pos);
void RL2D_Fade(int id, float target, float dur);              // subir/bajar con fade
void RL2D_PlayStyle(int id, const char *style, float fps);    // estilo Quake
void RL2D_SetSpot(int id, Vector2 dir, float apertureRad);    // convertir a spot
void RL2D_SetPoint(int id);                                   // volver a punto
void RL2D_SetOwner(int id, int owner);                        // emisor dueño (metadata)
void RL2D_SetBlocked(int id, bool blocked);                   // sombras sobre esta luz

// oclusores (proyectan sombras en el velo); en pixeles de pantalla
void RL2D_CarveOccluder(Rectangle r);
void RL2D_ClearOccluders(void);

void RL2D_ApplyDarkness(void); // velo de oscuridad con sombras
void RL2D_ApplyGlows(void);    // brillo aditivo de color
void RL2D_Composite(void);     // ApplyDarkness + ApplyGlows

#endif // RLIGHT2D_H
