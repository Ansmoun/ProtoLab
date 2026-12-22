# MOTOR — Telemetría (módulo 14): qué es y cómo funciona

> Escrito ANTES de programar (método de los dos mundos, orden admin).
> Módulo ALFA nº 1 de la lista: la más pequeña y la que sirve a todos.
> Hora de inicio de la sesión: **2026-12-15 02:51 UTC** (jornada 5 h).

## 1. Qué ES la telemetría aquí (modelo central)

La telemetría es **un registro por frame de canales medidos que vive FUERA
del render**. Tres tipos de canal:

- **Scope (tiempo)**: un par begin/end con nombre mide cuánto dura una
  función o fase del frame. Se anida (jerarquía implícita por pila fija).
- **Contador**: cuántas veces pasó algo este frame (llamadas, draws, NPCs).
- **Gauge**: un valor puntual del frame (memoria viva, luz más cara, cola).

El juego la alimenta en sus funciones (1 par de llamadas por medición);
la telemetría agrega por frame, guarda historia corta en anillos, compara
contra **presupuestos declarados** y expone: lectura actual (ms/valor),
historia, y una **captura determinista** (reloj inyectable) que sirve de
oráculo. Agnóstica 2D/3D: no conoce raylib, no conoce planos; el overlay es
una capa fina aparte. Como `rlight`, núcleo reciclable + salida delgada.

Restricción declarada (principio 3 del laboratorio): **el coste propio del
núcleo ≤ 0.05 ms por frame con 16 canales activos** en una máquina clase
Celeron 847, y **cero asignación dinámica** en el camino caliente. El coste
se mide contra esa cifra, no "va bien".

## 2. Mundo moderno (motores y profilers maduros)

Investigado con fuentes (2026-12-15):

- **Tracy** ([bugnet.io/blog/fix-tracy-profiler-frame-marker-missing-zones]):
  zonas (`ZoneScoped`) + `FrameMark` por frame + plots temporales + flame
  graphs. Lecciones: (a) el instrumento debe **compilar a nada** cuando se
  desactiva (una define y no queda ni la llamada); (b) el frame es la unidad:
  sin `FrameMark`, las zonas quedan huérfanas; (c) envolver el profiler en un
  macro propio (`PROFILE_FUNC`) para poder cambiar de motor sin tocar cada
  archivo.
- **Remotery** ([github.com/Celtoys/Remotery]): profiler CPU/GPU en tiempo
  real **en un solo archivo C** con visor remoto web. Lecciones: un
  instrumento de este nivel cabe en C puro sin dependencias; los anillos de
  memoria fija son el camino; los "sample paths" (GPU) se modelan como canales
  más, no como código especial.
- **Unity Profiler / Unreal `stat unit`/`stat fps`**: jerarquía por
  subsistema con **presupuestos** explícitos (Unreal pinta en rojo lo que se
  pasa del suyo), separación CPU/GPU, y overlays que se conmutan por tecla
  dentro del juego sin reiniciar.
- **Dear ImGui `PlotHistogram`/sparklines**: la historia corta dibujada como
  barras es la forma más barata de ver tendencia sin parsear nada.

Qué abstraen los buenos: canal con nombre, agregación por frame, jerarquía,
presupuesto con aviso, captura/export para comparar corridas, cero coste
cuando está apagado.

## 3. Mundo de época (hardware limitado)

- **`r_speeds` de Quake** ([quakewiki.org/wiki/r_speeds]): cvar que imprime
  por pantalla estadísticas y tiempos por subsistema del render. Sin HUD
  bonito: texto plano con números que el desarrollador interpreta. Coste ~0
  (printf en pantalla cuando se pide).
- **`showturtle` de Quake** ([github.com/id-Software/Quake TECHINFO.TXT]):
  una **tortuga** en la esquina cuando el frame cae por debajo de objetivo —
  el aviso de presupuesto como icono, medible por el jugador en máquina
  débil.
- **Contadores de frame de 8/16-bit**: el presupuesto no se medía, se
  **declaraba**: N sprites por scanline, un VBlank, un ciclo de CPU fijo por
  frame; el juego se diseñaba contra ese número y el HUD de debug mostraba
  los contadores crudos (sprites, ciclos, bank switches).
- **HUDs de debug de consola (PS1/PS2)**: overlays de texto fijo con FPS,
  número de polígonos y draw calls; sin gráficas, sin allocations.

Qué convencía de la época: coste conocido y casi cero, número crudo legible,
aviso visual de presupuesto, nada dinámico (todo arreglo fijo).

## 4. La fusión (qué se toma de cada lado y por qué)

| Capacidad | Tomado de | Por qué |
|---|---|---|
| Scope begin/end + macro `RLT_SCOPE` | Tracy | la ergonomía de zona; y como Tracy, **compila a nada** con `RLT_DISABLED` (lección: el toggle a nivel de build, no de runtime) |
| `RLT_FrameBegin/End` como unidad | Tracy (`FrameMark`) + contadores de época | el frame manda: todo canal se agrega y se cierra por frame; FrameEnd cierra scopes colgados (época: el VBlank corta todo) |
| Reloj INYECTABLE + captura determinista | nuevo (exigido por el oráculo del laboratorio) | los profilers modernos son no-deterministas; el oráculo necesita corridas reproducibles: mismo guion → misma captura byte a byte |
| Anillos de historia en arreglos fijos | Remotery + época | cero malloc, coste O(1) por push, memoria acotada |
| Presupuesto por canal + aviso | Unreal `stat` (rojo) + `showturtle` | el presupuesto DECLARADO con aviso visual es la mitad del valor; la mitad de época (icono/flag barato) sobrevive como flag consultable y como color del overlay |
| Overlay de texto plano + barras | `r_speeds` + ImGui sparkline | texto barato primero; barras de historia opcionales por escalón de calidad (parametrizado, nada de todo-o-nada) |
| Un solo C sin dependencias para el núcleo | Remotery | reciclable: el núcleo no arrastra ni raylib; el overlay de raylib es capa fina aparte (`rlt_raylib.h`) |

**Descartado** (y por qué): visor remoto por red de Remotery/Tracy (fuera de
alcance de v1, requiere hebras y sockets), flame graphs y callstacks (el
coste de capturarlos rompe la restricción de 0.05 ms), perfiles por hilo
(los juegos objetivo son single-thread raylib; se deja el campo `thread` en
la API del futuro), GPU capture (el módulo vive fuera del render por diseño).

**Integración vs. construir**: no se integra ninguna librería externa
(Remotery y Tracy son demasiado para la restricción y traen visores/red que
no queremos); se adopta su DISEÑO (zonas, anillos, compile-out, frame mark),
que es conocimiento universal, y se construye la capa fina: reloj inyectable
(para el oráculo), presupuestos y captura determinista (nada de esto existe
llave en mano en un solo C sin dependencias).

## 5. Parametrización (nada de todo-o-nada)

- **On/off de build**: `RLT_DISABLED` compila el módulo a nada (lección Tracy).
- **Escalones de calidad del overlay** (capa raylib): 0 apagado, 1 línea de
  frame (FPS/ms/global), 2 + canales con barras de presupuesto, 3 + historia
  (sparklines). Conmutable en vivo.
- **Presupuestos**: global del frame y por canal (ms); escalables en vivo.
- **Captura**: apagada / por-frame (una fila por canal y frame) / resumen al
  cerrar; suma de verificación FNV-1a por frame para oráculos sin archivos.
- **Historia**: muestras en anillo, `RLT_HISTORY` (128) fijo de fábrica.

## 6. Límites honestos (lo que NO hace)

- Sin visor remoto ni red; la lectura es local (overlay o captura).
- Single-thread: un solo conjunto de canales, sin perfiles por hilo.
- No mide GPU: el que quiera medir GPU pone un gauge con su propio dato.
- La captura determinista mide lo que el reloj inyectado dice: sirve para
  oráculos y reproducibilidad, no para tiempos reales de máquina.
- Sin jerarquía materializada: la anidación de scopes es implícita (orden de
  pila); v1 no dibuja flame graph.
