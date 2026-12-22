// rlp_raylib.h — capa fina de Post-proceso: RT ping-pong + un pase GLSL por
// efecto activo, con UNIFORME DE INTENSIDAD (lo que los ejemplos de raylib
// no traen). Los shaders son las tecnicas de la epoca (docs/ENGINE.md):
// cuantizar -> dither Bayer 4x4 -> scanline -> vineta, matematica minima.
//
// Uso por frame:
//     RLPP_Load();                          // una vez (compila los shaders)
//     ... RLP_Tick() del nucleo ...
//     RLPP_BeginScene();                    // BeginTextureMode: dibuja TU escena
//         ...tu escena...
//     RLPP_EndScene();                      // aplica la cadena activa y pinta
//
// La cadena activa la decide el nucleo (RLP_Get): el orden, la intensidad y
// la degradacion ya vinieron resueltos.

#ifndef RLP_RAYLIB_H
#define RLP_RAYLIB_H

#include "raylib.h"
#include "rlgl.h"
#include "rlp.h"
#include <stdlib.h>

// shader estandar de raylib 330 con UV (el default no pasa uv al fragmento).
// OJO: el uniforme MVP se llama "mvp" — es el nombre que rlgl busca para
// subir la matriz en rlglDraw (RL_DEFAULT_SHADER_UNIFORM_NAME_MVP); con otro
// nombre la localizacion queda -1 y la matriz nunca se sube (vertices
// colapsados = pantalla negra, bug verificado en GL 3.3 real).
static const char *RLPP_VS =
"#version 330\n"
"in vec3 vertexPosition; in vec2 vertexTexCoord;"
"out vec2 fragTexCoord; out vec2 fragPos;"
"uniform mat4 mvp;"
"void main(){ fragTexCoord = vertexTexCoord; fragPos = vertexPosition.xy;"
" gl_Position = mvp * vec4(vertexPosition, 1.0); }";

// cuantizacion: niveles = 8 (intensity 1) .. 32 (intensity 0.something)
static const char *RLPP_FS_QUANTIZE =
"#version 330\n"
"in vec2 fragTexCoord; in vec2 fragPos; out vec4 finalColor;"
"uniform sampler2D texture0; uniform float intensity;"
"void main(){ vec4 c = texture(texture0, fragTexCoord);"
" float lv = mix(48.0, 8.0, clamp(intensity,0.0,1.0));"
" vec3 q = floor(c.rgb * lv + 0.5) / lv;"
" finalColor = vec4(mix(c.rgb, q, clamp(intensity*2.0,0.0,1.0)), c.a); }";

// dither ordenado Bayer 4x4 ANTES de cuantizar (la epoca: sin el, bandas)
static const char *RLPP_FS_DITHER =
"#version 330\n"
"in vec2 fragTexCoord; in vec2 fragPos; out vec4 finalColor;"
"uniform sampler2D texture0; uniform float intensity;"
"float bayer(vec2 p){ int x=int(mod(p.x,4.0)), y=int(mod(p.y,4.0));"
" int m[16]=int[16](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);"
" return (float(m[y*4+x])+0.5)/16.0; }"
"void main(){ vec4 c = texture(texture0, fragTexCoord);"
" float lv = mix(48.0, 12.0, clamp(intensity,0.0,1.0));"
" vec3 d = c.rgb + (bayer(fragPos)-0.5)/lv;"
" d = floor(d * lv + 0.5) / lv;"
" finalColor = vec4(mix(c.rgb, d, clamp(intensity,0.0,1.0)), c.a); }";

// paleta fija: 4 bits por canal (16 niveles) estilo VGA, mezclada por intensidad
static const char *RLPP_FS_PALETTE =
"#version 330\n"
"in vec2 fragTexCoord; in vec2 fragPos; out vec4 finalColor;"
"uniform sampler2D texture0; uniform float intensity;"
"void main(){ vec4 c = texture(texture0, fragTexCoord);"
" vec3 p = floor(c.rgb * 16.0 + 0.5) / 16.0;"
" finalColor = vec4(mix(c.rgb, p, clamp(intensity,0.0,1.0)), c.a); }";

// scanline: oscurece lineas alternas; grosor crece con la intensidad
static const char *RLPP_FS_SCANLINE =
"#version 330\n"
"in vec2 fragTexCoord; in vec2 fragPos; out vec4 finalColor;"
"uniform sampler2D texture0; uniform float intensity; uniform vec2 resolution;"
"void main(){ vec4 c = texture(texture0, fragTexCoord);"
" float line = mod(fragPos.y, 3.0);"
" float dark = line < mix(0.8, 1.8, clamp(intensity,0.0,1.0)) ? 1.0-intensity*0.45 : 1.0;"
" finalColor = vec4(c.rgb * mix(1.0, dark, clamp(intensity*3.0,0.0,1.0)), c.a); }";

// vineta radial (overlay de la epoca): radio y fuerza crecen con intensidad
static const char *RLPP_FS_VIGNETTE =
"#version 330\n"
"in vec2 fragTexCoord; in vec2 fragPos; out vec4 finalColor;"
"uniform sampler2D texture0; uniform float intensity; uniform vec2 resolution;"
"void main(){ vec4 c = texture(texture0, fragTexCoord);"
" vec2 rel = (fragPos / resolution) * 2.0 - 1.0;"
" float r = length(rel);"
" float v = smoothstep(mix(1.6, 0.9, clamp(intensity,0.0,1.0)), 0.35, r);"
" finalColor = vec4(c.rgb * mix(1.0, v, clamp(intensity*1.5,0.0,1.0)), c.a); }";

// bloom (F3): bright-pass a 1/4 de res, blur separable H/V, composite
// aditivo — la tecnica barata de la epoca; el umbral crece con la intensidad
static const char *RLPP_FS_BRIGHT =
"#version 330\n"
"in vec2 fragTexCoord; in vec2 fragPos; out vec4 finalColor;"
"uniform sampler2D texture0; uniform float intensity;"
"void main(){ vec4 c = texture(texture0, fragTexCoord);"
" float l = dot(c.rgb, vec3(0.299, 0.587, 0.114));"
" float th = mix(0.75, 0.25, clamp(intensity, 0.0, 1.0));"
" float m = smoothstep(th, th + 0.35, l);"
" finalColor = vec4(c.rgb * m, 1.0); }";

static const char *RLPP_FS_BLUR =
"#version 330\n"
"in vec2 fragTexCoord; in vec2 fragPos; out vec4 finalColor;"
"uniform sampler2D texture0; uniform vec2 texel; uniform vec2 direction;"
"void main(){ vec4 c = texture(texture0, fragTexCoord) * 0.288;"
" c += texture(texture0, fragTexCoord + texel * direction * 1.3846) * 0.238;"
" c += texture(texture0, fragTexCoord - texel * direction * 1.3846) * 0.238;"
" c += texture(texture0, fragTexCoord + texel * direction * 3.2308) * 0.093;"
" c += texture(texture0, fragTexCoord - texel * direction * 3.2308) * 0.093;"
" finalColor = c; }";

typedef struct {
    Shader quantize, dither, palette, scanline, vignette;
    Shader bright, blurH, blurV;
    RenderTexture2D rt[2];
    RenderTexture2D bloom[2];   /* quarter-res: bright/blurA/blurB */
    int loaded, rtW, rtH;
    float escala;               /* resolucion de RT relativa a la ventana */
} RLPP;

static RLPP RLPP_S = { 0 };

static inline Shader RLPP_LoadFS(const char *fs)
{
    return LoadShaderFromMemory(RLPP_VS, fs);
}

/* Media resolucion por defecto (0.5): cada pase fullscreen cuesta 4x menos
 * fill-rate y el look retro del neon lo admite bien. Override con la
 * variable de entorno PONG_FXSCALE (0.25..1.0). */
static inline float RLPP_Escala(void)
{
    if (RLPP_S.escala > 0.0f) return RLPP_S.escala;
    float e = 0.5f;
    const char* env = getenv("PONG_FXSCALE");
    if (env) {
        float v = (float)atof(env);
        if (v >= 0.25f && v <= 1.0f) e = v;
    }
    RLPP_S.escala = e;
    return e;
}

static inline void RLPP_EnsureRT(int w, int h)
{
    float e = RLPP_Escala();
    int sw = (int)(w * e), sh = (int)(h * e);
    if (sw < 160) sw = 160;
    if (sh < 100) sh = 100;
    if (RLPP_S.loaded && RLPP_S.rtW == sw && RLPP_S.rtH == sh) return;
    if (RLPP_S.loaded) { UnloadRenderTexture(RLPP_S.rt[0]); UnloadRenderTexture(RLPP_S.rt[1]);
        UnloadRenderTexture(RLPP_S.bloom[0]); UnloadRenderTexture(RLPP_S.bloom[1]); }
    RLPP_S.rt[0] = LoadRenderTexture(sw, sh);
    RLPP_S.rt[1] = LoadRenderTexture(sw, sh);
    int bw = sw / 4 > 32 ? sw / 4 : 32, bh = sh / 4 > 24 ? sh / 4 : 24;
    RLPP_S.bloom[0] = LoadRenderTexture(bw, bh);
    RLPP_S.bloom[1] = LoadRenderTexture(bw, bh);
    RLPP_S.rtW = sw; RLPP_S.rtH = sh;
    RLPP_S.loaded = 1;
}

static inline void RLPP_Load(void)
{
    RLPP_S.quantize  = RLPP_LoadFS(RLPP_FS_QUANTIZE);
    RLPP_S.dither    = RLPP_LoadFS(RLPP_FS_DITHER);
    RLPP_S.palette   = RLPP_LoadFS(RLPP_FS_PALETTE);
    RLPP_S.scanline  = RLPP_LoadFS(RLPP_FS_SCANLINE);
    RLPP_S.vignette  = RLPP_LoadFS(RLPP_FS_VIGNETTE);
    RLPP_S.bright    = RLPP_LoadFS(RLPP_FS_BRIGHT);
    RLPP_S.blurH     = RLPP_LoadFS(RLPP_FS_BLUR);
    RLPP_S.blurV     = RLPP_LoadFS(RLPP_FS_BLUR);
}

static inline void RLPP_Unload(void)
{
    if (!RLPP_S.loaded) return;
    UnloadShader(RLPP_S.quantize); UnloadShader(RLPP_S.dither);
    UnloadShader(RLPP_S.palette);  UnloadShader(RLPP_S.scanline);
    UnloadShader(RLPP_S.vignette); UnloadShader(RLPP_S.bright);
    UnloadShader(RLPP_S.blurH);    UnloadShader(RLPP_S.blurV);
    UnloadRenderTexture(RLPP_S.rt[0]); UnloadRenderTexture(RLPP_S.rt[1]);
    RLPP_S.loaded = 0;
}

static inline void RLPP_BeginScene(void)
{
    RLPP_EnsureRT(GetScreenWidth(), GetScreenHeight());
    BeginTextureMode(RLPP_S.rt[0]);
    /* Contrato: la escena se dibuja en coordenadas de VENTANA aunque el RT
     * sea de menor resolucion (0.5 por defecto): se escala la proyeccion
     * para que BeginTextureMode no recorte al tamano del RT (bug verificado
     * en GL 4.5 real: la escena quedaba confinada al cuadrante superior). */
    rlMatrixMode(RL_PROJECTION);
    rlPushMatrix();
    rlScalef(RLPP_S.rtW / (float)GetScreenWidth(),
             RLPP_S.rtH / (float)GetScreenHeight(), 1.0f);
    rlMatrixMode(RL_MODELVIEW);
    ClearBackground(BLANK);
}

// aplica UN efecto activo de entrada src a dst (ping-pong)
static inline void RLPP_ApplyPass(Shader sh, Texture2D src, RenderTexture2D dst, float intensity)
{
    Vector2 res = { (float)RLPP_S.rtW, (float)RLPP_S.rtH };
    SetShaderValue(sh, GetShaderLocation(sh, "intensity"), &intensity, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, GetShaderLocation(sh, "resolution"), &res, SHADER_UNIFORM_VEC2);
    BeginTextureMode(dst);
    ClearBackground(BLANK);
    BeginShaderMode(sh);
    DrawTexturePro(src, (Rectangle){ 0, 0, (float)src.width, -(float)src.height },
                   (Rectangle){ 0, 0, (float)RLPP_S.rtW, (float)RLPP_S.rtH },
                   (Vector2){ 0, 0 }, 0.0f, WHITE);
    EndShaderMode();
    EndTextureMode();
}

/* bloom: bright → blur H → blur V sobre los RT quarter-res */
static inline Texture2D RLPP_Bloom(Texture2D src, float intensity)
{
    Texture2D b = RLPP_S.bloom[0].texture;
    // bright-pass a quarter
    SetShaderValue(RLPP_S.bright, GetShaderLocation(RLPP_S.bright, "intensity"),
                   &intensity, SHADER_UNIFORM_FLOAT);
    BeginTextureMode(RLPP_S.bloom[0]);
    ClearBackground(BLANK);
    BeginShaderMode(RLPP_S.bright);
    DrawTexturePro(src, (Rectangle){ 0, 0, (float)src.width, -(float)src.height },
                   (Rectangle){ 0, 0, (float)b.width, (float)b.height },
                   (Vector2){ 0, 0 }, 0.0f, WHITE);
    EndShaderMode();
    EndTextureMode();
    // blur separable H/V (5 taps, mismo shader con direccion distinta)
    Vector2 texel = { 1.0f / b.width, 1.0f / b.height };
    Vector2 dirh = { 1, 0 }, dirv = { 0, 1 };
    SetShaderValue(RLPP_S.blurH, GetShaderLocation(RLPP_S.blurH, "texel"),
                   &texel, SHADER_UNIFORM_VEC2);
    SetShaderValue(RLPP_S.blurV, GetShaderLocation(RLPP_S.blurV, "texel"),
                   &texel, SHADER_UNIFORM_VEC2);
    for (int i = 0; i < 1; i++) {
        Texture2D in = RLPP_S.bloom[0].texture;
        SetShaderValue(RLPP_S.blurH, GetShaderLocation(RLPP_S.blurH, "direction"),
                       &dirh, SHADER_UNIFORM_VEC2);
        BeginTextureMode(RLPP_S.bloom[1]);
        ClearBackground(BLANK);
        BeginShaderMode(RLPP_S.blurH);
        DrawTexturePro(in, (Rectangle){ 0, 0, (float)in.width, (float)in.height },
                       (Rectangle){ 0, 0, (float)b.width, (float)b.height },
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
        EndShaderMode(); EndTextureMode();
        in = RLPP_S.bloom[1].texture;
        SetShaderValue(RLPP_S.blurV, GetShaderLocation(RLPP_S.blurV, "direction"),
                       &dirv, SHADER_UNIFORM_VEC2);
        BeginTextureMode(RLPP_S.bloom[0]);
        ClearBackground(BLANK);
        BeginShaderMode(RLPP_S.blurV);
        DrawTexturePro(in, (Rectangle){ 0, 0, (float)in.width, (float)in.height },
                       (Rectangle){ 0, 0, (float)b.width, (float)b.height },
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
        EndShaderMode(); EndTextureMode();
    }
    return RLPP_S.bloom[0].texture;
}

static inline void RLPP_EndScene(void)
{
    /* El flush del batch ocurre DENTRO de EndTextureMode y sube la matriz
     * vigente: la proyeccion escalada debe seguir en la cima al cerrar el
     * RT; se revienta la pila DESPUES (orden verificado en GL 4.5 real). */
    EndTextureMode();
    rlMatrixMode(RL_PROJECTION);
    rlPopMatrix();
    rlMatrixMode(RL_MODELVIEW);
    Texture2D cur = RLPP_S.rt[0].texture;
    int dst = 1;
    int bloomOn = 0; float bloomI = 0.0f;
    // la cadena se recorre POR POSICION (orden en datos, alfa-AB)
    for (int i = 0; i < RLP_N(); i++) {
        RLP_Eff e;
        if (!RLP_GetAt(i, &e) || !e.active) continue;
        if (e.type == RLP_BLOOM) { bloomOn = 1; bloomI = e.intensity; continue; }
        Shader sh = { 0 };
        switch (e.type) {
            case RLP_QUANTIZE:  sh = RLPP_S.quantize;  break;
            case RLP_DITHER:    sh = RLPP_S.dither;    break;
            case RLP_PALETTE:   sh = RLPP_S.palette;   break;
            case RLP_SCANLINE:  sh = RLPP_S.scanline;  break;
            case RLP_VIGNETTE:  sh = RLPP_S.vignette;  break;
        }
        if (sh.id == 0) continue;
        RLPP_ApplyPass(sh, cur, RLPP_S.rt[dst % 2], e.intensity);
        cur = RLPP_S.rt[dst % 2].texture;
        dst++;
    }
    BeginDrawing();
    // pinta el resultado a pantalla (volteado Y: RT de raylib)
    DrawTexturePro(cur, (Rectangle){ 0, 0, (float)cur.width, -(float)cur.height },
                   (Rectangle){ 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() },
                   (Vector2){ 0, 0 }, 0.0f, WHITE);
    // composite aditivo del bloom (1/4 res, bilinear del sampler lo expande)
    if (bloomOn) {
        Texture2D bl = RLPP_Bloom(cur, bloomI);
        BeginBlendMode(BLEND_ADDITIVE);
        DrawTexturePro(bl, (Rectangle){ 0, 0, (float)bl.width, (float)bl.height },
                       (Rectangle){ 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() },
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
        EndBlendMode();
    }
    // overlay de transicion (RLPX): DESPUES de toda la cadena
    int aq = RLPX_AlphaQ8();
    if (aq > 0) {
        unsigned char a = (unsigned char)aq;
        Color oc = (RLPX_Type() == RLPX_FLASH)
                 ? (Color){ 255, 255, 255, a } : (Color){ 0, 0, 0, a };
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), oc);
    }
    EndDrawing();
}

#endif // RLP_RAYLIB_H
