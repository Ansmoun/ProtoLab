# MOTOR — gjob: cómo programan los motores, y qué fusionamos

## Los dos mundos

**Era clásica (single-hilo con presupuesto).** El frame es una lista fija
de fases ejecutadas en orden declarado: update, IA, física, render. El
"presupuesto" se gestiona a mano recortando trabajo (menos enemigos que
piensen este frame, LOD, escaleras de calidad). Determinista por
construcción: el orden de ejecución es el orden del código. El coste:
todo en un hilo — la época entera vivió así y funcionó.

**Moderno (job systems).** Unity Job System (trabajos con dependencias,
reducción por cola segura), task graph de Unreal (grafo de tareas con
prerequisitos), enkiTS/Bevy (schedulers con jobs y dependencias
explícitas). El paralelismo rompe el determinismo si el orden de
combinación es libre: en los tres, el RESULTADO de una reducción
depende del orden en que se aplican los parciales. Godot lo resuelve
para la era (WorkerThreadPool con grupos y espera por grupo).

## Qué fusionamos (y qué dejamos fuera)

1. **Orden de ejecución FIJO = orden de declaración con dependencias
   resueltas topológicamente** (era clásica): el scheduler nunca
   reordena. En v1 single-hilo esto es literal; cuando exista capa de
   hilos, el orden de EJECUCIÓN podrá variar, pero el de OBSERVACIÓN
   (resultado visible) no: los resultados se aplican en orden fijo.
2. **Dependencias por índice, padres antes que hijos** (task graph de
   Unreal, simplificado): un trabajo declara su prerequisito; los ciclos
   son imposibles por construcción (igual que ganchos: declarar antes).
3. **Presupuesto por frame en unidades de coste declaradas por el propio
   trabajo** (era clásica, hecha dato): cada trabajo declara un coste
   entero; el frame ejecuta en orden hasta agotar el presupuesto; los
   trabajos que no caben quedan PENDIENTES (no se descartan) y un
   contador de salto registra cada aplazamiento — el juego puede reaccionar
   (escalera de calidad) sin recorrer nada: O(trabajos activos).
4. **Reducción con orden de reducción FIJO** (Unity, corregido): el
   patrón reduce por índice de trabajo en orden de declaración, NUNCA en
   orden de terminación — mismo resultado que en single-hilo, que es el
   contrato no negociable de la casa.
5. **Estadísticas contables para telemetry** (contrato S4): ejecutados,
   pendientes, saltados, unidades de coste gastadas por frame — todo
   consultable O(1), sin muestreo.
6. **Fuera de alcance consciente (v1)**: hilos reales (la capa vendrá
   encima de este núcleo, que ya fija el orden de observación),
   robo de trabajo (work stealing), afinidad, jobs por fibers —
   el presupuesto de la casa se defiende con recorte, no con hilos.

## Hallazgos de implementación

1. **El cero del memset es una trampa de contrato**: un `GJJob` a cero
   con `prereq = 0` colisionaba con el id 0 del primer trabajo. Solución:
   prereq en base 1 (0 = sin prereq) — el inicializado idiomático
   `{0}` significa "sin dependencias", nunca "depende del trabajo 0".
2. **El parcial de reducción es POR TRABAJO**: un static compartido en
   el work hacía que todos los parciales apuntaran al mismo entero y la
   reducción acumulara el último. El contrato lo exige: cada trabajo
   produce SU parcial.
3. **Init silencioso**: re-iniciar sin Shutdown devolvía -1 y el que no
   miraba el retorno heredaba el setup anterior (la demo lo sufrió en la
   fase gemela). Los idempotentes implícitos son una fuente de falsas
   divergencias: Init falla y hay que mirarlo.
4. **El coste real con 256 trabajos es 0.0007 ms/frame**: el scheduler
   es O(n) de índices sin ningún trabajo de búsqueda; el presupuesto es
   una resta. Todo el margen se lo lleva el trabajo del juego.

## Coste declarado

Scheduler: O(trabajos activos) por frame, cero malloc tras Init,
cero reloj del sistema (el coste en tiempo lo mide telemetry por su
cuenta; aquí el coste es la unidad declarada por el trabajo).
Contrato: planificar y ejecutar un frame de 256 trabajos ≤ 0.05 ms.
