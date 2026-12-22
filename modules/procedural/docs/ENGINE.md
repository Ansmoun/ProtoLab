# MOTOR — Generación Procedural y Determinismo (módulo 9)

> Escrito ANTES de programar (método de los dos mundos, orden admin).
> Módulo ALFA nº 10. Sin aplicación propia: el día que haga falta generar
> algo, se activa. Núcleo puro (PRNG + streams + ruido + mazos — todo
> entero, headless, determinista) y la capa raylib solo DIBUJA.

## 1. Qué ES la generación aquí (modelo central)

- **PRNG entero propio** (xorshift64*): aritmética entera pura, SIN
  depender del `rand()` de la plataforma ni de trigonometría — la misma
  semilla produce LA MISMA secuencia en cualquier máquina. Es el
  determinismo de contrato, no un efecto.
- **Streams deterministas por nombre**: del seed maestro se derivan
  streams independientes (stream del "terreno", del "enemigos", del
  "botín"). Consumir uno NO mueve a los demás — la lección moderna de PCG
  (O'Neill): cada sistema genera en paralelo y el mundo entero es
  reproducible.
- **Ruido de valor por tabla-hash entera** (2D/3D, interpolación suave) y
  **fBm** (suma de octavas): amplitud, frecuencia, octavas y persistencia
  parametrizados. Nada de simplex patentado: value noise entero basta y
  es portable al 100%.
- **Mazos de Rogue**: habitaciones colocadas sin solaparse en una rejilla
  y pasillos en L que las conectan por orden — la generación de la época,
  determinista y verificable (una BFS prueba que todo está conectado).
- **2D y 3D con el MISMO núcleo**: el ruido tiene versión 2D y 3D con el
  mismo hash; el mazo es una rejilla 2D que sirve de plano de nivel 3D.

Restricciones declaradas: **fBm 64×64 con 4 octavas ≤ 0.05 ms**, **mazo
32×32 con 12 salas ≤ 0.05 ms**, sin malloc, determinista (misma semilla →
memcmp = 0).

## 2. Mundo moderno (de dónde se copia la FORMA, no el código)

- **PCG (O'Neill) y streams**: se adopta la idea de streams derivados con
  identificador, no UN generador global. Se descarta PCG completo (el
  xorshift64* de la época cubre el contrato con menos estado).
- **OpenSimplex**: se descarta (patentes/historia y coste); el value noise
  entero con interpolación suave (smoothstep) cubre terrenos y nubes.
- **Wave Function Collapse**: se anota en ROADMAP como unidad futura
  (necesita restricciones por tile y propagación — otra liga de coste).

## 3. Mundo de época (de dónde se copia la RESTRICCIÓN)

- **Rogue (1980) y sus mazos**: habitaciones + pasillos en L sobre
  rejilla, todo entero — se adopta el algoritmo tal cual conceptualmente,
  parametrizado (nº de salas, tamaños, intentos).
- **xorshift (Marsaglia)**: el generador que cabe en la consola de la
  época: 8 bytes de estado, 3 operaciones. Se adopta como corazón.
- **Tablas deterministas**: los valores "aleatorios" de la época eran
  tablas; hoy el stream determinista ES esa tabla, generada al vuelo.

## 4. La fusión y qué se descarta, explícitamente

| Del mundo moderno                       | Del mundo de época                      |
|------------------------------------------|------------------------------------------|
| streams derivados por sistema (PCG)      | xorshift64* entero (8 bytes de estado)   |
| value noise + fBm por octavas            | mazos de Rogue: salas + pasillos en L    |
| contrato: misma semilla = mismo mundo    | todo aritmética entera (portable)        |
| API componible (núcleo sin render)       | verificable por BFS (conectividad)       |

Se descarta de ambos mundos: simplex/OpenSimplex (portabilidad y patentes),
WFC en unidad 1 (ROADMAP), rand()/srand() de la plataforma (no determinista
entre máquinas), cualquier dependencia de coma flotante en el PRNG.

## 5. Relación con otros módulos (por API pública)

- **Telemetría (14)**: la demo se mide (scope `rlpg_dungeon`, `rlpg_fbm`).
- **Representación 3D (7)**: la salida del fBm ES un heightmap — el
  consumidor lo pasa a `RLR3_TerrainFromBytes` (composición demostrada).
- **Partículas (1)** / **IA (11)**: sus PRNG internos ya son de la casa;
  el consumidor puede sustituirlos por streams de RLPG (anotado).
- **Texturas (5)**: un PNG generado con el ruido puede pegarse como decal.

## 6. Semillas legibles (unidad 10) — dos mundos

- Época: los códigos que se copiaban A MANO de las pantallas de shareware
  y roguelike (mayúsculas, cortos, con guiones); y los códigos de
  “password” de NES, que empaquetaban estado en caracteres imprimibles
  pensados para dictado y transcripción.
- Moderno: alfabeto base32 Crockford (sin I/L/O/U) que elimina las
  confusiones 0/O y 1/I/L; entero decimal se acepta tal cual (Minecraft);
  texto libre pasa por FNV-1a 64 (hash barato, determinista, portable).
- La fusión: la FORMA moderna (hash de texto, código compacto) con la
  RESTRICCIÓN de época (transcribible a mano, sin ambigüedad visual,
  acepta mayúsculas/minúsculas y errores de dictado al decodificar).
- Descartado: hashes criptográficos (coste innecesario), base64 (mezcla
  mayúsculas/minúsculas y símbolos ambiguos), checksum de validación
  completo (el roundtrip + alfabeto cerrado ya detecta erratas comunes).

## 7. Par layout/paint (code-first)

```c
typedef struct RLPG_Pair { RLPG_Rng layout, paint; } RLPG_Pair;
void     RLPG_PairInit(RLPG_Pair *p, uint64_t masterSeed);
uint32_t RLPG_LayoutNext(RLPG_Pair *p);
uint32_t RLPG_PaintNext(RLPG_Pair *p);
```

- Dos streams derivados de la misma semilla maestra con IDs fijos:
  `layout` para posición/colisión y `paint` para color/decoración.
- Consumir uno no afecta al otro; misma semilla → mismas secuencias.
  Esto reproduce el contrato de `fast-fps` sin copiar su RNG Rust.
- Verificación en `../../../test/procedural/test_core.c`: independencia, reproducibilidad,
  semilla distinta y NULL seguro.
