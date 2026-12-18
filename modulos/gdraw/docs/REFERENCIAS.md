# REFERENCIAS — gdraw (puerta 1, catálogo §6.10 F0 #8)

Qué se estudió, qué se adopta, qué se descarta y por qué. Sin transcripción
de código: concepto según la regla de adopción del cuartel. Fichas del
cuartel (`Central-/ordenes/ProtoLab/rescate/fichas/`).

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta gdraw |
|---|---|---|
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto | SÍ el contrato duro: Begin+Add*+End como función PURA de la secuencia de llamadas (sin reloj, sin malloc, sin azar); la misma secuencia produce los mismos streams BIT A BIT (el oráculo exige gemelos memcmp y golden binario del digest). |
| `idtech/alfa-T7-frame-memory.md` | memoria por frame | SÍ la forma: TODA la geometría del frame vive en arrays fijos declarados en Init (compilables con `-D`); el frame anterior se descarta entero en Begin (frame allocator conceptual, sin free por primitiva). Cero malloc tras Init. |
| `idtech/alfa-T1-cvar-consola.md` | cvars tipo `r_debug*` | SÍ el espíritu: el debug draw se ENCIENDE Y APAGA por módulo consumidor; el núcleo no decide política (nada de límites globales ocultos), el que dibuja respeta el presupuesto de su cola. Compile-out `-DGD_DISABLED` para builds finales (stubs vacíos, ghost test). |
| `bgfx/alfa-B2-views-orden-frame.md` | orden de dibujado por vista | SÍ la separación: el núcleo emite streams como DATOS (posiciones + colores por tipo de primitiva, en orden de inserción estable); la capa raylib (`gdraw_raylib.h`, F1) es consumidora y decide el render state. El núcleo NUNCA toca GPU. |
| `defold/bravo-D27-buffer.md` | buffers como datos crudos | SÍ: streams contiguos con tamaño explícito y consulta `GD_View` de solo lectura; el consumidor recorre runs contiguos por tipo (líneas/AABB/OBB/esfera/texto), sin punteros ocultos. |

## Base vendored

Ninguna. C99 puro: las primitivas se expanden a vértices con aritmética
de `gmath` SOLO por copia de fórmulas elementales (el núcleo no enlaza
gmath para mantener el módulo autocontenido y verificable aislado; las
constantes (círculo unitario, caras del cubo) son tablas estáticas
generadas en tiempo de compilación con la MISMA fórmula que el oráculo
repite).

## Práctica del repo que gdraw ya sigue

- Errores como valores: Add rechaza con -1 la cola llena y los
  argumentos nulos; segmentos/parámetros fuera de rango se RECORTAN,
  no explotan; Begin/End NULL-safe e idempotentes por frame.
- Determinismo de la casa: orden de inserción estable (el debug draw NO
  ordena: dibuja en el orden en que se pidió, que es el orden con el
  que el programador piensa).
- Presupuesto medido y publicado (roadmap §6.10 F1: la cola limitada
  por presupuesto 0.3 ms; el núcleo mide Begin+Add×N+End con GT_Budget
  y límite duro).
- Goldens byte a byte + fuzz gtest con modelo espejo.

## Qué se descarta y por qué

- **Batching por material/state changes** (bgfx moderno): el debug draw
  no tiene materiales; un solo vertex format (pos+color) y dos topologías
  (líneas, puntos de ancla de texto). El batching es territorio de
  gbatch.
- **Depth-sorted transparency / render targets**: overlay de depuración
  de la época; se dibuja encima, en orden de inserción, sin sorter.
- **Texto con atlas propio en el núcleo**: el núcleo guarda SOLO la
  cadena y su ancla (pool de chars del frame); el atlas y el layout son
  de gfont (F3). Cero dependencia de fuentes en el núcleo.
- **Persistencia entre frames (trails/decal lifetime)**: territorio de
  gvfx (F3). gdraw es stateless por frame: lo que no se vuelve a pedir,
  desaparece.
- **Subpixel / AA / grosores > 1**: fuera del hardware objetivo
  (Intel HD 2000) y del presupuesto 0.3 ms; líneas de 1 px.

## Licencias

Sin código de terceros en el módulo. Las fichas citadas son material de
estudio del cuartel (código en repositorios externos, solo concepto).
