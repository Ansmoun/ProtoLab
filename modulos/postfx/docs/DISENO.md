# DISEÑO — postfx v0.5.0 (pase F0, 2026-12-18, BRAVO)

Puerta 2 del testamento, ESCRITO ANTES DEL CÓDIGO. Base: v0.4 (núcleo
cadena-como-dato con presupuesto/degradación + capa frame rlpf con 5
hooks, materialización on-demand y tonemap Q8). Esta unidad absorbe el
pendiente de alfa-AB (orden en datos) y prepara los mínimos F3 (bloom,
ACES, transiciones).

## 1. API nueva

### 1.1 Orden de la cadena en DATOS (alfa-AB, default canónico)

```c
/* Reordena la cadena: mueve el efecto `type` a la posicion `pos`
 * (0..RLP_N()-1, clamp). 0 = OK, -1 si el tipo no existe. El orden
 * canonico (enum) es el DEFAULT: Add mantiene el orden canonico entre
 * los presentes; Reorder lo rompe a proposito y Persiste.            */
int  RLP_Reorder(int type, int pos);
/* Lectura POSICIONAL de la cadena (la que aplican backend y hooks):
 * pos 0..RLP_N()-1. Devuelve 1 y copia en out; 0 si fuera de rango.  */
int  RLP_GetAt(int pos, RLP_Eff *out);
```

`RLP_Get(i)` NO cambia (ranura de tipo; compat con test_core 31/31).
`RLPF_RunHook` y `RLPP_EndScene` pasan a recorrer POSICIONES con
`RLP_GetAt` (antes recorían ranuras de tipo, que solo coincidían con el
orden por el default canónico).

### 1.2 ACES en la capa frame (G4-ext: enum cerrado de operadores)

```c
RLPF_TM_ACES = 3     /* nuevo valor de RLPF_ToneCurve */
```
Aproximación fitted Q16 entera (u64 interno, sin floats en runtime):
`f(x) = x·(2.51x + 0.03) / (x·(2.43x + 0.59) + 0.14)` con constantes
2.51→164417, 0.03→1966, 2.43→159252, 0.59→38666, 0.14→9175 (Q16
redondeadas al vecino). Dominio x = luma·exposure (Q8→Q16). Salida
byte = min(255, out_q16 >> 8). Monótona no decreciente, f(0)=0,
f(255·exposure) ≤ 255. `RLPF_SetTonemap` valida contra el enum nuevo.

### 1.3 Transiciones como estado de DATOS del pipeline (B4)

```c
enum { RLPX_NONE = 0, RLPX_FADE_OUT, RLPX_FADE_IN, RLPX_FLASH };
/* arranca transicion de duracion `dur_frames` (>0); devuelve 0 = OK,
 * -1 arg invalido. FADE_OUT: alpha 0→255 y QUEDA en negro (fase DONE,
 * el host decide: cargar y arrancar FADE_IN); FADE_IN: 255→0 y libera;
 * FLASH: sube a 255 en el primer cuarto y baja lineal el resto.       */
int  RLPX_Start(int type, int dur_frames);
void RLPX_Tick(void);            /* UNA llamada por frame (host)        */
int  RLPX_AlphaQ8(void);         /* 0..255 del overlay actual           */
int  RLPX_Active(void);          /* 1 si hay transicion viva (o DONE)   */
void RLPX_Cancel(void);          /* libera (alpha 0)                    */
```
Matemática entera exacta: alpha = 255·e/d (división entera), e = frames
consumidos. Sin floats, sin reloj: determinismo total. El backend dibuja
el overlay (negro para FADE_*, blanco para FLASH) DESPUÉS de pintar la
cadena, en BeginDrawing, con `DrawRectangle` full-screen alpha Q8/255.

## 2. BLOOM de backend (RLP_BLOOM pasa de declarado a REAL)

Bright-pass (umbral = 1 − intensidad·0.6, en GLSL) a RT de 1/4 de
resolución → blur separable H+V (mismo RT alternado, radio fijo 2 texel
con 5 taps) → composite aditivo sobre el resultado de la cadena
(`glBlendFunc(GL_ONE, GL_ONE)` vía BeginBlendMode(BLEND_ADDITIVE) con
DrawTexture). 2 RT extra quarter-res cargados en RLPP_Load. Pesos: el
núcleo ya declara bloom 0.15 (el más caro) y el presupuesto puede
sacrificarlo primero con prioridad LOW/MID — la degradación existe,
ahora el pase existe.

## 3. Determinismo y límites (§4.2 roadmap)

- Todo el estado es estático (sin malloc; verificado por ghost + oráculo).
- Sin reloj: transiciones por frames inyectados; tonemap Q8 entero;
  orden de cadena en array de datos.
- Límites: 6 tipos (RLP_TYPES), 1 instancia por tipo, 1 transición
  activa (Start sobre activa = reinicia), duración 1..3600 frames.

## 4. Errores como valores

- RLP_Reorder: -1 tipo inexistente o pos inválida (después de clamp).
- RLP_GetAt: 0 fuera de rango / out NULL.
- RLPX_Start: -1 tipo inválido o dur_frames fuera de 1..3600.

## 5. Presupuesto (roadmap §5: cadena de 3 pases ≤ 1.50 ms)

| Cosa | Límite | Método |
|---|---|---|
| Decisión del núcleo (RLP_Tick, 6 efectos + degradación) | ≤ 0.01 ms | GT_Budget, mediana de 1000 tandas de 100 ticks |
| Máquina de transición (RLPX_Tick + AlphaQ8) | ≤ 0.001 ms | GT_Budget, mismo método |
| Pases GPU | fill-rate a 1/2 res (cadena) + 1/4 (bloom); el coste del software GL del sandbox no es el del hardware objetivo: se publica medida de submit-CPU y el techo fill-rate teórico, con nota honesta | glshot con telemetry |

## 6. Plan de verificación (puertas 4-5)

- ../../../test/postfx/test_f0.c (gtest): ACES exacto contra tabla congelada de 9
  valores + monotonía; Reorder/GetAt exactos (orden canónico intacto por
  defecto, mover cambia y persiste, Get/GetAt coherentes); transiciones
  con alpha exacta por tick (FADE_OUT 76@3/10, hold negro, FADE_IN,
  FLASH pico en d/4, Cancel, reinicio); presupuesto; golden byte a byte
  de la traza frame (RunHooks + tonemap ACES + transición scriptada);
  fuzz 20k con invariantes (alpha ∈ [0,255], ActiveN ≤ declarados −
  sacrificados, orden = permutación de presentes, ACES monótona).
- Suite previa intacta: test_core 31/31, test_frame 26/26, ghosts,
  demo + pixel_oracle.

## 8. Grid procedural anti-aliased (extensión headless)

```c
float RLPF_GridLineWidth(float distToCamera, float pixelScale);
float RLPF_GridMask(float worldCoord, float lineWidth, float gridSize);
float RLPF_GridMask2(float x, float z, float lineWidth, float gridSize);
```

- `RLPF_GridLineWidth = distToCamera * pixelScale` (clamp mínimo 1e-6):
  el ancho de línea crece con la distancia, como el shader code-first.
- `RLPF_GridMask` mide distancia a la línea más cercana en unidades de
  mundo y aplica smoothstep: 1 en el centro, 0 fuera del medio ancho.
  `gridSize <= 0` o `lineWidth <= 0` = 0.
- `RLPF_GridMask2` toma el máximo de las máscaras X y Z para grid 2D.
- Sin reloj ni estado: misma entrada → misma salida; el backend puede
  usar la misma fórmula en GLSL cuando esté disponible.

Verificación en `../../../test/postfx/test_f0.c`: ancho exacto, centro/línea/entre
líneas, smoothstep en el borde, grid 2D en intersección, argumentos
inválidos y determinismo.

## 7. Qué NO hace (frontera, igual que REFERENCIAS)

- Sin AGX, sin LUT 3D, sin TAA/FSR (descartes documentados).
- Sin DOF/motion blur/SSR (presupuesto).
- No decide CUÁNDO transicionar (la máquina la alimenta el juego).
