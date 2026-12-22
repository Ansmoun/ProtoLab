/* rl_tex.h — Texturas / decals (5): pegatinas con transform en vivo.
 * Nucleo puro (headless, determinista, sin malloc). La capa raylib
 * (rl_tex_raylib.h) solo RASTERIZA lo que este nucleo compone.
 *
 * Compile-out:  -DRL_TEX_DISABLED  (stubs vacios, cero coste).
 *
 * Modelo (ver docs/ENGINE.md):
 *   - Decal = entidad: textura (almacen estatico RGBA), UV (0..1),
 *     tamano, rotacion, blending (alfa/aditivo/multiplicativo), capa.
 *   - Picking por punto; persistencia Save/Load con magic+CRC.
 *   - Compositor software de validacion (calidad baja / oracle).
 */
#ifndef RL_TEX_H
#define RL_TEX_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef RL_TEX_MAX_TEXTURES
#define RL_TEX_MAX_TEXTURES 8
#endif
#ifndef RL_TEX_MAX_TEXSIZE
#define RL_TEX_MAX_TEXSIZE 128
#endif
#ifndef RL_TEX_MAX_DECALS
#define RL_TEX_MAX_DECALS 64
#endif

typedef enum RL_TEX_Blend {
    RL_TEX_BLEND_ALPHA = 0,
    RL_TEX_BLEND_ADD   = 1,
    RL_TEX_BLEND_MUL   = 2
} RL_TEX_Blend;

typedef struct RL_TEX_Decal {
    int   texId;        /* -1 = sin textura (vacio)      */
    float u, v;         /* centro en UV 0..1             */
    float w, h;         /* tamano en UV (ancho, alto)    */
    float rotDeg;       /* rotacion sobre su centro      */
    int   layer;        /* orden estable: mas alto = delante */
    RL_TEX_Blend blend;
    bool  visible;
    bool  wrap;         /* v0.5: envolver en el borde (toroidal); la parte
                         * que sobresale del lienzo sale por el otro lado.
                         * Epoca: tile/wrap de PSX/N64. Moderno: repeat wrap
                         * de sampler. Si el quad cabe entero, wrap no
                         * cambia NADA (identidad, verificado en oracle). */
} RL_TEX_Decal;

/* ---- animacion por capas (v0.6) --------------------------------------- */
/* Un canal interpola u,v,w,h,rotDeg de un decal entre dos keyframes
 * (A y B) en ciclos ping-pong A->B->A de `duration` segundos, con easing
 * parametrizable. Epoca: los morph de bandeja de las demos de los 90
 * (lerp entre estados declarados, sin curvas); moderno: canales con
 * easing suave y reloj propio determinista (sin aleatorio). La animacion
 * es DUEÑA de u,v,w,h,rotDeg mientras playing: otros campos del decal
 * (texId/layer/blend/wrap) salen del keyframe A. El juego edita el decal
 * en vivo y la animacion lo pisa en el siguiente AnimTick — para editar
 * esos campos, pausar o quitar el canal. decalId invalido = canal en
 * pausa de facto (no-op, no crashea). RemoveDecal con swap invalida ids:
 * el consumidor re-declara o quita el canal. */
typedef enum RL_TEX_Ease {
    RL_TEX_EASE_LINEAR = 0,   /* triangulo puro (epoca)        */
    RL_TEX_EASE_SMOOTH = 1    /* smoothstep sobre el triangulo */
} RL_TEX_Ease;

typedef struct RL_TEX_Anim {
    int        decalId;
    RL_TEX_Decal a;        /* keyframe A (y donantes de campos fijos) */
    RL_TEX_Decal b;        /* keyframe B (solo u,v,w,h,rotDeg)        */
    float      duration; /* segundos por ciclo completo A->B->A     */
    RL_TEX_Ease  ease;
    bool       playing;
} RL_TEX_Anim;

int      RL_TEX_AddAnim(const RL_TEX_Anim *cfg);   /* id >= 0, -1 invalido/lleno */
void     RL_TEX_SetAnim(int id, const RL_TEX_Anim *cfg);   /* editar (t a 0) */
void     RL_TEX_RemoveAnim(int id);              /* swap-with-last */
int      RL_TEX_AnimCount(void);
void     RL_TEX_AnimTick(float dt);              /* avanza canales y pinta decals */

/* ---- atlas dinamico (v0.7) -------------------------------------------- */
/* Empaca TODAS las textures registradas en UN atlas (shelf packing en
 * orden de registro = determinista, sin malloc). Epoca: los texture
 * atlases de sprites de GBA/PSX (una pagina, muchos sprites). Moderno:
 * texture array/atlas para reducir cambios de textura en GPU. El atlas
 * vive en SU PROPIO buffer (no gasta la bandeja ni el limite
 * RL_TEX_MAX_TEXSIZE): el consumidor lo sube a GPU una vez y re-mapea las
 * UVs de sus quads con RL_TEX_AtlasRegion. Si se registran textures nuevas
 * hay que re-construir (Build de nuevo = determinista, mismos bytes). */
#ifndef RL_TEX_ATLAS_SIZE
#define RL_TEX_ATLAS_SIZE 512
#endif
int      RL_TEX_AtlasBuild(void);          /* 0 = ok, -1 vacio/interno */
const uint8_t *RL_TEX_AtlasPixels(void);   /* ATLAS_SIZE x ATLAS_SIZE x RGBA */
int      RL_TEX_AtlasSize(void);           /* RL_TEX_ATLAS_SIZE */
/* Region UV de una textura dentro del atlas (esquina sup-izq + tamano
 * en UV 0..1). -1 si no hay atlas construido o texId invalido. */
int      RL_TEX_AtlasRegion(int texId, float *u0, float *v0,
                          float *w, float *h);

/* ---- ciclo de vida ------------------------------------------------ */
int      RL_TEX_Init(uint32_t seed);                  /* 0 = ok */
void     RL_TEX_Shutdown(void);

/* ---- textures (almacen estatico, tipo atlas) ----------------------- */
/* Importa bytes RGBA (w*h*4). Devuelve texId >= 0, -1 si no cabe. */
int      RL_TEX_AddTexture(const uint8_t *rgba, int w, int h);
int      RL_TEX_TextureCount(void);
int      RL_TEX_TextureSize(int texId, int *w, int *h);
const uint8_t *RL_TEX_TexturePixels(int texId);

/* ---- decals -------------------------------------------------------- */
int      RL_TEX_AddDecal(const RL_TEX_Decal *cfg);      /* id >= 0, -1 si lleno */
int      RL_TEX_DecalCount(void);
const RL_TEX_Decal *RL_TEX_GetDecal(int id);
void     RL_TEX_SetDecal(int id, const RL_TEX_Decal *cfg);  /* editar EN VIVO */
void     RL_TEX_RemoveDecal(int id);                  /* swap-with-last */

/* ---- interaccion ---------------------------------------------------- */
/* Decal visible mas alto bajo el punto UV; -1 si ninguno. */
int      RL_TEX_Pick(float u, float v);

/* ---- persistencia ---------------------------------------------------- */
/* Formato binario versionado: magic RL_TEX + version + decals + CRC.
 * 0 = ok, -1 = no se pudo abrir, -2 = magic/version/CRC invalido. */
int      RL_TEX_Save(const char *path);
int      RL_TEX_Load(const char *path);

/* ---- compositor software (validacion / calidad baja) ----------------- */
/* Compone la bandeja visible sobre un lienzo RGBA w*h*4 (El consumidor
 * provee el buffer; puede ser NULL para medir solo el recorrido). */
void     RL_TEX_Compose(uint8_t *canvas, int w, int h);
void     RL_TEX_SetQuality(int q);                    /* 0..3: paso de pixeles 1/1/2/4 */

/* ---- streaming de atlas (R8, v0.9.0) --------------------------------- */
/* Cache de PAGINAS sobre un atlas virtual 4096 (16x16 paginas de 256).
 * El nucleo SOLO DECIDE: que pagina vive en cada slot, cuando se evicta
 * (LRU: la menos usada primero, desempate por indice menor) y con que
 * presupuesto (maxEvict por frame = sin hueco de frame). Los PIXELES los
 * sube el consumidor: al ganar pagina sube su textura a esa region
 * (UpdateTextureRec); al ser evictada la region queda invalida hasta que
 * el dueno vuelva a adquirirla (page-in). Epoca: el gestor de textures
 * de Quake/Quake2 (cache LRU de textures grandes en poca VRAM). Moderno:
 * bounded texture streaming con presupuesto por frame. Sin malloc, sin
 * reloj (el frame lo avanza el host). */
#ifndef RL_TEX_STREAM_PAGE
#define RL_TEX_STREAM_PAGE 256
#endif
#ifndef RL_TEX_STREAM_GRID
#define RL_TEX_STREAM_GRID 16          /* 16x16 = 256 paginas = 4096 px */
#endif
#define RL_TEX_STREAM_PAGES (RL_TEX_STREAM_GRID * RL_TEX_STREAM_GRID)

typedef struct {
    int     pagePx, grid;            /* 256, 16 (constantes por defecto) */
    int32_t frame;                   /* lo avanza RL_TEX_StreamFrame */
    int     maxEvict;                /* tope de evicciones por frame */
    int32_t lastUse[RL_TEX_STREAM_PAGES];  /* frame del ultimo uso */
    int32_t owner[RL_TEX_STREAM_PAGES];    /* handle dueno, -1 = libre */
    int     evictions;               /* total desde Init */
    int     evictedLast;             /* evicciones del ultimo frame */
    int     refusedLast;             /* adquiere fallidas del ultimo frame */
} RL_TEX_Stream;

void     RL_TEX_StreamInit(RL_TEX_Stream *s);           /* maxEvict = 2 */
/* Adquiere pagina para 'user' (handle del host). Si YA posee una, la
 * devuelve (hit, tocada). Si no, toma la libre mas baja; si no hay,
 * evicta la LRU respetando el presupuesto del frame. 0 = ok (*pageOut),
 * -1 = argumentos malos o presupuesto agotado este frame. */
int      RL_TEX_StreamAcquire(RL_TEX_Stream *s, int32_t user, int *pageOut);
void     RL_TEX_StreamTouch(RL_TEX_Stream *s, int page);    /* marca uso */
void     RL_TEX_StreamRelease(RL_TEX_Stream *s, int page);  /* libera slot */
void     RL_TEX_StreamFrame(RL_TEX_Stream *s);              /* frame++, resetea contadores */
void     RL_TEX_StreamBudget(RL_TEX_Stream *s, int maxEvict);
/* Region en pixeles del atlas: x=(page%grid)*pagePx, y=(page/grid)*pagePx.
 * 0 = ok, -1 = pagina fuera de rango. */
int      RL_TEX_StreamRegion(const RL_TEX_Stream *s, int page, int *x, int *y);
int      RL_TEX_StreamOwner(const RL_TEX_Stream *s, int page);  /* -1 libre */
int      RL_TEX_StreamFree(const RL_TEX_Stream *s);

#ifdef __cplusplus
}
#endif
#endif /* RL_TEX_H */
