# Pong Neón — Demo de integración de ProtoLab

No es un módulo: es el **primer test de integración real del laboratorio**.
Un Pong 2D y un Pong 3D que consumen 16 módulos del ecosistema SOLO por su
API pública (la misma regla de los tests puente: dependencia declarada,
cero acceso interno). Si un módulo no encaja en un Pong, no se fuerza.

## Ejecutables

Ambos binarios corren sobre la **fachada gmotor** (P-17, M1-3): el bucle
es el loop por defecto de gmotor (reemplazable), con paso fijo de 60 Hz,
quit con veto y reloj/sleep inyectados de raylib — los demos ya no tienen
`while` propio. Verificado A/B (captura 420 frames): PNG y estado byte a
byte idénticos antes/después del port, en 2D y 3D.

| Binario | Qué ejercita |
|---|---|
| `build/pong2d` | ginput, gphys, gevent, gui, particles, camera, postfx, audio, gconf, gsave, telemetry, texturas, ganchos, ia, procedural (15) |
| `build/pong3d` | Lo anterior + representa3d, rutas 3D de camera/particles/ganchos, `garena`, `gscene` y `gmath` (19) |

La simulación del 2D corre **SOLO sobre la fachada gmotor** (M1-3/G2): el
loop de siempre quedó reemplazado por `GM_Tick`/`GM_Draw` (paso fijo 60 Hz,
dt inyectado por el host; el host solo bombea input y llama a Tick/Draw).
Verificado 1:1 contra el loop anterior: 300 frames con `--shot` producen el
mismo estado y captura **byte a byte**. PENDIENTE: interpolar por alpha en
el render y portar el 3D.

En la 3D entra también **rlight** (estadio: 4 torres con luz estática
horneada + AO, luz dinámica siguiendo la bola, flash del estadio en cada
punto, sombras planares de bola/palas/obstáculo y velo). Quedan fuera (no
encajan en un Pong): ganim, gnet, gstream, deform.

## Integración procedural 3D

`pong3d` usa `gscene` como grafo de transforms y `garena` como geometría
procedural para bola y palas. Las palas conservan su tamaño variable y la bola
conserva su halo; no se cargan texturas ni modelos. `PONG_PROCEDURAL=0`
restaura el render clásico para A/B.

```sh
make shot3d-procedural   # clásico + procedural + repetición + oráculo A/B
```

El oráculo comprueba que las dos capturas procedural son idénticas y que el
modo procedural cambia píxeles reales de la escena. Evidencia en
`demo/captura_classica.png` y `demo/captura_procedural.png`. El resto de los
módulos 2D/3D de la tabla anterior sigue activo.

## Controles

| Tecla | Acción |
|---|---|
| W/S o flechas | Mover pala (jugador izquierdo; arriba = W) |
| Clic izq + arrastrar | Mover pala con el ratón (prioridad sobre teclas) |
| Espacio | Lanzar / continuar |
| P o Esc | Pausa (menú con botones GUI clicables) |
| F | Post-proceso ON/OFF (apagable por gconf, defecto OFF) |
| R | Reiniciar partida |
| F1 | Escalones de telemetría (overlay RLT) |
| Ratón | Menú de pausa |

La ventana es redimensionable y arranca ajustada al monitor (escala
letterbox, el HUD se re-resuelve con el módulo gui). `PONG_WIN=960x600`
fuerza el tamaño inicial (útil para probar).

A 7 puntos se gana. La pala CPU es una IA por **intercepción predictiva**
(proyecta la bola con reflexiones en muros, error proporcional a distancia
y velocidad, zona muerta + hysteresis por pase; nivel en el menú).
El **primer saque es al azar**; después **saca el perdedor** del punto (y el
perdedor del set saca el siguiente), con la bola naciendo en su mitad.

## Modos de juego (menú de título)

- **CLASICO**: rectángulo puro, un obstáculo dinámico por rachas.
- **CAOS**: estadio variable entre sets (Z, pilares, muescas), **portales**
  con conservación de velocidad, hasta 2 obstáculos y muros oscilantes.
  El look neón + partículas es el mismo; el modo se elige en el menú y
  persiste en gconf/gsave.

## Cámara (3D)

La toma de juego es **CENITAL** (recta y quieta); al completarse un punto la
cámara se inclina y gira 360° (replay orbital del módulo camera) y vuelve a
la cenital. La decisión vive en pong_core y se verifica con trazas.

## Audio

`make assets` genera los WAV en `assets/` (correr desde `pong/`), incluida
la **música** (loop sintetizado en el bus MUSIC). Un sonido que no cargue
avisa por TraceLog, nunca falla en silencio. Si no suena nada en la máquina
real: `sh tools/diag_audio.sh` (diagnóstico de 3 caminos ALSA/Pulse/motor;
`--fix` aplica el quick fix `pulseaudio -k` + niveles, enfoque del fix de
audio de Musi).

## Oráculo headless (lección A-111)

```sh
make oraculo   # tools/test_oraculo.c — núcleo C99 puro, sin raylib ni display
```
Verifica los casos del FEEDBACK-ADMIN: ángulo degenerado ~90°, powerup
CRECER en extremos de pala, IA en el saque (8/8 a nivel DIFÍCIL), portales
+ estadio variable, trazas de cámara 3D (cenital + replay 360°) y saque del
perdedor. Verde + ASan/UBSan limpio es la condición de cierre de estas
unidades.

Arranca en la **pantalla de título** (JUGAR / IA: nivel / SALIR, clicable
o con ESPACIO). `PONG_AUTO=1` salta el menú y saca directo (capturas).

## Mecánicas de partido

- **Ángulo por punto de impacto**: la salida de la bola depende de dónde
  pega en la pala (hasta ~46°) más algo de "inglés" por la velocidad de
  la pala al golpear.
- **Obstáculo dinámico**: cada ~9-15 s un pilar naranja invade el campo
  (aviso parpadeante 1.2 s → pilar sólido ~9 s → parpadeo de salida).
  Rebota la bola (no cuenta como golpe de pala), proyecta sombra y es
  oclusor de la luz en 3D. Se retira en cada gol, pero el timer no se
  reinicia: reaparece cuando toca.
- **Cámara**: 2D con handheld sutil; 3D con toma RECTA y quieta en juego
  (handheld/trauma/cenital solo en punto anotado y victoria).
- **Audio**: `make assets` genera los WAV en `assets/` (correr desde
  `pong/`); un sonido que no cargue avisa por TraceLog, nunca falla en
  silencio.

## Correcciones de módulos salidas de esta demo

- **representa3d**: `RLR3_TerrainCfg` gana `ox`/`oz` — antes la malla de
  terreno nacía SIEMPRE en el origen (cuadrante +X/+Z) y tapaba media
  cancha; ahora el consumidor posiciona la rejilla en el mundo.
- **rlight**: su tick por-luz `RLC_Tick` colisionaba con el `RLC_Tick`
  del módulo camera al enlazarse juntos → renombrado a `RLC_LightTick`.
- **gphys** (sin cambios, verificado): a 1800 px/s la bola NO atraviesa
  palas (50/50 tiros al centro, 88/92 en bordes). El pase-tralez visto en
  3D era del juego: la pala se teletransportaba por encima de la bola y
  el solver la expulsaba con la normal invertida — `pala_mover` ya nunca
  cruza la posición de la bola.

## Mapa módulo → pieza del juego

- **ginput** — acciones con nombre (arriba/abajo/pausa/lanzar/fx/reiniciar),
  teclado conectado con `GI2_ConnectKeyboard`, bindings re-enlazables.
- **gphys** — bola (círculo dinámico, restitución 1), palas (cajas estáticas
  con velocidad inyectada: el efecto de pala en movimiento sale del solver de
  velocidad relativa), muros. Sin gravedad salvo el powerup CURVA.
- **gevent** — bus con despacho en punto fijo: `bola.muro`, `bola.pala`,
  `punto`, `powerup.nace`, `powerup.tomado`, `partida.fin`. Partículas,
  audio, shake y marcador cuelgan como suscriptores, no como llamadas sueltas.
- **ia** — pala CPU: instinto PERSEGUIR con zigzag (errar) parametrizado;
  la dificultad es `ia.nivel` (0/1/2) en gconf.
- **gui** — HUD, marcador, banner de powerups y menú de pausa por anclas;
  localización es/en en caliente; hit-testing de botones.
- **particles** — estela de la bola (aditivo), chispas de impacto, burst de
  punto; calidad por `particulas.calidad`.
- **camera** — tomas 2D (juego/cinemática) con blend + trauma en impactos;
  tomas 3D con handheld en pong3d.
- **postfx** — cadena scanline+vineta+cuantizar, APAGADA por defecto (F);
  decisión del admin tras Musi: el look neón lo dan color y partículas,
  el postfx es opcional y declarado en gconf.
- **audio** — buses sfx/master con volumen de gconf; 5 beeps WAV sintetizados
  (assets/generados por `make assets`); el núcleo decide (RLA), la demo aplica
  (RLAB): núcleo sin raylib.
- **gconf** — schema: postfx.*, ia.nivel, audio.volumen, velocidad.base,
  particulas.calidad, idioma; INI con hot-reload de callbacks.
- **gsave** — récords (rally máximo, victorias) + overrides de gconf como
  bloque binario; contenedor atómico con espejo y autosave.
- **telemetry** — scopes por subsistema (física, IA, partículas, GUI),
  gauges en vivo, overlay de escalones con F1.
- **texturas** — lienzo de cancha compuesto por decals: logo central neón
  (textura procedural) con animación ping-pong de rotación.
- **ganchos** — hospedadores bola/palas; la estela cuelga del ancla
  `bola.cola` y los destellos de los morros de pala (salida 2D/3D).
- **procedural** — semilla legible, campo de estrellas, textura del logo
  (fBm), posiciones de powerups y ángulo de saque: todo determinista.
- **representa3d** (solo 3D) — anillo de terreno fBm alrededor de la cancha
  (centro aplanado), malla por vértices+índices del núcleo.

## Estructura

```
pong/
  src/pong_core.c/.h   lógica y orquestación de módulos (sin raylib)
  demo_pong2d.c        ventana, render 2D, audio-aplicación, capturas
  demo_pong3d.c        ídem + cámara 3D, terreno, billboards
  assets/gen_wav.c     generador de los beeps y la música (make assets)
  tools/test_oraculo.c oráculo headless de lógica (make oraculo)
  tools/diag_audio.sh  diagnóstico de audio en la máquina real
```

## Uso

```sh
make assets          # regenera los WAV (solo una vez)
make                 # build/pong2d y build/pong3d
make shot2d          # captura PNG de la demo 2D (headless)
make shot3d          # captura PNG de la demo 3D

make RAYLIB_HOME=... X11ROOT=...   # rutas del sandbox (ver texturas/Makefile)
```

## Diagnóstico de render (sandbox/Xvfb)

`PONG_SKIP` (binario) aísla capas al capturar: 1=sin canvas texturas,
2=sin estrellas, 4=sin bordes, 8=sin partículas, 16=sin destellos de
ganchos; `PONG_INIT_SKIP` salta inits de módulos (1=ginput, 2=PONG_Init,
4=viewport, 8=RLPP_Load, 16=telemetría, 32=cancha, 64=estrellas).

Lecciones fijadas al depurar la captura (no son quirks de rlsw):

- **Paddles/bola invisibles**: `P.izq.w`, `P.der.w` y `P.bola.r` no se
  asignaban (memset a 0): rect de anchura 0 y círculo de radio 0. El halo
  se veía porque usa `r + 7`. Regla: todo campo dibujado debe inicializarse
  en `PONG_NuevaPartida`.
- **Blob blanco creciente en el logo**: el canvas se componía con decal
  ADITIVO sin re-base — cada frame sumaba el anillo al anterior hasta
  saturar. Regla: `RLTX_Compose` espera el lienzo limpio; rellenar el fondo
  antes de componer cada frame.
- **Segfault en `RGFW_copyImageData64`**: arrancar sin `DISPLAY` (o con un
  display inexistente) hace que RGFW siga con ventana NULL. En sandbox:
  `export DISPLAY=:99` siempre.
