/* rltx.h — Texturas / decals (5): pegatinas con transform en vivo.
 * Nucleo puro (headless, determinista, sin malloc). La capa raylib
 * (rltx_raylib.h) solo RASTERIZA lo que este nucleo compone.
 *
 * Compile-out:  -DRLTX_DISABLED  (stubs vacios, cero coste).
 *
 * Modelo (ver docs/MOTOR.md):
 *   - Decal = entidad: textura (almacen estatico RGBA), UV (0..1),
 *     tamano, rotacion, blending (alfa/aditivo/multiplicativo), capa.
 *   - Picking por punto; persistencia Save/Load con magic+CRC.
 *   - Compositor software de validacion (calidad baja / oraculo).
 */
#ifndef RLTX_H
#define RLTX_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef RLTX_MAX_TEXTURES
#define RLTX_MAX_TEXTURES 8
#endif
#ifndef RLTX_MAX_TEXSIZE
#define RLTX_MAX_TEXSIZE 128
#endif
#ifndef RLTX_MAX_DECALS
#define RLTX_MAX_DECALS 64
#endif

typedef enum RLTX_Blend {
    RLTX_BLEND_ALPHA = 0,
    RLTX_BLEND_ADD   = 1,
    RLTX_BLEND_MUL   = 2
} RLTX_Blend;

typedef struct RLTX_Decal {
    int   texId;        /* -1 = sin textura (vacio)      */
    float u, v;         /* centro en UV 0..1             */
    float w, h;         /* tamano en UV (ancho, alto)    */
    float rotDeg;       /* rotacion sobre su centro      */
    int   layer;        /* orden estable: mas alto = delante */
    RLTX_Blend blend;
    bool  visible;
    bool  wrap;         /* v0.5: envolver en el borde (toroidal); la parte
                         * que sobresale del lienzo sale por el otro lado.
                         * Epoca: tile/wrap de PSX/N64. Moderno: repeat wrap
                         * de sampler. Si el quad cabe entero, wrap no
                         * cambia NADA (identidad, verificado en oraculo). */
} RLTX_Decal;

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
typedef enum RLTX_Ease {
    RLTX_EASE_LINEAR = 0,   /* triangulo puro (epoca)        */
    RLTX_EASE_SMOOTH = 1    /* smoothstep sobre el triangulo */
} RLTX_Ease;

typedef struct RLTX_Anim {
    int        decalId;
    RLTX_Decal a;        /* keyframe A (y donantes de campos fijos) */
    RLTX_Decal b;        /* keyframe B (solo u,v,w,h,rotDeg)        */
    float      duration; /* segundos por ciclo completo A->B->A     */
    RLTX_Ease  ease;
    bool       playing;
} RLTX_Anim;

int      RLTX_AddAnim(const RLTX_Anim *cfg);   /* id >= 0, -1 invalido/lleno */
void     RLTX_SetAnim(int id, const RLTX_Anim *cfg);   /* editar (t a 0) */
void     RLTX_RemoveAnim(int id);              /* swap-with-last */
int      RLTX_AnimCount(void);
void     RLTX_AnimTick(float dt);              /* avanza canales y pinta decals */

/* ---- atlas dinamico (v0.7) -------------------------------------------- */
/* Empaca TODAS las texturas registradas en UN atlas (shelf packing en
 * orden de registro = determinista, sin malloc). Epoca: los texture
 * atlases de sprites de GBA/PSX (una pagina, muchos sprites). Moderno:
 * texture array/atlas para reducir cambios de textura en GPU. El atlas
 * vive en SU PROPIO buffer (no gasta la bandeja ni el limite
 * RLTX_MAX_TEXSIZE): el consumidor lo sube a GPU una vez y re-mapea las
 * UVs de sus quads con RLTX_AtlasRegion. Si se registran texturas nuevas
 * hay que re-construir (Build de nuevo = determinista, mismos bytes). */
#ifndef RLTX_ATLAS_SIZE
#define RLTX_ATLAS_SIZE 512
#endif
int      RLTX_AtlasBuild(void);          /* 0 = ok, -1 vacio/interno */
const uint8_t *RLTX_AtlasPixels(void);   /* ATLAS_SIZE x ATLAS_SIZE x RGBA */
int      RLTX_AtlasSize(void);           /* RLTX_ATLAS_SIZE */
/* Region UV de una textura dentro del atlas (esquina sup-izq + tamano
 * en UV 0..1). -1 si no hay atlas construido o texId invalido. */
int      RLTX_AtlasRegion(int texId, float *u0, float *v0,
                          float *w, float *h);

/* ---- ciclo de vida ------------------------------------------------ */
int      RLTX_Init(uint32_t seed);                  /* 0 = ok */
void     RLTX_Shutdown(void);

/* ---- texturas (almacen estatico, tipo atlas) ----------------------- */
/* Importa bytes RGBA (w*h*4). Devuelve texId >= 0, -1 si no cabe. */
int      RLTX_AddTexture(const uint8_t *rgba, int w, int h);
int      RLTX_TextureCount(void);
int      RLTX_TextureSize(int texId, int *w, int *h);
const uint8_t *RLTX_TexturePixels(int texId);

/* ---- decals -------------------------------------------------------- */
int      RLTX_AddDecal(const RLTX_Decal *cfg);      /* id >= 0, -1 si lleno */
int      RLTX_DecalCount(void);
const RLTX_Decal *RLTX_GetDecal(int id);
void     RLTX_SetDecal(int id, const RLTX_Decal *cfg);  /* editar EN VIVO */
void     RLTX_RemoveDecal(int id);                  /* swap-with-last */

/* ---- interaccion ---------------------------------------------------- */
/* Decal visible mas alto bajo el punto UV; -1 si ninguno. */
int      RLTX_Pick(float u, float v);

/* ---- persistencia ---------------------------------------------------- */
/* Formato binario versionado: magic RLTX + version + decals + CRC.
 * 0 = ok, -1 = no se pudo abrir, -2 = magic/version/CRC invalido. */
int      RLTX_Save(const char *path);
int      RLTX_Load(const char *path);

/* ---- compositor software (validacion / calidad baja) ----------------- */
/* Compone la bandeja visible sobre un lienzo RGBA w*h*4 (El consumidor
 * provee el buffer; puede ser NULL para medir solo el recorrido). */
void     RLTX_Compose(uint8_t *canvas, int w, int h);
void     RLTX_SetQuality(int q);                    /* 0..3: paso de pixeles 1/1/2/4 */

/* ---- streaming de atlas (R8, v0.9.0) --------------------------------- */
/* Cache de PAGINAS sobre un atlas virtual 4096 (16x16 paginas de 256).
 * El nucleo SOLO DECIDE: que pagina vive en cada slot, cuando se evicta
 * (LRU: la menos usada primero, desempate por indice menor) y con que
 * presupuesto (maxEvict por frame = sin hueco de frame). Los PIXELES los
 * sube el consumidor: al ganar pagina sube su textura a esa region
 * (UpdateTextureRec); al ser evictada la region queda invalida hasta que
 * el dueno vuelva a adquirirla (page-in). Epoca: el gestor de texturas
 * de Quake/Quake2 (cache LRU de texturas grandes en poca VRAM). Moderno:
 * bounded texture streaming con presupuesto por frame. Sin malloc, sin
 * reloj (el frame lo avanza el host). */
#ifndef RLTX_STREAM_PAGE
#define RLTX_STREAM_PAGE 256
#endif
#ifndef RLTX_STREAM_GRID
#define RLTX_STREAM_GRID 16          /* 16x16 = 256 paginas = 4096 px */
#endif
#define RLTX_STREAM_PAGES (RLTX_STREAM_GRID * RLTX_STREAM_GRID)

typedef struct {
    int     pagePx, grid;            /* 256, 16 (constantes por defecto) */
    int32_t frame;                   /* lo avanza RLTX_StreamFrame */
    int     maxEvict;                /* tope de evicciones por frame */
    int32_t lastUse[RLTX_STREAM_PAGES];  /* frame del ultimo uso */
    int32_t owner[RLTX_STREAM_PAGES];    /* handle dueno, -1 = libre */
    int     evictions;               /* total desde Init */
    int     evictedLast;             /* evicciones del ultimo frame */
    int     refusedLast;             /* adquiere fallidas del ultimo frame */
} RLTX_Stream;

void     RLTX_StreamInit(RLTX_Stream *s);           /* maxEvict = 2 */
/* Adquiere pagina para 'user' (handle del host). Si YA posee una, la
 * devuelve (hit, tocada). Si no, toma la libre mas baja; si no hay,
 * evicta la LRU respetando el presupuesto del frame. 0 = ok (*pageOut),
 * -1 = argumentos malos o presupuesto agotado este frame. */
int      RLTX_StreamAcquire(RLTX_Stream *s, int32_t user, int *pageOut);
void     RLTX_StreamTouch(RLTX_Stream *s, int page);    /* marca uso */
void     RLTX_StreamRelease(RLTX_Stream *s, int page);  /* libera slot */
void     RLTX_StreamFrame(RLTX_Stream *s);              /* frame++, resetea contadores */
void     RLTX_StreamBudget(RLTX_Stream *s, int maxEvict);
/* Region en pixeles del atlas: x=(page%grid)*pagePx, y=(page/grid)*pagePx.
 * 0 = ok, -1 = pagina fuera de rango. */
int      RLTX_StreamRegion(const RLTX_Stream *s, int page, int *x, int *y);
int      RLTX_StreamOwner(const RLTX_Stream *s, int page);  /* -1 libre */
int      RLTX_StreamFree(const RLTX_Stream *s);

#ifdef __cplusplus
}
#endif
#endif /* RLTX_H */
