# MOTOR — Post-proceso (módulo 18): qué es y cómo funciona

> Escrito ANTES de programar (método de los dos mundos, orden admin).
> Módulo ALFA nº 3. Premisa del backlog: se apoya en shaders ya existentes
> (raylib trae postproceso de ejemplo); aquí la capa de DECISIÓN (qué cadena
> de efectos corre, con qué intensidad y bajo qué presupuesto) es núcleo
> headless puro, y la aplicación (render-to-texture + cadena de shaders) es
> capa fina raylib. Lección sellada del backlog: la estilización aislada
> falla (pipeline toon de ShakoTan descartado) — el "look retro" es una
> CAPA parametrizada, no código repartido por el juego.

## 1. Qué ES el post-proceso aquí (modelo central)

- **Efecto**: un paso de pantalla con TIPO, INTENSIDAD 0..1 y COSTE
  declarado (peso relativo medible). Nada de todo-o-nada.
- **Cadena**: los efectos viven en una pila con ORDEN CANÓNICO (la época
  manda: paleta → cuantizar → dither → scanline/CRT → viñeta; el orden no es
  gusto, es cómo se componen sin peleas: cuantizar antes de dither, dither
  antes de cualquier distorsión de línea).
- **Presupuesto**: la cadena se ejecuta SOLO si cabe; si no cabe, se degrada
  por prioridad declarada (el dither barato sobrevive, el bloom caro muere
  primero). Degradación automática = parametrización contra reloj.
- **Decisión separada de aplicación**: el núcleo decide QUÉ corre, con qué
  intensidad y en qué orden; el backend raylib lo APLICA (RT + shaders).
  Igual que Audio: decidir sin hardware, aplicar en capa fina.

Restricción declarada: decidir la cadena del frame cuesta **≤ 0.01 ms** en
CPU (el coste real es GPU y se declara POR EFECTO como peso; la verificación
de pesos reales es Fase de laboratorio con GPU).

## 2. Mundo moderno (motores y librerías maduras)

- **Post-stacks de Unity (URP Volume) / Unreal (post-process volumes)**:
  efectos declarados en VOLUMENES con peso/intensidad, blending, y orden
  fijo del pipeline. Lección: la intensidad es un dato, no un shader nuevo;
  y el orden pertenece al motor, no al usuario.
- **Cadena de RTs de Godot/Bevy**: cada efecto = un pase render-target;
  encadenar = ping-pong de texturas. Lección: N efectos = N pases; el coste
  es lineal en pases y el presupuesto decide cuántos pases caben.
- **LUTs de color** (Hable/ACES, paletas): transformar color por tabla, no
  por matemática por píxel. Lección época+moderna: la paleta es la
  optimización Y la estética a la vez.

## 3. Mundo de época (hardware limitado)

- **Paleta de 256 colores + dither ordenado Bayer** (EGA/VGA, LucasArts,
  PS1): cuantizar el color a una paleta fija y mezclar píxeles con la matriz
  de Bayer para SIMULAR más tonos. El dither va DESPUÉS de cuantizar y su
  intensidad es el tamaño del punto.
- **Scanlines/CRT** (arcade, VGA real): oscurecer líneas alternas y curvar
  la geometría; coste casi cero, vendía "monitor" sin GPU extra.
- **Viñeta y tinte por overlay**: un quad multiplicativo encima de todo;
  la "atmósfera" de la época era UNA capa, no una cadena de 20 pases.
- **Mode 7 / distorsiones por tabla**: distorsión de pantalla por tabla
  precalculada (el "wobble" de N64/PSX) — distorsión barata por LUT.

## 4. La fusión (qué se toma de cada lado y por qué)

| Capacidad | Tomado de | Por qué |
|---|---|---|
| Efectos como datos con intensidad 0..1 | URP/Unreal volumes | un shader por TIPO, la intensidad es parámetro (uniforme), no código |
| Orden canónico de la cadena | época (cuantizar→dither) + pipeline fijo de motores | el orden incorrecto rompe la estética (dither sobre color continuo = ruido); el usuario no elige orden, elige efectos |
| Presupuesto con degradación por prioridad | Bevy/Godot (pases) + época (presupuesto fijo) | en máquina humilde la cadena se encoge sola, sin toques manuales |
| Paleta + cuantización + dither Bayer 4x4 | época (VGA/PS1) | el look retro REAL es matemática de la época, exacta y barata |
| Scanlines y viñeta como pases baratos | época (overlay) | 1 lectura por píxel, coste conocido, venden CRT sin GPU extra |
| Decisión headless + aplicación en capa fina | mismo camino que Audio/Telemetría (rlight) | testeable con números exactos, backend intercambiable |

**Descartado** (y por qué): LUTs 3D de 64³ (memoria y coste de GPU sin caso
para estética retro; la paleta de la época ES la LUT), motion blur por
acumulación (necesita historia de frames y presupuesto de GPU que no se
puede garantizar en la máquina objetivo — queda como fase posterior si se
pide), distorsión geométrica real del CRT (curvar la malla de la pantalla:
fase posterior, no v1).
**Integrado vs. construido**: los shaders concretos de la capa fina se
basan en las técnicas estándar (Bayer 4x4, scanline, viñeta radial) —
matemática universal, escrita aquí en GLSL mínimo; no se copia ningún
shader de ejemplo entero de raylib (se escriben al formato del módulo con
uniforme de intensidad, que es lo que los ejemplos no traen).

## 5. Parametrización

- Intensidad por efecto 0..1 en vivo; encendido/apagado por efecto.
- Presupuesto del frame (suma de pesos activos); si se pasa, degradación
  automática del menos prioritario, con orden de sacrificio declarado.
- Cuantización: niveles de color parametrizados (por defecto 32).
- Dither: tamaño del punto (escala del patrón Bayer).
- Scanlines: grosor y frecuencia; viñeta: radio y fuerza.
- Escalón global de calidad (0-3) que selecciona subconjuntos por defecto.

## 6. Límites honestos

- El núcleo no renderiza: decide. La prueba visual de los shaders es de
  laboratorio con GPU (como Telemetría/Audio).
- Los pesos de coste son DECLARADOS y verificados en GPU real en Fase 3;
  hasta entonces gobiernan el orden de degradación, no los ms reales.
- Sin motion blur, sin aberración cromática, sin curvatura CRT en v1.
- Un solo pase por efecto (sin multi-sample); el dither es de pantalla
  (no textura-dependiente), la paleta es global (no por material).
