# textures — DISEÑO (puerta 2, contrato del módulo)

Texturas / decals (módulo 5): pegatinas como ENTIDADES persistentes con
transform en vivo, picking, animación por canales, atlas dinámico,
streaming de páginas LRU y compositor software de validación. Núcleo
C99 puro, headless, determinista, sin malloc tras Init (compile-out
`-DRL_TEX_DISABLED` = stubs vacíos). La capa raylib (`rl_tex_raylib.h`) solo
RASTERIZA lo que el núcleo compone. `docs/ENGINE.md` cuenta el PORQUÉ y
`docs/REFERENCES.md` el DE DÓNDE.

## Modelo

CONTRATO DE IDS: los ids que devuelve `RL_TEX_AddDecal` son ÍNDICES al
almacén estático, no handles estables. `RL_TEX_RemoveDecal` es
swap-with-last (O(1), cero malloc): el decal del último hueco migra al
hueco liberado y TODO id >= nuevo count queda invalidado; además el
decal que antes vivía en el último índice ahora vive en `id`. Un
poseedor de ids debe reasignarlos tras cada remove (el fuzz de la
puerta 4 modela exactamente esto).

- **Decal = entidad**: textura (almacén estático RGBA), centro UV
  (0..1), tamaño en UV, rotación, blending (alfa/aditivo/multiplicativo),
  capa (orden estable: más alto = delante), visible, wrap toroidal
  (v0.5: lo que sale por un borde entra por el opuesto).
- **Animación por capas** (v0.6): un canal interpola u,v,w,h,rotDeg de
  un decal entre keyframes A/B en ciclos ping-pong con easing (LINEAR
  triángulo, SMOOTH smoothstep); reloj propio determinista inyectado
  (`RL_TEX_AnimTick(dt)`). Campos fijos salen del keyframe A; decalId
  inválido = canal dormido (no-op).
- **Atlas dinámico** (v0.7): shelf packing en orden de registro
  (determinista) en su propio buffer 512²; regiones UV sin solape;
  rebuild = mismos bytes.
- **Streaming R8** (v0.9): cache de páginas LRU sobre atlas virtual
  4096 (16×16 de 256) con presupuesto de evicciones por frame; el
  núcleo SOLO DECIDE, los píxeles los sube el consumidor.

## API pública (contrato — src/rl_tex.h)

```c
/* ciclo de vida */
int  RL_TEX_Init(uint32_t seed);            /* 0 = ok */
void RL_TEX_Shutdown(void);

/* textures (almacén estático) */
int  RL_TEX_AddTexture(const uint8_t *rgba, int w, int h); /* id>=0, -1 no cabe */
int  RL_TEX_TextureCount(void);
int  RL_TEX_TextureSize(int texId, int *w, int *h);
const uint8_t *RL_TEX_TexturePixels(int texId);

/* decals */
int  RL_TEX_AddDecal(const RL_TEX_Decal *cfg);      /* id>=0, -1 lleno/inválido */
int  RL_TEX_DecalCount(void);
const RL_TEX_Decal *RL_TEX_GetDecal(int id);
void RL_TEX_SetDecal(int id, const RL_TEX_Decal *cfg);  /* edición EN VIVO */
void RL_TEX_RemoveDecal(int id);                  /* swap-with-last */

/* interacción */
int  RL_TEX_Pick(float u, float v);   /* visible más alto bajo el punto; -1 */

/* persistencia: magic RL_TEX + version + decals + CRC */
int  RL_TEX_Save(const char *path);   /* 0 ok, -1 abrir, -2 magic/CRC */
int  RL_TEX_Load(const char *path);

/* compositor software (validación / calidad baja) */
void RL_TEX_Compose(uint8_t *canvas, int w, int h);  /* lienzo del HOST */
void RL_TEX_SetQuality(int q);        /* 0..3: paso de píxeles 1/1/2/4 */

/* animación por canales (v0.6) */
int  RL_TEX_AddAnim(const RL_TEX_Anim *cfg);   /* -1 inválido/lleno */
void RL_TEX_SetAnim(int id, const RL_TEX_Anim *cfg);
void RL_TEX_RemoveAnim(int id);
int  RL_TEX_AnimCount(void);
void RL_TEX_AnimTick(float dt);

/* atlas dinámico (v0.7) */
int  RL_TEX_AtlasBuild(void);              /* 0 ok, -1 vacío */
const uint8_t *RL_TEX_AtlasPixels(void);   /* 512×512×RGBA */
int  RL_TEX_AtlasSize(void);
int  RL_TEX_AtlasRegion(int texId, float *u0, float *v0, float *w, float *h);

/* streaming de atlas (R8, v0.9) */
void RL_TEX_StreamInit(RL_TEX_Stream *s);
int  RL_TEX_StreamAcquire(RL_TEX_Stream *s, int32_t user, int *pageOut);
void RL_TEX_StreamTouch(RL_TEX_Stream *s, int page);
void RL_TEX_StreamRelease(RL_TEX_Stream *s, int page);
void RL_TEX_StreamFrame(RL_TEX_Stream *s);
void RL_TEX_StreamBudget(RL_TEX_Stream *s, int maxEvict);
int  RL_TEX_StreamRegion(const RL_TEX_Stream *s, int page, int *x, int *y);
int  RL_TEX_StreamOwner(const RL_TEX_Stream *s, int page);
int  RL_TEX_StreamFree(const RL_TEX_Stream *s);
```

## Estructuras y límites (sin malloc tras Init)

- `RL_TEX_MAX_TEXTURES 8`, `RL_TEX_MAX_TEXSIZE 128`, `RL_TEX_MAX_DECALS 64`,
  canales de animación y atlas 512² en buffers estáticos.
- Agotado = rechazo explícito (-1), jamás malloc silencioso.
- `RL_TEX_Stream`: todo estado en la struct del host (páginas, LRU,
  presupuesto); 256 páginas, owner -1 = libre.

## Errores como valores

-1 = inválido/lleno/agotado (textura > MAX_TEXSIZE, decal con textura
inexistente, canal con duration<=0 o ease inválido, banda llena,
archivo ausente), -2 = magic/version/CRC inválido en Load. Fuera de
rango = no-op seguro (GetDecal NULL, Pick -1, Compose(NULL) mide solo
el recorrido). Jamás exit() ni abort.

## Determinismo (contrato de la casa)

- Compose es función PURA del estado: mismo estado → mismos bytes
  (oráculo bit a bit; golden del compositor en disco; fuzz con
  invariantes por iteración).
- Sin reloj de pared en lógica: el dt lo inyecta el host (AnimTick,
  StreamFrame).
- El orden de iteración es el orden de declaración (capas = orden
  estable); el atlas empaca en orden de registro.
- Persistencia binaria versionada con CRC; Load restaurado = EXACTO
  (rot 33.5°, layer 7, blend) y Compose igual antes/después (memcmp 0).

## Presupuesto (verificado con límite duro en el oráculo)

- Compose de 16 decals sobre 128² ≤ 0.12 ms (GT_Budget; nativo medido
  0.047-0.055 ms, ASan 0.047 ms: límite ≈ 2x la observación — Compose
  es compute-bound, ASan apenas penaliza).
- Compose de 64 decals (bandeja llena) sobre 128² ≤ 0.30 ms
  (GT_Budget en el fuzz; nativo 0.105-0.124 ms, ASan 0.117-0.146 ms).
- AnimTick de 16 canales ≤ 0.01 ms; AtlasBuild de 8×128² ≤ 1 ms.

## Verificación (puerta 4)

- Oráculo gtest (`../../../test/textures/test_core.c` migrado): checks exactos de
  textures, decals, picking con rotación, blending, persistencia con
  corrupción, límites sin malloc, wrap toroidal bit a bit, animación,
  atlas + golden byte a byte de un Compose en disco.
- Fuzz gtest (`../../../test/textures/fuzz_rl_tex.c`): ≥10k ops LCG sobre la bandeja
  (add/remove/set/anim/pick), invariantes por iteración (Compose
  determinista ×2, picking consistente con el estado, Save/Load
  roundtrip exacto, límites) + golden de estado + presupuesto.
- Puente procedural (`test_bridge_noise/terrain`) y streaming R8
  (`test_stream.c`, 1064 checks) siguen en `make test` + ASan.
- Demo visual con oráculo de píxeles (protocolo de madurez) intacto.

## Qué NO hace textures

No carga archivos de imagen (bytes RGBA ya decodificados, eso es
gassets), no corrige perspectiva (técnica de época: scanline afín), no
genera mipmaps ni compresión GPU (v2), no dibuja en pantalla (la capa
raylib rasteriza; el núcleo compone a un lienzo del host).
