# MOTOR — Deformación de mallas y materiales (módulo 19): qué es y cómo funciona

> Escrito ANTES de programar (método de los dos mundos, orden admin).
> Módulo ALFA nº 7. El NÚCLEO decide (material + respuesta de los
> vértices — matemática pura sobre buffers, headless, determinista) y la
> capa raylib APLICA (sube los vértices deformados y dibuja).

## 1. Qué ES la deformación aquí (modelo central)

- **El material se DECLARA con parámetros, no con código por caso**
  (como los surface types de los shooters: metal, madera, carne):
  - `stiffness` (rigidez): cuánto se hunde por unidad de impacto.
  - `recovery` (recuperación elástica): fracción que VUELVE por segundo.
  - `plasticity` (plasticidad): fracción del hundimiento que QUEDA.
  - `damping`: cuánto de la onda de recuperación se amortigua.
- **Impacto = dato, no evento físico**: el módulo recibe (punto, fuerza,
  radio) y responde deformando. Si hay módulo de Físicas (8), el CONSUMIDOR
  le pregunta el impulso y el contacto y se los pasa aquí — la deformación
  no nace solo de colisiones (viento, estilizado, morphs no tienen física).
- **Elástico/plástico separado desde el día 1**: cada vértice guarda su
  desplazamiento TOTAL; la parte elástica decae hacia cero con el tiempo,
  la plástica permanece. La chapa se abolla y QUEDA abollada; la goma
  vuelve. Es la misma matemática con dos escalares de material.
- **Núcleo sobre buffers de vértices puros** (float[3], sin raylib): una
  malla aquí es un array de posiciones. Falloff local por radio: solo los
  vértices dentro del radio del impacto se tocan (kernel suave 1-t²),
  tabla de vértices de la época.
- **2D y 3D con el MISMO núcleo**: la malla 2D es un plano de vértices
  (X,Y) con desplazamiento en Z — un sprite que se comba; la 3D es un
  volumen. El kernel y el material no saben cuál es cuál.

Restricción declarada: **impacto sobre malla de 1024 vértices ≤ 0.05 ms**,
sin malloc, determinista (mismo impacto → mismos vértices, diff exacto 0).

## 2. Mundo moderno (de dónde se copia la FORMA, no el código)

- **PBD/XPBD y soft bodies (Bullet, gestionados por solvers)**: se adopta
  la idea de QUE la deformación es un estado que se integra por pasos, con
  rigidez como parámetro del solver. Se descarta el solver de restricciones
  completo (distancias, volúmenes): presupuesto y complejidad de unidad 1;
  queda anotado en ROADMAP cuando el material lo pida de verdad.
- **Surface types de los shooters (metal/madera/carne)**: se adopta tal
  cual como tabla de materiales declarada con parámetros.
- **Morph targets y skinning**: se adopta la idea de desplazamientos por
  vértice como estado propio del mesh (nuestro dent ES un morph dinámico).
  Se descarta skinning/huesos en esta unidad (los sprites con huesos son
  otra unidad del ROADMAP).
- **Vertex shaders de deformación**: se anota como aceleración futura
  (RLSW del laboratorio no soporta GLSL — aquí la deformación es CPU y
  medible; el hook queda documentado).

## 3. Mundo de época (de dónde se copia la RESTRICCIÓN)

- **Tablas de vértices precalculadas (era 8/16 bits, PSX/N64 wobble)**:
  deformar es tocar una tabla de números, con kernels baratos y lookup —
  se adopta: kernel de falloff analítico barato (sin sqrt salvo una vez por
  vértice candidato), sin estructuras dinámicas.
- **Squash & stretch de sprites**: deformación estilizada con DOS
  escalares; se adopta como modo estilizado del material (aplastar/doblar
  viene en unidad posterior, la base de buffers ya lo soporta).
- **Mode 7 / distorsiones de plano**: deformar el plano por columna/fila —
  se anota para la unidad de viento/tejidos.

## 4. La fusión y qué se descarta, explícitamente

| Del mundo moderno                          | Del mundo de época                        |
|---------------------------------------------|-------------------------------------------|
| material declarado con parámetros (surfaces)| tabla de vértices + kernel barato          |
| elástico/plástico como estado integrado     | falloff local por radio (solo vecinos)     |
| desplazamiento por vértice = morph dinámico | presupuesto: tocar solo vértices en radio  |
| calidad = núcleo del solver (aquí: submuestra/frecuencia) | amortiguación fija barata |

Se descarta de ambos mundos: solver de restricciones PBD completo (unidad
futura de soft body), skinning/huesos, deformación en GPU (RLSW sin GLSL),
Físicas propia (el impulso llega por API del consumidor).

## 5. Relación con otros módulos (por API pública)

- **Telemetría (14)**: la demo se mide (scope `rldf_impact`, `rldf_tick`).
- **Cámara (3)**: el consumidor sacude la cámara con `RLC_Trauma()` cuando
  el impacto es fuerte — la deformación no llama al render.
- **Físicas (8) — NO EXISTE AÚN**: el impacto llega como dato
  (punto/fuerza/radio); cuando exista, el consumidor hace de puente.
- **Partículas (1)**: el consumidor puede emitir chispas en el punto de
  impacto (en la demo, por API pública de rlpt).
