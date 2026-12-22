# API — Texturas / decals (5)

Header: `src/rl_tex.h`. Compile-out: `-DRL_TEX_DISABLED` (stubs vacíos).

## Ciclo de vida

| Función | Descripción |
|---|---|
| `int RL_TEX_Init(uint32_t seed)` | Estado estático a cero. 0 = ok. |
| `void RL_TEX_Shutdown(void)` | Libera todo (sin malloc). |

## Texturas (almacén estático, tipo atlas)

| Función | Descripción |
|---|---|
| `int RL_TEX_AddTexture(const uint8_t *rgba, int w, int h)` | Importa bytes RGBA (máx 128×128, 8 textures). texId ≥ 0, -1 si no cabe. |
| `int RL_TEX_TextureCount(void)` | Texturas registradas. |
| `int RL_TEX_TextureSize(int texId, int *w, int *h)` | Dimensiones. |
| `const uint8_t* RL_TEX_TexturePixels(int texId)` | Bytes crudos. |

## Decals

```c
typedef struct RL_TEX_Decal {
    int   texId;        // -1 = vacío
    float u, v;         // centro en UV 0..1
    float w, h;         // tamaño en UV (independientes)
    float rotDeg;       // rotación sobre su centro
    int   layer;        // más alto = delante (orden estable)
    RL_TEX_Blend blend;   // ALFA / ADD / MUL
    bool  visible;
} RL_TEX_Decal;
// v0.2: campo `wrap` (bool) — envolver en el borde (toroidal). Con el
// quad dentro del lienzo es IDENTIDAD bit a bit; al salir, la parte
// sobrante aparece por el lado opuesto.
```

| Función | Descripción |
|---|---|
| `int RL_TEX_AddDecal(const RL_TEX_Decal*)` | Alta (64 máx); UV normalizada a [0,1]. |
| `const RL_TEX_Decal* RL_TEX_GetDecal(int id)` | Lectura (NULL fuera de rango). |
| `void RL_TEX_SetDecal(int id, const RL_TEX_Decal*)` | Edición EN VIVO (valida texId/tamaño). |
| `void RL_TEX_RemoveDecal(int id)` | Baja (swap-with-last; el orden lo dan las capas). |

## Interacción

```c
int RL_TEX_Pick(float u, float v);
```
Decal visible más alto bajo el punto UV, con la rotación aplicada
(punto→espacio local del rectángulo). -1 si ninguno: es lo que usa el
ratón para agarrar.

## Persistencia

| Función | Descripción |
|---|---|
| `int RL_TEX_Save(const char *path)` | Magic "RL_TEX" + versión + textures + decals + CRC32. 0 = ok, -1 = no se pudo abrir. |
| `int RL_TEX_Load(const char *path)` | Restaura bandeja COMPLETA. -2 = magic/versión/CRC/registro inválido (bandeja a cero). |

## Compositor software (validación / calidad baja)

```c
void RL_TEX_Compose(uint8_t *canvas, int w, int h);
void RL_TEX_SetQuality(int q);   // 0..3: paso de píxeles 4/2/1/1
```
Scanline afín (la época: PSX/N64): por línea de canvas intersecta el quad
rotado del decal y mapea la textura de extremo a extremo, sin rechazar
muestras. No toca el canal alfa del lienzo. Presupuesto verificado:
16 decals sobre 128×128 = 0.04558 ms.

| Función | Descripción |
|---|---|
| `int RL_TEX_DecalCount(void)` | Decales activos en la bandeja. |

## Capa de dibujo (`src/rl_tex_raylib.h`)

```c
RL_TEX_CanvasInit(&cv, w, h);        // lienzo + textura GPU
RL_TEX_Compose(cv.px, cv.w, cv.h);   // núcleo compone
RL_TEX_CanvasUpload(&cv);            // sube a GPU
RL_TEX_CanvasDraw(&cv, dst);         // dibuja escalado
RL_TEX_DrawDecalFrame(id, dst, col); // marco de selección
RL_TEX_CanvasShutdown(&cv);
```

## Animación por capas (v0.6)

```c
typedef enum RL_TEX_Ease { RL_TEX_EASE_LINEAR = 0, RL_TEX_EASE_SMOOTH = 1 } RL_TEX_Ease;
typedef struct RL_TEX_Anim {
    int decalId; RL_TEX_Decal a, b; float duration; RL_TEX_Ease ease; bool playing;
} RL_TEX_Anim;
int  RL_TEX_AddAnim(const RL_TEX_Anim *cfg);   /* id >= 0, -1 invalido/lleno */
void RL_TEX_SetAnim(int id, const RL_TEX_Anim *cfg);  /* editar (t a 0) */
void RL_TEX_RemoveAnim(int id);              /* swap-with-last */
int  RL_TEX_AnimCount(void);
void RL_TEX_AnimTick(float dt);
```
Un canal interpola `u,v,w,h,rotDeg` de un decal entre los keyframes A y
B en ciclos ping-pong A→B→A de `duration` segundos, con easing lineal
(triángulo, época) o smooth (smoothstep). Reloj propio determinista, sin
aleatorio. Mientras `playing`, el canal es DUEÑO de u,v,w,h,rotDeg (los
otros campos salen del keyframe A): para editar esos campos en vivo,
pausa o quita el canal. `decalId` inválido = canal dormido (no-op);
`RemoveDecal` con swap invalida ids: re-declarar o quitar el canal.
Validación: NULL, `duration <= 0` o ease fuera de rango = -1.
16 canales por AnimTick medidos: 0.00014 ms. Demo: tecla A / `--anim`.

## Atlas dinámico (v0.7)

```c
int RL_TEX_AtlasBuild(void);                    /* 0 ok, -1 vacio/no cabe */
const uint8_t *RL_TEX_AtlasPixels(void);        /* 512x512xRGBA o NULL */
int RL_TEX_AtlasSize(void);                     /* RL_TEX_ATLAS_SIZE (512) */
int RL_TEX_AtlasRegion(int texId, float *u0, float *v0, float *w, float *h);
```
Empaca TODAS las textures registradas en UN atlas (shelf packing en
orden de registro = determinista, sin malloc). Época: páginas de
sprites de GBA/PSX. Moderno: atlas para reducir cambios de textura en
GPU. El atlas vive en SU PROPIO buffer (no gasta la bandeja ni el
límite RL_TEX_MAX_TEXSIZE): el consumidor lo sube a GPU una vez y
re-mapea las UVs de sus quads con `RL_TEX_AtlasRegion` (esquina
sup-izq + tamaño en UV 0..1). Registrar textures nuevas exige
re-construir (determinista, mismos bytes). `RL_TEX_ATLAS_SIZE`
sobreescribible en compile-time. Regiones sin solape verificadas;
píxeles de cada región = fuente. 8×128² medido: 0.031 ms.

## Contrato

- 16 decals / lienzo 128×128 ≤ 0.05 ms (medido 0.04558 ms; q0 0.00489 ms).
- Sin malloc en el núcleo; buffers estáticos.
- Determinista: misma bandeja → misma composición (memcmp = 0).
- Save/Load idempotente; corrupción detectada con -2.
- `-DRL_TEX_DISABLED` compila fuera con stubs vacíos.
