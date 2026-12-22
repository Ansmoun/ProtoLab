# MOTOR — IA (módulo 11): qué es y cómo funciona

> Escrito ANTES de programar (método de los dos mundos, orden admin).
> Módulo ALFA nº 6. Mismo camino del laboratorio: el NÚCLEO decide
> (percepción, prioridades, steering — matemática pura, headless,
> determinista) y la capa raylib APLICA (dibujar al agente y su estado).

## 1. Qué ES la IA aquí (modelo central)

- **Agente-como-dato** (componible, NO un cerebro monolítico): posición,
  velocidad, velocidad máxima, giro máximo, y UNA LISTA DE INSTINTOS con
  prioridad fija: HUIR > PERSEGUIR > ERRAR > quieto. Cada instinto es un
  booleano parametrizado con sus propios números (rango de pánico, rango
  de visión, campo de visión, radio de llegada).
- **Percepción simple**: distancia + cono de visión (rango y FOV
  declarados). `RL_AI_CanSee` es una función pura: sirve para el agente Y
  para el juego (el consumidor la usa para sus propias decisiones).
- **Decisión por prioridades** (utilidad mínima): cada Tick el agente
  puntúa sus instintos activos y ejecuta el de mayor prioridad que dispare
  (huida si la amenaza está dentro del rango de pánico; persecución si ve
  al objetivo; errar si no ve nada). Sin árboles dinámicos ni nodos
  asignables en runtime: la tabla es fija, los parámetros son del juego.
- **Steering de la época**: dirección deseada → girar hacia ella como mucho
  `turnRate` rad/s y avanzar `maxSpeed` — el mismo "giro limitado" de las
  naves y fantasmas de los 80 (Pacman nunca gira al instante). Con radio de
  llegada (arrive) para no vibrar sobre el objetivo.
- **Errar (wander)**: rumbo que deambula con ruido determinista de 3 senos
  (el mismo generador barato ya probado en Cámara), amplitud y frecuencia
  parametrizables.
- **2D y 3D con el MISMO núcleo**: el agente declara su plano
  (`RL_AI_PLANE_2D` ignora Z y usa el suelo XZ?? — NO: 2D usa X,Y; 3D usa
  X,Y,Z; el wander 3D añade deriva vertical amortiguada).

Restricción declarada: **Tick con 64 agentes ≤ 0.05 ms**, sin malloc,
determinista (misma semilla → mismos estados y trayectorias).

## 2. Mundo moderno (de dónde se copia la FORMA, no el código)

- **Behavior trees (Unreal/Halo 2)**: selección por prioridad de arriba a
  abajo, con condiciones como hojas. Se adopta la SELECCIÓN POR PRIORIDAD
  evaluada cada Tick. Se descarta: nodos dinámicos, decoradores,
  interrupciones con memoria — infraestructura de editor, no de núcleo.
- **Steering behaviors (Reynolds)**: seek/flee/wander/arrive como fuerzas
  combinables. Se adopta la taxonomía y el arrive. Se descarta la suma
  ponderada de fuerzas (no determinista entre implementaciones, difícil de
  probar con números exactos): aquí los instintos NO se suman, SE ELIGE
  uno por prioridad — más predecible y más barato.
- **Máquinas de estados finitos**: se adoptan como RESULTADO (el estado del
  agente es legible: IDLE/SEEK/FLEE/WANDER) sin implementar un framework
  de estados con transiciones declaradas: la prioridad ya ES la transición.

## 3. Mundo de época (de dónde se copia la RESTRICCIÓN)

- **Pacman (1980)**: 4 fantasmas con personalidades distintas = 4 juegos de
  parámetros sobre EL MISMO código de persecución. Se adopta: un solo
  núcleo, personalidades por parámetros (pánico corto = cobarde, visión
  larga = cazador).
- **Giro limitado (asteroids/pacman)**: nunca girar más de X por frame.
  Se adopta como `turnRate` — es lo que hace que la IA se vea viva y no
  teletransportada.
- **Presupuesto por frame (era 8/16-bit)**: la IA "pensaba" por turnos o
  cada N frames. Se adopta como escalera de calidad: en calidad baja los
  agentes DECIDEN cada 4 Ticks y solo steering cada Tick — invisible al
  ojo, la mitad del coste.

## 4. La fusión y qué se descarta, explícitamente

| Del mundo moderno                      | Del mundo de época                      |
|----------------------------------------|------------------------------------------|
| selección por prioridad (BT)           | personalidad = tabla de parámetros       |
| taxonomía seek/flee/wander/arrive      | giro limitado (turnRate)                 |
| percepción con cono FOV + rango        | presupuesto: decidir cada N frames (q)   |
| estado legible por el juego            | ruido de tablas para el wander           |

Se descarta de ambos mundos: pathfinding A*/navmesh (necesita rejilla del
mundo — el módulo de Físicas/mundo no existe; cuando exista se llama por
API y el steering local se queda igual), sumas ponderadas de fuerzas,
árboles con memoria/interrupciones, aprendizaje de cualquier tipo.

## 5. Relación con otros módulos (por API pública)

- **Telemetría (14)**: la demo se mide a sí misma (scope `ai_tick`).
- **Cámara (3)**: si la IA "pide" atención (grito de alarma), es el
  consumidor quien llama a `RLC_Trauma()` — la IA no llama al render.
- **Físicas (8) / mundo con colisión — NO EXISTE AÚN**: los agentes no
  chocan; el consumidor puede corregir posición tras `RL_AI_Tick` (el
  núcleo lee la posición corregida en el siguiente Tick — diseño sin el
  módulo, como permite la orden).
