# MOTOR.md — qué es animar un esqueleto aquí (módulo 2, VRM/VRMA)

## 1. Qué ES aquí

El runtime de animación esquelética: un **esqueleto declarado por huesos**
(padre + reposo), **clips de keyframes** (canales de traslación/rotación/
escala por hueso, con tiempos), **muestreo con interpolación** (lerp para
posición/escala, slerp para rotación — sin gimbal lock), **blending por
pesos** (cross-fade con transición limpia entre clips), **máquina de
reproducción** (loop, velocidad, stop) y **composición de la pose mundial**
en una pasada padres→hijos (el mismo camino que ganchos demostró).
Presupuesto de huesos parametrizable por calidad (LOD de esqueleto, lección
directa de la era). La lectura del fichero .VRMA real (contenedor glTF-Binary
+ JSON) es la capa de recursos: el núcleo consume clips ya en memoria con
la MISMA estructura de datos que define VRMA (canales por hueso humanoide).

## 2. Mundo moderno — motores maduros

- **Unity/Godot (import VRM)**: mapean los huesos del modelo a la tabla
  HUMANOIDE estándar de VRM (hips, spine, chest, neck, head, hombros,
  brazos, piernas...) — el retarget existe porque los nombres son una
  tabla, no convenios.
- **Máquinas de animación**: clips como estados, cross-fade con duración
  fija, pesos normalizados; Godot aplica el blend por canal.
- **VRMA (VRM Animation)**: un glTF con extensión `VRMC_vrm_animation`:
  pistas de rotación/traslación por nodo humanoide, expresadas como
  keyframes con tiempos en segundos.
- Se toma de lo moderno: la **tabla humanoide** como schema (los huesos se
  registran por NOMBRE canónico), **cross-fade por pesos normalizados**,
  y el **formato de clip** (canales con pares tiempo/valor).

## 3. Mundo de época — hardware limitado

- **PS2/GCN**: presupuesto de huesos por personaje (~20-30 en juego, skin-
  ning por vértices en hardware); las animaciones eran pistas de quats
  comprimidos, un solo clip activo por malla casi siempre.
- **Blending de la era**: cross-fade lineal a peso fijo en N frames; nada
  de grafos de estados generales.
- Se toma de la época: **presupuesto fijo de huesos/clips/samplers**,
  **cero malloc tras Init**, **un pase de muestreo+blend+composición por
  frame** O(huesos activos), y **LOD de esqueleto parametrizable** (calidad
  0 = todos los huesos; 1 = sin dedos; 2 = núcleo humanoid).

## 4. La FUSIÓN — qué se toma de cada lado y por qué

1. **Tabla humanoide como schema** (moderno): `GAN_DefineBone` recibe el
   nombre canónico VRM; `GAN_Humanoid(id)` devuelve su rol estándar. El
   retarget futuro y la carga .VRM dependen de esta tabla, no de nombres.
2. **Clips = canales con keyframes** (moderno, formato VRMA):
   `GAN_ClipBegin/Track/End`; cada canal es una lista ordenada de pares
   (t, valor) por hueso; el muestreo busca el segmento y interpola.
3. **Muestreo con slerp** (moderno con matemática de la era): rotación con
   nlerp normalizado (slerp completo es caro y en huesos el nlerp basta —
   la era lo hacía así), posición/escala con lerp; fuera de rango: clamp
   al primer/último keyframe (clamp, no loop — el loop lo decide el
   sampler).
4. **Cross-fade con pesos normalizados** (moderno): dos samplers activos
   máximo por defecto (presupuesto); el peso de salida baja linealmente
   mientras el de entrada sube; al terminar, el saliente muere (lápida).
5. **LOD de esqueleto parametrizable** (época): `GAN_SetQuality` filtra
   qué huesos se actualizan por frame (0 = todos, 1 = sin dedos, 2 = núcleo
   humanoid). Los huesos fuera de calidad conservan su última pose.
6. **Presupuestos y una pasada** (época): `maxBones` 0=64, `maxClips` 0=16,
   `maxSamplers` 0=4; `GAN_Tick` = muestrear samplers activos + blend +
   componer mundo, todo O(huesos), cero malloc.
7. **Composición mundial compartida** (ecosistema): la matemática quat es
   la misma lección de rlight/ganchos — implementación propia mínima, sin
   librerías.

**Lo que se DESCARTA y por qué:**
- **Parseo de glTF/JSON en el núcleo v0.1**: la capa de recursos (lectura
  del contenedor GLB y del JSON de VRMA) es un paso aparte y honesto; el
  runtime consume la estructura YA extraída. Anotado como siguiente unidad
  en ESTADO.md, no escondido.
- **IK, retarget completo, blend trees arbitrarios**: el cross-fade cubre
  la transición limpia que pide el módulo; grafos generales son otro módulo.
- **Skinning de vértices**: consume poses; el skinning real pertenece a la
  capa de render (raylib), no al runtime.
- **Física secundaria (pelo, faldas)**: módulo de Físicas (8); aquí solo
  el esqueleto rígido.
- **Compresión de keyframes**: la arena de clips es memoria acotada pero
  sin compresión cuántica; medir primero (la era comprimía porque debía).

### Coste declarado (contrato, verificado en el oráculo)
- `GAN_Tick` con 30 huesos y 2 samplers activos: **≤ 0.05 ms**.
- Cero malloc tras `GAN_Init`; presupuesto fijo de huesos/clips/samplers.

## 5. Lecciones de las bases del ecosistema (revisadas, NO copiadas)

- **ganchos (20)**: composición padres→hijos con quats y orden de
  declaración como pasada topológica — mismo método, probado aquí también.
- **open-aurum**: animación con nombres de hueso sueltos y búsqueda por
  strcmp en caliente cada frame; aquí los ids se resuelven UNA vez al
  declarar pistas.
- **Lane**: schema explícito vence al guess — la tabla humanoide ES el schema.

## 6. Límites honestos (lo que ganim NO hace, v0.1)

- No skinnea vértices ni renderiza.
- Sin IK ni blend trees; cross-fade entre 2 samplers.
- Sin compresión de keyframes (arena acotada, medido en el oráculo).
- Sin física secundaria.
- Lector GLB (v0.1, hecho): nodes con nombre → huesos (roles humanoid de
  VRM), TRS del nodo → rest, animations → clips (canales rotation/
  translation/scale, acceso directo al chunk BIN sin copiar). Con
  animaciones solo se definen los huesos animados + ancestros (un .VRM
  real arrastra cientos de nodos de malla); sin animaciones, todos los
  nodos nombrados. JSON parser mínimo propio (DOM desechable con malloc
  solo durante la carga; cero asignaciones por frame). Fuera de alcance:
  morph targets/weights, skins de vértices, ficheros .bin externos,
  texturas y mallas — eso es de otros módulos.

## 7. v0.1.1 — el lector .VRM/.VRMA (unidad U4)

Un .VRM y un .VRMA son el MISMO contenedor (GLB de glTF 2.0: magic
"glTF", chunk JSON, chunk BIN); un .VRMA es solo una animación dentro de
ese contenedor. La decisión moderna (Unity/Godot: el asset se importa a
la estructura del motor y el runtime NUNCA toca el fichero) se fusiona
con la de época (cargar de una tirada, sin re-lecturas, sin copiar de
más): el lector mapea el fichero a la API pública del núcleo —
DefineBone/SetRest/ClipBegin/Track/ClipEnd — y desaparece; el runtime
solo ve huesos y clips. Los keyframes se copian UNA vez a la arena del
núcleo; el DOM del JSON se destruye al terminar la carga.

## 8. v0.2 — el VISOR DEL SOLDADO ALIGERADO (demo visual de madurez, OMEGA)

El requisito de madurez del registry pide demo visible: ganim no skinnea
vértices (límite honesto §6), así que el visor renderiza el ESQUELETO:
cápsula por hueso entre la pose mundial del padre y la del hijo (GAN_
GetWorld), esferas en las articulaciones. Es la técnica de la era para
ver un rig animado sin malla (los motores software y las herramientas
de animación pintan huesos como cajas/líneas; el coste es O(huesos),
~2k triángulos a 21 huesos — nada para GL 3.3).

### Referencias (qué se tomó de dónde)

- **Ficha Godot G7 (Central-, `rescate/fichas/godot/bravo-G7-animacion.md`)**:
  el pipeline de mezcla por fases con pesos ya vive en el núcleo (§2); el
  visor lo CONSUME tal cual (Play/CrossFade/Tick/GetWorld), nada nuevo en
  el mixer. La lección aplicada al demo: el cross-fade es un pipeline
  verificable (2 samplers a mitad de fade, 1 al morir el saliente, pose
  continua — el modo --auto lo comprueba con números).
- **Ficha H2 Handmade Hero (determinismo)**: el modo --auto alimenta
  GAN_Tick con dt fijo de 1/60 (las fases son deterministas aunque el
  render real corra a otra velocidad); el fps se mide aparte, sin cap.
- **gassets (hermano)**: el esqueleto y los clips del soldado NO viven en
  el código: viven en un .vrm del disco escrito por el propio demo
  (fixture determinista por variante) y entran por el pipeline —
  GA_HOST (vigía mtime) publica, GA_DrainReloads consume, la recarga es
  Shutdown/Init + GAN_LoadGLB. El hot-reload en vivo (tecla R) es el
  camino G2 de gassets documentado en su MOTOR.md, ejercido de verdad.
- **Quirk de captura RLSW**: el framebuffer nace abajo-izquierda; la
  captura se endereza (ImageFlipVertical) antes de exportar la PNG.

### Presupuesto de rendimiento (medido en el sandbox, RLSW software)

- Ventana 1280x720, 21 huesos → ~2k triángulos: **76 fps sin cap** en el
  renderer 100% software (CPU, sin GPU) — el objetivo interno >=60 fps se
  cumple con margen; en GL 3.3 con GPU el presupuesto sobra.
- Tick de ganim en el frame del visor: 0.0002 ms (21 huesos, 1 sampler;
  contrato del módulo <= 0.05 ms).
- GA_HOST_Tick + DrainReloads por frame: amortizado O(vigilados), cero
  malloc en la ruta del frame; la recarga (malloc de carga) solo ocurre
  en el evento.

### Regla del fixture (lección del oráculo)

El lector define "huesos animados + ancestros" (§7): un clip que no toca
un hueso lo deja fuera del esqueleto. El visor quiere los 21: el clip
`idle` respira TODO el esqueleto (amplitudes 0.01–0.03 rad) — realista
Y garantiza el esqueleto completo con una sola animación.
