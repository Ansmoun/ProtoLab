# texturas — DISEÑO (puerta 2, contrato del módulo)

Texturas / decals (módulo 5): pegatinas como ENTIDADES persistentes con
transform en vivo, picking, animación por canales, atlas dinámico,
streaming de páginas LRU y compositor software de validación. Núcleo
C99 puro, headless, determinista, sin malloc tras Init (compile-out
`-DRLTX_DISABLED` = stubs vacíos). La capa raylib (`rltx_raylib.h`) solo
RASTERIZA lo que el núcleo compone. `docs/MOTOR.md` cuenta el PORQUÉ y
`docs/REFERENCIAS.md` el DE DÓNDE.

## Modelo

CONTRATO DE IDS: los ids que devuelve `RLTX_AddDecal` son ÍNDICES al
almacén estático, no handles estables. `RLTX_RemoveDecal` es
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
  (`RLTX_AnimTick(dt)`). Campos fijos salen del keyframe A; decalId
  inválido = canal dormido (no-op).
- **Atlas dinámico** (v0.7): shelf packing en orden de registro
  (determinista) en su propio buffer 512²; regiones UV sin solape;
  rebuild = mismos bytes.
- **Streaming R8** (v0.9): cache de páginas LRU sobre atlas virtual
  4096 (16×16 de 256) con presupuesto de evicciones por frame; el
  núcleo SOLO DECIDE, los píxeles los sube el consumidor.

## API pública (contrato — src/rltx.h)

```c
/* ciclo de vida */
int  RLTX_Init(uint32_t seed);            /* 0 = ok */
void RLTX_Shutdown(void);

/* texturas (almacén estático) */
int  RLTX_AddTexture(const uint8_t *rgba, int w, int h); /* id>=0, -1 no cabe */
int  RLTX_TextureCount(void);
int  RLTX_TextureSize(int texId, int *w, int *h);
const uint8_t *RLTX_TexturePixels(int texId);

/* decals */
int  RLTX_AddDecal(const RLTX_Decal *cfg);      /* id>=0, -1 lleno/inválido */
int  RLTX_DecalCount(void);
const RLTX_Decal *RLTX_GetDecal(int id);
void RLTX_SetDecal(int id, const RLTX_Decal *cfg);  /* edición EN VIVO */
void RLTX_RemoveDecal(int id);                  /* swap-with-last */

/* interacción */
int  RLTX_Pick(float u, float v);   /* visible más alto bajo el punto; -1 */

/* persistencia: magic RLTX + version + decals + CRC */
int  RLTX_Save(const char *path);   /* 0 ok, -1 abrir, -2 magic/CRC */
int  RLTX_Load(const char *path);

/* compositor software (validación / calidad baja) */
void RLTX_Compose(uint8_t *canvas, int w, int h);  /* lienzo del HOST */
void RLTX_SetQuality(int q);        /* 0..3: paso de píxeles 1/1/2/4 */

/* animación por canales (v0.6) */
int  RLTX_AddAnim(const RLTX_Anim *cfg);   /* -1 inválido/lleno */
void RLTX_SetAnim(int id, const RLTX_Anim *cfg);
void RLTX_RemoveAnim(int id);
int  RLTX_AnimCount(void);
void RLTX_AnimTick(float dt);

/* atlas dinámico (v0.7) */
int  RLTX_AtlasBuild(void);              /* 0 ok, -1 vacío */
const uint8_t *RLTX_AtlasPixels(void);   /* 512×512×RGBA */
int  RLTX_AtlasSize(void);
int  RLTX_AtlasRegion(int texId, float *u0, float *v0, float *w, float *h);

/* streaming de atlas (R8, v0.9) */
void RLTX_StreamInit(RLTX_Stream *s);
int  RLTX_StreamAcquire(RLTX_Stream *s, int32_t user, int *pageOut);
void RLTX_StreamTouch(RLTX_Stream *s, int page);
void RLTX_StreamRelease(RLTX_Stream *s, int page);
void RLTX_StreamFrame(RLTX_Stream *s);
void RLTX_StreamBudget(RLTX_Stream *s, int maxEvict);
int  RLTX_StreamRegion(const RLTX_Stream *s, int page, int *x, int *y);
int  RLTX_StreamOwner(const RLTX_Stream *s, int page);
int  RLTX_StreamFree(const RLTX_Stream *s);
```

## Estructuras y límites (sin malloc tras Init)

- `RLTX_MAX_TEXTURES 8`, `RLTX_MAX_TEXSIZE 128`, `RLTX_MAX_DECALS 64`,
  canales de animación y atlas 512² en buffers estáticos.
- Agotado = rechazo explícito (-1), jamás malloc silencioso.
- `RLTX_Stream`: todo estado en la struct del host (páginas, LRU,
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

- Oráculo gtest (`../../../test/texturas/test_core.c` migrado): checks exactos de
  texturas, decals, picking con rotación, blending, persistencia con
  corrupción, límites sin malloc, wrap toroidal bit a bit, animación,
  atlas + golden byte a byte de un Compose en disco.
- Fuzz gtest (`../../../test/texturas/fuzz_rltx.c`): ≥10k ops LCG sobre la bandeja
  (add/remove/set/anim/pick), invariantes por iteración (Compose
  determinista ×2, picking consistente con el estado, Save/Load
  roundtrip exacto, límites) + golden de estado + presupuesto.
- Puente procedural (`test_bridge_noise/terrain`) y streaming R8
  (`test_stream.c`, 1064 checks) siguen en `make test` + ASan.
- Demo visual con oráculo de píxeles (protocolo de madurez) intacto.

## Qué NO hace texturas

No carga archivos de imagen (bytes RGBA ya decodificados, eso es
gassets), no corrige perspectiva (técnica de época: scanline afín), no
genera mipmaps ni compresión GPU (v2), no dibuja en pantalla (la capa
raylib rasteriza; el núcleo compone a un lienzo del host).
