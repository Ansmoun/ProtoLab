# FRAME — contrato S2 de la capa frame de postfx (rlpf)

Documento de contrato de la unidad v0.4.0 (ficha alfa-S2, cuartel Central-).
Lee primero `docs/ENGINE.md` (núcleo de decisión RLP) y `src/rlpf.h` (API).

## 1. Qué decide esta capa

El núcleo RLP decide **QUÉ** efectos corren (cadena, presupuesto, orden
canónico). La capa frame decide **CUÁNDO** y **CON QUÉ RECURSOS**:

- Puntos del frame (hooks) donde puede ejecutarse un efecto.
- Recursos on-demand: nadie paga un render target que nadie pidió.
- Tonemap final fijo, de época, en matemática entera Q8.

C99 puro, cero malloc, cero relojes (los timestamps son contadores de
frame). Determinista: mismo estado de entrada → mismos bytes de salida.

## 2. Dos mundos (misma partición que ENGINE.md)

- **Época PS2/GC/XB (por defecto)**: post-proceso barato. Los efectos
  retro (paleta, cuantizar, dither, scanline, viñeta) corren en hooks
  tardíos, por defecto `RLPF_FINAL`, tras el resolve de la escena.
- **Época T2/X360 (SS_POST_PROCESS, T2)**: laescena se resuelve a un
  buffer intermedio; el post-proceso es un bloque explícito del frame.
  El mapa de hooks de rlpf cubre ambos: el host asigna cada efecto al
  hook de su época con `RLPF_Assign`.

## 3. Hooks (S2 §3.1)

Cinco puntos bastan para las dos épocas:

| hook | momento | uso típico |
|---|---|---|
| `RLPF_PRE_OPAQUE` | antes del opaco | efectos de escena tempranos |
| `RLPF_POST_OPAQUE` | tras el opaco, antes de transparencia | depth-dependent |
| `RLPF_PRE_TRANSPARENT` | antes de la transparencia | — |
| `RLPF_POST_TRANSPARENT` | tras la transparencia | — |
| `RLPF_FINAL` | tras el resolve, antes del tonemap | cadena retro completa |

- **Default**: todo efecto no asignado corre en `RLPF_FINAL` (comportamiento
  de época PS2: la cadena retro se aplica al buffer terminado).
- `RLPF_Assign(tipo, hook)` cambia el hook de un tipo; tipos inválidos o
  hooks fuera de rango se ignoran (defensivo, sin cambio de estado).
- `RLPF_EndFrame` ejecuta los 5 hooks EN ORDEN FIJO y luego aplica el
  tonemap. El host llama `RLPF_Tick()` del núcleo ANTES, para que el
  presupuesto decida la cadena activa del frame.

## 4. Recursos on-demand (S2 §3.3)

Un efecto declara con `RLPF_SetNeeds(tipo, máscara)` qué recursos pide:
`RLPF_RES_SCREEN`, `RLPF_RES_DEPTH`, `RLPF_RES_HISTORY`. Propiedades:

- **Materialización perezosa**: el recurso solo existe si algún efecto
  ACTIVO lo pidió ese frame (contados en `stats.res_materialized[]`).
- **Conteo por frame**: `RLPF_BeginFrame` limpia los contadores; el coste
  observable por frame es exacto (1 pantalla pedida por 2 efectos = 1).
- Nadie pidió depth → cero coste de depth. Es el descarte de época:
  motion blur / TAA / volumetric fog (piden HISTORY + coste de GPU
  moderno) quedan FUERA de v0.4.0, anotados sin implementar.

## 5. Ping-pong contable (S2 §3.2)

Cada pasada de efecto lee un lado del par de buffers y escribe el otro:
un swap contable (`stats.blits`). Sin efectos activos → 0 blits. La capa
headless cuenta; la capa raylib (`rlp_raylib.h`, v0.3.0) es quien permuta
los `RenderTexture` reales. Integración v0.4.0: los shaders GLSL de la
capa raylib siguen sin verificarse en RLSW (bloqueo conocido de
STATUS.md, exige GPU); el camino nuevo se valida headless con oráculo.

## 6. Tonemap final fijo (S2 §3.4, G4)

`RLPF_EndFrame` cierra SIEMPRE con tonemap sobre el buffer final (RGBA8):

- Curvas de época en entero Q8 (`RLPF_ToneLuma`): `RLPF_TM_LINEAR`
  (identidad con exposición), `RLPF_TM_REINHARDT` (`255*v/(255+v)`),
  `RLPF_TM_FILMIC` (aproximación por tramos: sombras lineales, rodilla
  64-160 con pendiente 2/3, hombro comprimido).
- Exposición Q8 (`256 = 1.0`) con redondeo (`v*e+128 >> 8`), saturado a
  255. Alpha intacto.
- Configuración con `RLPF_SetTonemap`; config inválida (curva fuera de
  rango, exposición 0) se ignora.
- Descartes anotados, sin implementar: ACES/AGX (GPU moderna), bloom
  multi-nivel.

## 7. Contrato de coste

Decidir el frame (5 hooks × cadena) es un recorrido de tabla por tipos
presentes: O(efectos presentes), cero alloc, cero reloj. El límite del
módulo (≤ 0.01 ms por decisión, ENGINE.md) se hereda; el oráculo mide el
Tick del núcleo, no el render.

## 8. Oráculo y verificación

- `../../../test/postfx/test_frame.c` (26 checks): defaults de asignación (FINAL),
  ignoración de tipos/hooks inválidos, recursos on-demand por frame,
  orden fijo de los 5 hooks, blits contables, limpieza de contadores en
  BeginFrame, curvas de tonemap con números exactos, y ESPEJO GOLDEN de
  3 frames con cadena y presupuesto cambiantes
  (`../../../test/postfx/golden/postfx_frame_trace.golden`; regenerar con
  `-DRLPF_GEN_GOLDEN` solo ante cambio de contrato, nunca ante fallo).
- `../../../test/postfx/ghost_frame.c` con `-DRLP_DISABLED`: la capa frame sigue
  operativa sin núcleo (hooks cuentan, blits 0, tonemap determinista).
- `make test` ejecuta los cuatro (núcleo, fantasma, frame, fantasma
  frame) y debe salir en verde.

## 9. Hallazgo de la unidad (nota de integración)

`RLP_Get(i, ·)` indexa por RANURA DE TIPO (la documentación del núcleo
dice "en orden canónico": iterar las ranuras 0..15 ES el orden canónico
de los efectos presentes, pero NO acotar el bucle con `RLP_N()`, que
cuenta presentes). `rlpf_core.c` recorre las 16 ranuras; `rlp_raylib.h`
(`RLPP_EndScene`, v0.3.0) acota con `RLP_N()` y funciona hoy solo porque
sus tests añaden tipos contiguos bajos — pendiente de alinear por el
COORD antes de tocar la capa v0.3.0.
