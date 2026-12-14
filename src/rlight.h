#ifndef RLIGHT_H
#define RLIGHT_H

// rlight v0.1 — motor de iluminacion retro para raylib
//
// Tecnica: lightmap de baja resolucion (multiply) + sprites de degradado
// radial precalculados (aditivo) + color ambiente ("paleta nocturna").
// Sin shaders, sin malloc por frame. Ver docs/ANALISIS-RETRO.md.

#include "raylib.h"

#ifndef RL_MAX_LIGHTS
#define RL_MAX_LIGHTS 32
#endif
#define RL_GRAD_SIZE 256

typedef struct {
    bool active;
    Vector2 pos;          // centro, en pixeles de pantalla
    float radius;         // radio, en pixeles de pantalla
    Color color;          // color de la luz (el alpha lo fija intensity)
    float intensity;      // 0..1
    float flicker;        // 0 = estable; 0.1..0.3 = antorcha
    float flickerSpeed;
    float seed;
} RLLight;

typedef struct {
    int screenW, screenH;
    int mapW, mapH;       // resolucion del lightmap
    float scale;          // mapW = screenW * scale
    unsigned char *levels; // luz acumulada por celda (CPU, mapW*mapH)
    Image img;            // buffer del velo para UpdateTexture
    Texture2D map;        // textura del velo (se sube por frame)
    Texture2D grad;       // degradado radial para el brillo aditivo
    int quality;          // 0 = suave; n = n niveles discretos (look retro)
    Color ambient;        // color global de oscuridad (alpha forzado a 255)
    float darkness;       // 0..1, derivado de ambient
    RLLight lights[RL_MAX_LIGHTS];
} RLLightEngine;

// scale 0.25 = lightmap a 1/4 de resolucion (recomendado; 0.5 = mas fino)
void RL_Init(int screenW, int screenH, float scale, Color ambient);
void RL_Shutdown(void);

void RL_SetAmbient(Color c);
void RL_SetQuality(int levels); // 0 = degradado suave; 4..16 = cuantizado

int  RL_AddLight(Vector2 pos, float radius, Color color, float intensity);
int  RL_AddTorch(Vector2 pos, float radius, Color color, float intensity, float flicker);
void RL_RemoveLight(int id);
void RL_ClearLights(void);
RLLight *RL_Get(int id);

// Llamar DESPUES de dibujar la escena, dentro de BeginDrawing()/EndDrawing().
// Oscurece la escena con el color ambiente y estampa cada luz.
void RL_Composite(void);

// Textura del lightmap en crudo (velo de oscuridad; para debug/postproceso).
Texture2D RL_GetMapTexture(void);

#endif // RLIGHT_H
