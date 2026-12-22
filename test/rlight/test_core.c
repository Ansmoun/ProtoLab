// test_core — prueba sin ventana del nucleo rlight (logica pura de CPU).
// Verifica: niveles de light styles de Quake, fade (subir/bajar), sombras por
// oclusion (raycast LOS), luces que atraviesan oclusores, spots y cuantizado.
//
//   make test && ./build/test_core

#include "../../modules/rlight/src/rlight_core.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;

// stubs: la prueba no abre ventana; RLC_GenGradient (textures) no se usa aqui
Image GenImageColor(int width, int height, Color color);
Texture2D LoadTextureFromImage(Image image);
void UnloadImage(Image image);
Image GenImageColor(int width, int height, Color color) { (void)width; (void)height; (void)color; return (Image){0}; }
Texture2D LoadTextureFromImage(Image image) { (void)image; return (Texture2D){0}; }
void UnloadImage(Image image) { (void)image; }

#define CHECK(cond, msg)                                                   \
    do {                                                                   \
        if (cond) printf("  ok  %s\n", msg);                               \
        else { printf("  FALLO %s\n", msg); failures++; }                    \
    } while (0)

static void test_styles(void)
{
    printf("light styles de Quake:\n");
    RLLight l = {0};
    l.intensity = 1.0f;
    l.styleFps = 8.0f;

    l.style = RL_STYLE_NORMAL;
    CHECK(fabsf(RLC_Effective(&l, 0.0f) - 12.0f / 25.0f) < 0.01f, "RL_STYLE_NORMAL = 'm' = 12/25");

    l.style = RL_STYLE_SLOW_STROBE;
    float off = RLC_Effective(&l, 0.0f);
    float on = RLC_Effective(&l, 1.0f);
    CHECK(off < 0.05f, "SLOW_STROBE apagada en t=0 ('a')");
    CHECK(on > 0.95f, "SLOW_STROBE encendida en t=1s ('z', 8 fps)");

    l.style = RL_STYLE_FLUORESCENT;
    l.styleFps = 12.0f;
    float f0 = RLC_Effective(&l, 0.0f);
    float f1 = RLC_Effective(&l, 2.5f / 12.0f); // indice 2 = a
    CHECK(f0 > 0.45f && f1 < 0.1f, "FLUORESCENTE alterna m/a a 12 fps");

    l.style = 0;
    l.flicker = 0.5f;
    float fk = RLC_Effective(&l, 1.37f);
    CHECK(fk > 0.2f && fk < 1.8f, "flicker analogico acota 1+-flicker");
}

static void test_fade(void)
{
    printf("fade (subir/bajar intensidad):\n");
    RLLight l = {0};
    l.intensity = 0.0f;
    RLC_Fade(&l, 1.0f, 2.0f, 0.0f);
    CHECK(l.fading, "fade-in lanzado");
    RLC_LightTick(&l, 1.0f);
    CHECK(fabsf(RLC_Effective(&l, 0.0f) - 0.5f) < 0.02f, "a mitad de camino en 1s de 2s");
    RLC_LightTick(&l, 1.0f);
    CHECK(fabsf(l.intensity - 1.0f) < 0.02f && !l.fading, "llega al target y termina");
    RLC_Fade(&l, 0.0f, 1.0f, 0.0f);
    RLC_LightTick(&l, 0.5f);
    CHECK(fabsf(RLC_Effective(&l, 0.0f) - 0.5f) < 0.02f, "fade-out simetrico");
}

static void test_shadows(void)
{
    printf("oclusion y sombras (raycast LOS):\n");
    RLGrid g;
    RLC_InitGrid(&g, 64, 64);

    // luz punto en (16,32), radio 12; muro vertical en x=24 (y 8..56)
    RLC_SplatInfo si = {0};
    si.cx = 16.0f; si.cy = 32.0f; si.r = 12.0f;
    si.color = (Color){ 255, 200, 100, 255 }; si.intensity = 1.0f;
    si.type = RL_LIGHT_POINT;
    RLC_Splat(&g, &si);

    RLC_Frame(&g);
    for (int y = 8; y < 56; y++)
        RLC_SetOcc(&g, 24, y, 1);
    memset(g.level, 0, 64 * 64);
    RLC_Splat(&g, &si);

    int front = g.level[32 * 64 + 20]; // entre luz y muro
    int behind = g.level[32 * 64 + 27]; // detras del muro, dentro del radio
    int face = g.level[32 * 64 + 24];   // cara iluminada del muro
    CHECK(front > 100, "nivel alto frente al muro");
    CHECK(face > 0, "el muro recibe luz en su cara");
    CHECK(behind == 0, "nivel 0 en sombra detras del muro");

    // luz que atraviesa oclusores (SetBlocked(false))
    si.ignoreOcc = 1;
    memset(g.level, 0, 64 * 64);
    RLC_Splat(&g, &si);
    CHECK(g.level[32 * 64 + 27] > 0, "ignoreOcc atraviesa el muro");

    // spot: cono hacia +x no ilumina hacia -x
    RLC_ClearOcc(&g);
    memset(g.level, 0, 64 * 64);
    si.ignoreOcc = 0;
    si.type = RL_LIGHT_SPOT;
    si.dirx = 1.0f; si.diry = 0.0f;
    si.cosAp = cosf(0.5f);
    RLC_Splat(&g, &si);
    CHECK(g.level[32 * 64 + 24] > 0, "spot ilumina dentro del cono");
    CHECK(g.level[32 * 64 + 40] == 0, "spot no ilumina fuera del cono");

    RLC_FreeGrid(&g);
}

static void test_cuantizado(void)
{
    printf("cuantizado retro:\n");
    RLGrid g;
    RLC_InitGrid(&g, 8, 8);
    for (int i = 0; i < 64; i++) g.level[i] = (unsigned char)(i * 4);
    RLC_Quantize(&g, 4);
    int seen[256] = {0}, different = 0;
    for (int i = 0; i < 64; i++)
        if (!seen[g.level[i]]) { seen[g.level[i]] = 1; different++; }
    CHECK(different > 0 && different <= 5, "levels=4 -> maximo 5 valores (incluye 0)");
    RLC_FreeGrid(&g);
}

static void test_disk(void)
{
    printf("disco de luz sin huecos (densidad de rayos por radio):\n");
    RLGrid g;
    RLC_InitGrid(&g, 224, 224);

    RLC_SplatInfo si = {0};
    si.cx = 111.5f; si.cy = 111.5f; si.r = 105.0f; // radio real de la antorcha
    si.color = (Color){ 255, 255, 255, 255 }; si.intensity = 1.0f;
    si.type = RL_LIGHT_POINT;

    RLC_Splat(&g, &si);
    RLC_Frame(&g);
    RLC_SetOcc(&g, 211, 111, 1); // un oclusor en el borde: activa el raycast
    memset(g.level, 0, 224 * 224);
    RLC_Splat(&g, &si);

    int huecos = 0;
    for (int y = 6; y < 218; y++) {
        int ady = y - 111; if (ady < 0) ady = -ady;
        if (ady <= 8) continue; // franja de la sombra del oclusor
        for (int x = 6; x < 218; x++) {
            float dx = (float)x + 0.5f - 111.5f;
            float dy = (float)y + 0.5f - 111.5f;
            if (dx * dx + dy * dy > 102.0f * 102.0f) continue;
            if (g.level[y * 224 + x] == 0) huecos++;
        }
    }
    CHECK(huecos == 0, "el halo cierra completo: sin radios oscuros entre rayos");

    RLC_FreeGrid(&g);
}

int main(void)
{
    printf("rlight_core: prueba sin ventana\n");
    test_styles();
    test_fade();
    test_shadows();
    test_disk();
    test_cuantizado();
    if (failures) { printf("\n%d fallos\n", failures); return 1; }
    printf("\ntodo ok\n");
    return 0;
}
