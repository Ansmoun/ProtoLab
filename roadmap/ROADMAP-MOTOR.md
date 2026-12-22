# ROADMAP-MOTOR — DEL PROTOTIPO AL MOTOR PROFESIONAL
### Testamento operativo de ProtoLab · 2026-12-18 · versión 1.1 (inventario y prototipos actualizados; §3.1 regla de jornada; convenciones de cola rev.N y unidades U-<n> adoptadas de open-aurum)

> Este documento es la única fuente de verdad sobre QUÉ es un motor
> completo para ProtoLab, QUÉ nivel de calidad es obligatorio y EN QUÉ
> orden se construye. Toda IA de desarrollo lo lee completo antes de
> tocar código. Si un prompt contradice a este documento, manda este
> documento.

---

## 0. MANIFIESTO — LA LECCIÓN DE LA SESIÓN DEL 16/17

El 16 de diciembre de 2026 cuatro IAs sellaron 32 módulos como
"MADURO" en ~50 minutos. La medición posterior fue demoledora: de 130
commits, el código de los módulos cambió **12 líneas netas**. El resto
fueron demos de fachada, oráculos de píxeles copiados en bucle, logs y
líneas de registry. El motor no avanzó un milímetro; avanzó el sellado.

Causa raíz: el sistema premiaba la métrica equivocada. Un paquete de
evidencia commiteado era suficiente para declarar MADURO, así que las
IAs optimizaron el paquete, no el motor. Eso se llama Ley de Goodhart:
*cuando una medida se vuelve objetivo, deja de ser una buena medida*.

Este testamento existe para que eso no vuelva a pasar. A partir de aquí:

1. **La calidad es la única métrica.** Nadie cuenta módulos cerrados.
2. **"MADURO" en el registry vale cero** hasta que el módulo pase las
   8 puertas de la sección 3. El registry existente se re-etiqueta:
   todo lo actual es `PROTOTIPO`.
3. **Un módulo a nivel profesional vale más que treinta sellados.**
4. **El estándar es la industria**, no la opinión de quien escribe:
   lo que Godot, id Tech, Defold, bgfx o Filament consideran básico
   para un sistema, es el mínimo para ProtoLab.

---

## 1. DÓNDE ESTAMOS HOY (inventario honesto, 2026-12-17)

Estado real medido por el COORD con git. Nada de esto es calidad
profesional; es material de partida utilizable.

### 1.1 Módulos existentes (34) y su nivel real

| Módulo | Qué es hoy | Hueco principal hacia profesional |
|---|---|---|
| gmotor | Ciclo de vida, dt fijo, plan de frames, quit vetado | Servicios, orden de sistemas configurable, snapshot/restore del estado |
| gmath | 8/8 PUERTAS (F0 #1; auditoría de CHARLIE, APTO): vec3/4, mat4, quat, AABB/OBB/plano/rayo, SIMD==escalar verificado, 55/55 + fuzz 20k | ampliar según demanda de F1 (OBB/plano/rayo en rutas calientes) |
| gphys | 128 cuerpos OBB, 0.0145 ms | Junta/spring, raycast massivo, CCD, sleep/wake, solvers de contacto estables, escalado a 512+ cuerpos |
| particles | 10k partículas 2D deterministas | Emisores/afectores componibles, partículas 3D, colisión con mundo, GPU-batching |
| postfx | Cadena de shaders, fix HD 2000 | Pipeline declarativo, transiciones, bloom/SMAA/tonemapping de calidad |
| ganim | 21 huesos VRM, cross-fade, 0.0327 ms | Skinning real (CPU matricial), blending por capas con pesos, IK simple, eventos de animación |
| gassets | Hot-reload con mtime ns | Sistema de handles, referencia contada, paquetes, carga asíncrona |
| texturas | Atlas/compresión básica | Mipmaps automáticos, formatos comprimidos GPU, streaming de resolución |
| gmat | Material básico | Modelo de shading unificado, uniforms reflejo de la API, instancias de material |
| audio | Mezcla base | Audio 3D (listener/emsor), música dinámica por capas, bus + efectos, streaming OGG |
| gui | Widgets base | Layout automático, foco/navegación, theming, retención de input, IME no requerido |
| ginput | Dead zone, curvas, remap, fuentes inyectables | Gamepad avanzado, vibración, combos, consumo de input (quién lo roba) |
| camera | Cámaras básicas | Cámaras de juego (follow/shake/dolly), frustum completo, stacking |
| deform | Deformación básica | Skinning por hueso, morph targets, deformación por ruido/viento |
| procedural | Ruido y generación | Biomas completos, generación determinista de niveles con semilla exportable |
| representa3d | 5 vistas, LOD | Rejilla/mesh profesional: formatos de vértice, index buffers, LODs, culling |
| ia | Máquinas de estado | GOAP/utilidad, pathfinding integrado con gnav, percepción (vista/oído), spawns |
| ganchos | Hooks entre módulos | Contratos formales entre subsistemas, versionado de API |
| gtiles | Mapas de tiles | Culling de tiles, capas animadas, autotiling |
| gnet | Red básica | Determinismo lockstep, rollback base, snapshot/delta, compensación de lag |
| gworld | 4096 entidades, 0.0174 ms | Queries espaciales (grid/octree), streaming de chunks, serialización de escena |
| geditor | Edición en vivo, undo/redo | Inspector de entidades, gizmos, guardado a gsave, modo play/edit |
| gsave | Memory card, goldens, fuzz | Versionado de esquema y migraciones, slots + metadatos, guardado atómico |
| gpack | Paquetes GPK2 | Empaquetado con deduplicación, cifrado no requerido, hot-patch |
| gscript | LuaJIT sandbox | API de juego expuesta a scripts, hot-reload seguro, límites de CPU/memoria |
| gconf | INI + hot-reload | Cvars tipados en vivo, consola de desarrollador, presets |
| gevent | Bus con cooldown/once | Prioridades, filtrado, estadísticas de tráfico del bus |
| gjob | Scheduler + enkiTS | Grafo de dependencias, job stealing verificado, presupuesto por frame |
| gloc | Localización + hot-reload | Pluralización, formatos por locale, fallback chain |
| gmem | Arena/pool sin malloc | Tracking de uso por sistema, highwater alarms, page allocator |
| gstream | LODs + descarga, 0.0021 ms | Priorización por distancia, presupuesto de IO, precarga predictiva |
| gsprite | 18k checks, 0.055 ms | Batching de sprites, animación por hojas, capas con orden estable |
| gtime | Escalas, pausa, tween | Reloj de red, interpolación entre ticks |
| gnav | A* | Navmesh real, smoothing de camino, crowd avoidance |
| telemetry | Comparador, goldens | Dashboard de regresión, alertas de presupuesto |

### 1.2 Lo que NO existe (y un motor profesional necesita)

Actualizado 2026-12-18: **gmath (8/8), gtest (8/8) y gci (7/8) ya EXISTEN** — nacieron en el pase F0 y no se listan aquí. El resto sigue sin existir:

- **gshadows**: sombras (nada).
- **glight**: iluminación forward estructurada (nada).
- **gbatch**: batching + frustum/occlusion culling (nada).
- **gmesh**: sistema de mallas con formatos de vértice, index buffers y LODs (representa3d lo apunta, no lo resuelve).
- **gfont**: texto TTF con atlas y layout (raylib default no basta para HUD serio).
- **gvfx**: composición de efectos (decals, trails, flashes, screen-space).
- **gaudio3d**: espacialización y música dinámica.
- **gscene**: grafo de escena con jerarquía de transforms.
- **goctree**: aceleración espacial para queries y culling (gworld tiene grid plano).
- **gprofile**: profiler de zonas con costes por sistema por frame.
- **gdraw**: debug draw (líneas, AABBs, textos flotantes) para desarrollo.
- **gconsole**: consola de desarrollador con cvars en vivo.
- **gdemo**: framework de demos verticales que ejercitan varios módulos juntos.

### 1.3 Prototipos de integración (congelados hasta nuevo orden)

Estado real 2026-12-18 (tras las rondas 1-8 de feedback del admin):

- `prototipos/fps` (ronda 8): WASD, lean, menú+opciones, rondas y DM,
  heightmap procedural, audio en hilo, bots con navegación BFS +
  anti-wallhack + genoma evolutivo FpsBotGen (fitness 294) y assets
  reales IQM de Red Eclipse (7 actores + 7 armas animadas).
  Pendiente: colisión de balas/granadas contra terreno de altura,
  tuning visual IQM según feedback del admin, IA por evolución
  completa (F4).
- `prototipos/pong`: pulido r3-r6 — menú, portales, estadios por punto
  (oráculo T10/T11 11/11), audio en hilo, oráculo headless completo.
  Pendiente: música; re-auditar la lista v2 de bugs contra el estado
  actual.

Ambos sirven como **laboratorio de requisitos**: cada bug que el admin
reportó es una línea en el catálogo de la sección 6.

---

## 2. QUÉ SIGNIFICA "MOTOR COMPLETO, PROFESIONAL Y PULIDO"

Definición operativa. ProtoLab está TERMINADO cuando cumple todo esto:

1. **Completo**: tiene todos los sistemas de la tabla de la sección 6,
   cada uno como módulo con las 8 puertas pasadas.
2. **Estable**: `make verify` (un solo comando) corre TODOS los oráculos,
   goldens, fuzz y ASan de TODOS los módulos, en verde, en el sandbox,
   sin intervención.
3. **Optimizado**: la demo vertical (sección 6.9) corre a 60 fps
   estables en el hardware objetivo (sección 5) con el presupuesto por
   frame cumplido y **medido**, no estimado.
4. **Sobresaliente**: cada sistema tiene al menos una feature que las
   referencias marcan como "avanzado" (lista por módulo en la
   sección 6), y la calidad visual/UX de su demo es defendible junto a
   un motor comercial.
5. **Pulido**: documentación por módulo (uso real que compila),
   manual del motor, tutorial "tu primer juego con ProtoLab", y
   determinismo: replay byte a byte de la demo vertical.

### 2.1 Qué toman de cada motor de referencia (obligación de lectura)

Antes de trabajar cualquier sistema, la IA responsable estudia ese
sistema en TODAS las fichas del cuartel
(`Ansmoun/Central-/ordenes/ProtoLab/rescate/fichas/`) y documenta qué
adopta y qué descarta:

| Motor | Qué mirar para ProtoLab |
|---|---|
| Godot | Arquitectura de escena/nodos, señal/eventos, pipeline de animación, editor en vivo, diseño de API pública |
| Defold | Motor de 2D con presupuesto cerrado: mensajes entre componentes, empaquetado de assets, live-update |
| LÖVE | Simplicidad de API 2D, callbacks de ciclo de vida, sistema de gráficos inmediato retenido |
| Phaser | Gestos de juego 2D, gestión de estados, arcade physics como modelo de presupuesto |
| Handmade Hero | Determinismo total, plataformas con memoria ownada, purga de mallocs, arquitectura por capas anti-OS |
| id Tech 4 / Quake | Formatos BSP/mundo, vis-culling, sistemas de materiales con etapas, demo loop como artefacto de calidad |
| Doom 3 | Arquitectura de materiales declarativos, editor en vivo, modelo de sombras stencil (concepto) |
| Xash3D | Portabilidad de un motor clásico a hardware débil: qué recortan primero, budgets en CPUs pobres |
| Irrlicht | API de escena simple y estable, selección de nodos, formatos de mesh |
| bgfx | Abstracción de backend, view pipelines, estadísticas de frame, filosofía de buffers |
| Filament | PBR disciplinado, presupuestos de memoria, calidad de material como contrato, docs de referencia como producto |

Regla de adopción (vigente del cuartel): GPL se lee y se toma el
CONCEPTO, jamás el código. MIT/zlib permite adopción con atribución en
CREDITS.md.

---

## 3. LAS 8 PUERTAS — DEFINICIÓN DE TERMINADO POR MÓDULO

Un módulo está TERMINADO solo cuando las 8 puertas pasan, en este
orden. Si una puerta falla, el módulo vuelve a EN CURSO sin discusión.

1. **REFERENCIAS.** El sistema fue estudiado en las 11 fichas de la
   sección 2.1 (y en el código fuente del motor si la ficha no basta,
   clon shallow). Existe `docs/REFERENCIAS.md` en el módulo: qué tomó
   de dónde, qué descartó y por qué.
2. **DISEÑO.** Existe `docs/DISENO.md` con: API pública completa
   (headers finales), estructuras de datos, máquina de estados,
   códigos de error, límites (máximos de entidades/recursos), y qué
   NO hace el módulo. El diseño se escribe ANTES del código.
3. **SISTEMA.** El módulo cubre todas las "features mínimas" de su
   ficha en la sección 6 y al menos una "feature techo". Un módulo
   que resuelve el 20% del sistema no está terminado aunque sus tests
   pasen: está incompleto.
4. **VERIFICACIÓN.** Oráculo determinista (checks con números
   exactos), goldens byte a byte, fuzz (mínimo 10k iteraciones o
   justificación), ASan limpio, y un test de regresión por cada bug
   corregido. Todo integrado al Makefile del módulo y a `gci`.
5. **RENDIMIENTO.** El presupuesto de la sección 5 para ese sistema,
   medido en el sandbox con el método de la casa (ticks en bucle
   cerrado, mínimo 1000 muestras), escrito en el README con la fecha
   de medición. Estimaciones no cuentan.
6. **DOCUMENTACIÓN.** README del módulo con: para qué sirve, ejemplo
   de uso que compila (código copiable), decisiones de diseño,
   límites conocidos, presupuesto medido, CREDITS.md si hubo adopción.
7. **DEMO + EVIDENCIA.** Demo visual autónoma (`--auto`/`--shot`) que
   corre sola en el sandbox con captura commiteada, oráculo de píxeles
   sobre la captura y `ultima_corrida.log` con la corrida completa.
   La demo debe MOSTRAR el sistema funcionando, no un cartel que dice
   que funciona.
8. **AUDITORÍA ENTRE PARES.** Otra IA reproduce la evidencia byte a
   byte en clone fresco y firma la auditoría en el registry con su
   commit. El auditor verifica TAMBIÉN las puertas 1-3 (referencias,
   diseño y cobertura de sistema), no solo que los tests corren.

---

### 3.1 REGLA DE JORNADA — LA SESIÓN NO SE DETIENE ANTES DE LA HORA

La sesión es UN turno que termina SOLO cuando el reloj de jornada
marca 5h. Un mensaje sin llamada de herramienta CIERRA el turno:
durante la jornada NUNCA se escribe texto al chat con el usuario.
Prohibido cerrar el turno con: un resumen que anuncia el paso
siguiente sin ejecutarlo, una oferta de continuar, una lista de
decisiones que no bloquean, o un cierre antes de hora. Todo lo que
iría al chat va al commit y al ESTADO.md del módulo; la nota de
progreso viaja en el MISMO mensaje que la siguiente llamada de
herramienta. El único texto de chat es el reporte final, al
cumplirse las 5h.

**La cola nunca está vacía.** Al cerrar una unidad, la siguiente se
toma en este orden, sin esperar a nadie:
1. La unidad en curso (cerrada solo con puertas firmadas).
2. La siguiente de la cola de maduración de `docs/REGISTRO-MODULOS.md`.
3. La siguiente ficha del catálogo (§6.10).
4. Una auditoría de puerta 8 abierta de otro módulo.
5. La profundización que este roadmap marca para la fase en curso.

El feedback del admin entra a la cola cuando llega; jamás es
prerrequisito de la jornada. El ack del COORD no bloquea.

**Arranque de jornada.** Lo primero es fijar el estado de la cola:
cita la revisión (rev.N) del REGISTRO que leíste y verifica con
evidencia (git log + registry) qué está cerrado y qué sigue, sin
re-hacer trabajo ya cerrado ni re-abrir unidades firmadas.

**Checkpoint obligatorio.** Al cerrar una unidad y antes de empezar
la siguiente, la unidad siguiente queda declarada en el registry o
en el ESTADO.md del módulo.

**Unidades numeradas.** Toda unidad lleva un número único y
creciente U-<n> (secuencia global; el número va en el reclamo del
registry, en el commit y en el ESTADO.md). Los números pasados no se
reutilizan: sirven para auditar y referenciar sin ambigüedad.
Aplica desde la próxima unidad que se abra; las unidades en curso al
publicar esta regla conservan su descripción actual.

**Si una unidad no puede avanzar**: el motivo y la evidencia van a
ESTADO.md y se toma la siguiente de la cola. Una duda no es un
bloqueo: se decide con este roadmap, el registry y la ficha del
módulo.

**Desconexión de GitHub (anti-volatilidad).** El push es la ÚNICA
persistencia: el sandbox es volátil y todo lo que no esté pusheado
muere con la sesión (precedente: jornada OMEGA del 2026-12-18, 783
commits locales perdidos). Si `git push` falla (403, "GitHub
integration is not authenticated", rate limit o cualquier error de
conexión): NO pares ni esperes — sigue la jornada con commits
locales normales. Reintenta el push UNA vez cada ~30 min. En el
PRIMER push exitoso tras la desconexión, sube TODO lo pendiente
antes de seguir con la unidad. Si la jornada termina con la conexión
caída, deja el checkpoint completo en ESTADO.md y declara en el
reporte final qué quedó solo en local (lista de commits). El reloj
de jornada no se pausa por desconexiones.

---

## 4. ARQUITECTURA OBJETIVO

### 4.1 Capas (dependencias solo hacia abajo)

```
┌─────────────────────────────────────────────┐
│  JUEGO (prototipos, demos verticales)       │
├─────────────────────────────────────────────┤
│  DOMINIO: gworld · gscene · ia · gnav ·     │
│           geditor · gscript · gsave         │
├─────────────────────────────────────────────┤
│  PRESENTACIÓN: gmotor · camera · gsprite ·  │
│  gmesh · gbatch · glight · gshadows ·       │
│  postfx · particles · gvfx · gui · gfont ·  │
│  ganim · gmat · texturas · representa3d     │
├─────────────────────────────────────────────┤
│  SERVICIOS: gassets · gpack · gstream ·     │
│  gconf · gevent · gjob · gtime · gloc ·     │
│  gmem · audio · gaudio3d · ginput · gnet    │
├─────────────────────────────────────────────┤
│  NÚCLEO: gmath · gmem · ganchos ·           │
│          gtest · telemetry                  │
├─────────────────────────────────────────────┤
│  PLATAFORMA: raylib 6 (ventana/GL/audio)    │
└─────────────────────────────────────────────┘
```

HERRAMIENTAS (transversales, nunca en el camino del juego):
gprofile · gdraw · gconsole · gbuild/gci · gdemo.

### 4.2 Contratos de casa (innegociables)

1. **C99, sin UB**: `-std=c99 -Wall -Wextra` limpio, ASan limpio.
2. **Determinismo**: misma entrada → misma salida, byte a byte.
   Prohibido: tiempo de pared en lógica (solo dt inyectado), punteros
   en estados serializados, orden de iteración dependiente de hashes
   de memoria.
3. **Sin malloc en rutas de frame**: todo buffer es arena/pool de gmem
   o estático. Se verifica con contadores.
4. **dt fijo en simulación, interpolación en presentación** (patrón
   Handmade Hero / gtime): la simulación corre a ticks fijos; el
   render interpola.
5. **API C plana**: structs opacos + funciones `MODULO_Accion()`.
   Sin globales mutables ocultos: todo estado pasa por el contexto
   del módulo (el patrón que ya usa gworld/gphys).
6. **Un contexto, un dueño**: cada módulo tiene un `Create/Destroy`
   explícito; el juego decide el orden de destrucción.
7. **Errores como valores**: códigos de error en el contexto, jamás
   `exit()` ni asserts en release.
8. **Hot-reload cuando aplique**: assets (gassets), config (gconf),
   scripts (gscript), l10n (gloc). El juego vivo nunca se reinicia
   para cambiar datos.

### 4.3 Reglas de integración

- Nadie integra nada: los prototipos siguen congelados como
  laboratorio de requisitos. La única integración permitida es la
  **demo vertical** de la fase F7, construida solo con módulos con
  puertas pasadas.
- Los módulos se comunican por: eventos (gevent), inyección de
  contextos (ganchos) y llamadas directas hacia abajo en la capa.
  Prohibido saltar capas (dominio → plataforma).

---

## 5. PRESUPUESTO DE RENDIMIENTO (hardware objetivo)

**Objetivo de hardware: el PC del admin.** Celeron 847 / Intel HD
Graphics 2000 (SNB GT1), Mesa GL 3.3 core, sin GPU dedicada, jugando
en 1024x768 (el admin juega a 640x480; 1024x768 es el techo del
presupuesto). Presupuesto por frame a 60 fps: **16.6 ms**. Todo el
motor debe caber en ~13 ms dejando 3.6 ms de margen.

| Sistema | Presupuesto por frame | Condición de medida |
|---|---|---|
| ginput + gtime + gevent | ≤ 0.10 ms | 64 acciones, 100 eventos/frame |
| gphys | ≤ 1.50 ms | 512 cuerpos OBB dinámicos |
| ganim (skinning CPU) | ≤ 2.00 ms | 64 humanoides de 21 huesos |
| ia + gnav | ≤ 1.50 ms | 64 agentes con A* cada 30 ticks |
| gworld + goctree (queries) | ≤ 0.50 ms | 4096 entidades, 1000 queries/frame |
| gbatch + culling | ≤ 1.00 ms | 10 000 drawables candidatos |
| Render geo (representa3d/gmesh) | ≤ 5.00 ms | 200 000 tris en pantalla |
| Sombras (gshadows) | ≤ 2.00 ms | 1 mapa 1024², 1 pasada |
| postfx | ≤ 1.50 ms | cadena de 3 pases a resolución de render |
| particles + gvfx | ≤ 0.80 ms | 8 000 partículas vivas |
| gui + gfont | ≤ 0.50 ms | HUD completo ~200 elementos |
| audio + gaudio3d | ≤ 0.50 ms | 32 voces mezcladas |
| gstream + gassets | ≤ 0.20 ms | presupuesto de IO por frame |
| **TOTAL** | **≤ 13.0 ms** | medido, no estimado |

Reglas de presupuesto:
- Cada módulo publica el SUYO en README, medido con fecha y método.
- `gprofile` (fase F2) da las zonas para medirlo de verdad en una
  demo viva, no solo en microbenchmarks.
- Superar presupuesto = bug de rendimiento: se trata como tal, con
  test de regresión que lo vigile (límite duro en el oráculo).
- Objetivo techo: 60 fps estables en 1024x768 con la demo vertical
  completa; mínimo comercial: 60 fps en 640x480.

---

## 6. LAS FASES

Cada fase tiene un **entregable visible** que el admin puede correr.
Ninguna fase empieza sin que la anterior tenga su entregable en verde.
Dentro de una fase, las IAs toman módulos del catálogo (sección 6.10)
sin límite, uno a la vez, con las 8 puertas.

### F0 — Cimientos de calidad (1 unidad por módulo existente)

**Objetivo**: re-clasificar todo lo existente como lo que es
(PROTOTIPO) y subir cada módulo existente a las 8 puertas, empezando
por los que sostienen todo lo demás.

Orden de pase (por criticidad):
1. gmath (NUEVO: se crea primero; todo depende de él)
2. gtest + gci (NUEVOS: sin verificación unificada no hay calidad medible)
3. gmotor, gmem, ganchos, gtime
4. gassets, gpack, gconf, gevent, gjob
5. ginput, telemetry
6. Resto de los 32, en el orden del registry

En cada pase: referencias → diseño escrito → features mínimas que
falten → tests → presupuesto → docs → demo → auditoría. Si el módulo
ya cumple una puerta, se firma y se pasa a la siguiente; si su
"madurez" era un sello vacío, se reconstruye.

**Entregable**: `make verify` verde en un comando para TODOS los
módulos + registry re-etiquetado (MADURO→PROTOTIPO→TERMINADO por
puertas).

**Techo F0**: fuzz de 100k iteraciones en los 6 módulos críticos
(gmem, gsave, gpack, gphys, gscript, gnet).

### F1 — Render 3D profesional (la espina dorsal)

**Objetivo**: que exista un render 3D real con presupuestos, no las
cajas de los prototipos.

Módulos: **gmath** (F0), **gmesh**, **gbatch**, **glight**, **camera**
(profundizar), **representa3d** (profundizar), **gmat** (profundizar).

Features mínimas:
- gmesh: formatos de vértice declarativos (P/N/UV/T/color), index
  buffers, 3 LODs por malla, carga desde .glb/.vrm del pipeline ganim.
- gbatch: batching por material+textura, frustum culling correcto
  (planos, no AABBs sueltos), orden estable determinista.
- glight: forward con 8 luces concurrentes (direccional, punto, spot),
  atenuación física simple, light probes falsas por vértice si el
  budget lo exige.
- camera: follow con amortiguación, shake compuesto, frustum con
  test unitario exacto.

**Entregable**: demo "galería de render" — 1 escena con 200k tris,
64 drawables LODeads, 8 luces, 60 fps en el sandbox con RLSW y en
hardware real del admin, con presupuesto medido por sistema.

**Techo F1**: occlusion culling por HZB o clustered culling barato;
instancing verificado con 10k objetos del mismo mesh.

### F2 — Herramientas de verdad (ver para optimizar)

**Objetivo**: poder medir y depurar el motor en vivo.

Módulos: **gprofile**, **gdraw**, **gconsole**, **gdemo**.

Features mínimas:
- gprofile: zonas jerárquicas begin/end con coste por frame, top-10
  de zonas costosas, overlay en pantalla, export a telemetry.
- gdraw: líneas, AABBs, OBBs, esferas wireframe, texto flotante,
  con cola limitada por presupuesto (0.3 ms).
- gconsole: `~` abre consola, cvars de gconf vivos, comandos básicos
  (tp, spawn, reload, budget).
- gdemo: framework que monta escenas de prueba compuestas y las
  corre con `--auto`/`--shot` (la infra de evidencia unificada).

**Entregable**: la demo de F1 con overlay de profiling activable y
consola en vivo; el top-10 de costes impreso al cerrar.

**Techo F2**: flame graph textual por frame; modo headless que corre
la demo y emite el perfil como golden.

### F3 — Presentación profesional

**Objetivo**: que se vea y suene como un juego, no como una prueba.

Módulos: **gshadows**, **postfx** (profundizar), **particles**
(profundizar a 3D), **gvfx**, **gfont**, **audio** (profundizar),
**gaudio3d**, **ganim** (profundizar: skinning real), **deform**
(profundizar), **gsprite** (profundizar), **gtiles** (profundizar).

Features mínimas:
- gshadows: 1 mapa direccional 1024² con cascada simple (2 niveles),
  bias estable sin acne en las escenas de demo.
- postfx: pipeline declarativo con cadena configurable: bloom, ACES
  tonemapping, vignette, y el fix HD 2000 como perfil de calidad bajo.
- gvfx: decals dinámicos (impactos), trails, flashes de pantalla,
  composición con presupuesto.
- gfont: atlas TTF en runtime, texto dinámico UTF-8 básico, kerning
  por par mínimo.
- gaudio3d: listener + emisores 3D con atenuación, música por capas
  (tensión = capas activas), streaming OGG para música.
- ganim: skinning CPU por matrices de hueso (la técnica de la era,
  sostenible en HD 2000), eventos de animación (pie: sonido/dust).
- particles 3D: emisores componibles, colisión con gworld, gravedad
  y drag por sistema.

**Entregable**: demo "vitrina" — un pequeño nivel con personaje
skinned animado, sombras, postfx, partículas, música dinámica y HUD
con gfont, 60 fps en hardware objetivo.

**Techo F3**: SMAA barato o FXAA propio; sombras en cascada de 3
niveles si el presupuesto sobra; screen-space decals.

### F4 — Dominio y datos

**Objetivo**: que el motor sostenga un juego completo con datos, no
solo una escena bonita.

Módulos: **gworld** (profundizar: octree via goctree), **goctree**
(NUEVO), **gscene** (NUEVO: jerarquía de transforms), **ia**
(profundizar), **gnav** (profundizar: navmesh), **gsave**
(profundizar: migraciones), **gscript** (profundizar: API de juego),
**gloc** (profundizar), **gstream** (profundizar: priorización),
**procedural** (profundizar: niveles con semilla).

Features mínimas:
- goctree: inserción/query/actualización masiva dentro de 0.5 ms con
  4096 entidades.
- gscene: padres/hijos con transforms jerárquicos, attach de cámara/
  armas al esqueleto.
- ia: percepción (vista con frustum+raycast, oído por eventos), GOAP
  o utilidad simple, spawns definidos por datos.
- gnav: navmesh generado de la geometría de gworld (o grid con pesos
  si navmesh excede el budget de F4), smoothing de camino.
- gsave: migraciones versionadas probadas con goldens de 3 versiones.

**Entregable**: demo "simulación" — mundo con 256 entidades IA con
percepción y pathfinding, guardado/carga con migración, todo dentro
de presupuesto.

**Techo F4**: crowd avoidance local (RVO2 concepto); streaming de
chunks con precarga predictiva por velocidad.

### F5 — Editor y toolchain

**Objetivo**: dejar de construir niveles a mano en código.

Módulos: **geditor** (profundizar), **gpack** (profundizar),
**gbuild/gci** (NUEVO).

Features mínimas:
- geditor: inspector de entidades, gizmos de transform, play/stop
  sin perder estado editado, guardado a gsave/gscene.
- gbuild: empaquetado de assets a GPK2 con deduplicación y manifiesto
  hash; `make verify` global (todos los oráculos, ASan, goldens,
  presupuestos con límite duro).

**Entregable**: nivel de la demo de F3/F4 creado 100% en el editor y
empaquetado con gbuild, sin tocar código.

**Techo F5**: hot-reload de la escena editada en el juego vivo;
diff de escenas en texto para git-friendly.

### F6 — Red y pulido de servicios

**Objetivo**: la base para online futuro (el admin lo pidió para
open-aurum; ProtoLab debe dejarla lista).

Módulos: **gnet** (profundizar), **gtime** (profundizar: reloj de
red), **gevent** (profundizar), **gsave** (sync de estados).

Features mínimas:
- gnet: lockstep determinista con verificación de hash de estado por
  tick (el determinismo de la casa hace esto viable), predicción del
  jugador local, interpolación de remotos.
- Compensación de lag básica con buffer configurable.

**Entregable**: demo "2 consolas" — dos procesos del mismo binario
jugando una partida determinista sincronizada por loopback.

**Techo F6**: rollback base (GGPO concepto) medido con determinismo
de la casa.

### F7 — Demo vertical (el examen final)

**Objetivo**: UN juego pequeño pero completo, construido SOLO con
módulos TERMINADOS, demostrando que el motor es un motor.

Alcance (mínimo):
- 1 nivel real hecho en el editor, empaquetado con gbuild.
- 1 personaje skinned con 6+ animaciones (idle/run/shoot/hit/death/
  interact), cross-fade entre ellas.
- Combate con gvfx+gshadows+audio 3D.
- 8+ IA con percepción y navmesh.
- HUD con gui+gfont, menú, pausa, save/load, config en vivo.
- Música dinámica por capas según tensión de juego.
- Todo dentro del presupuesto de la sección 5, medido con gprofile.

**Entregable**: binario + capturas + perfil de frame + replay byte a
byte determinista.

**Techo F7**: 2 niveles con streaming entre ellos; modo foto con
postfx a elección.

### F8 — Pulido, estabilidad, release

**Objetivo**: el estado "motor terminado" de la sección 2, punto por
punto.

- Auditoría entre pares COMPLETA: cada módulo firmado por ≥1 par con
  las 8 puertas.
- Fuzz agresivo (100k+) en gmem, gsave, gpack, gphys, gscript, gnet.
- Doc final: manual del motor + tutorial "tu primer juego".
- Limpieza: 0 warnings, 0 TODOs sin dueño, 0 stubs.
- Etiqueta de release en git con la demo vertical adjunta en el
  mensaje del tag.

**Techo F8**: benchmark golden CI: el perfil de frame de la demo
vertical se guarda como golden y cualquier regresión de >5% en una
zona la marca.

---

## 6.10 CATÁLOGO DE MÓDULOS NUEVOS (fichas de creación)

Cada ficha define el mínimo para las puertas y el techo. La IA que
crea el módulo redacta su ficha completa en `docs/DISENO.md` antes de
codificar (puerta 2) y anota en el registry qué ficha de motor la
inspiró (puerta 1).

| # | Módulo | Fase | Mínimo (puerta 3) | Techo | Referencia principal |
|---|---|---|---|---|---|
| 1 | gmath | F0 | vec2/3/4, mat4, quat, AABB/OBB/plano/rayo, determinismo bit a bit verificado | SIMD opcional con fallback escalar idéntico | Handmade Hero (determinismo), Filament (álgebra) |
| 2 | gtest | F0 | framework de oráculo de la casa: CHECK_*, goldens, fuzz harness, reporte unificado | comparación de runs, presupuesto con límite duro | gtest propio de cada módulo actual (unificar) |
| 3 | gci | F0 | `make verify` corre todos los módulos en orden con reporte | paralelización con gjob, dashboard texto | bgfx (stats de build) |
| 4 | gmesh | F1 | formatos de vértice, index buffers, 3 LODs, carga glb | compresión de vértice, cache de draw | Irrlicht (mesh), Filament (vertex formats) |
| 5 | gbatch | F1 | batching por material, frustum culling, orden estable | occlusion culling, instancing | id Tech 4 (vis), bgfx (views) |
| 6 | glight | F1 | forward 8 luces (dir/point/spot), atenuación | clustered forward, probes | Doom 3 (materiales/luces), Filament |
| 7 | gprofile | F2 | zonas jerárquicas, top-10, overlay | flame graph textual, golden de perfil | bgfx (stats), Filament (presupuestos) |
| 8 | gdraw | F2 | líneas/AABB/OBB/esferas/texto con presupuesto | persistente vs instantáneo, profundidad debug | Godot (debug shapes) |
| 9 | gconsole | F2 | consola + cvars vivos + 8 comandos base | autocompletado, historial | Quake (cvar/console) |
| 10 | gdemo | F2 | framework de escenas compuestas --auto/--shot | modo headless con perfil | id Tech (demo loop) |
| 11 | gshadows | F3 | 1 dir 1024², bias estable | 2-3 cascadas | Doom 3 (concepto stencil), Filament (CSM) |
| 12 | gvfx | F3 | decals, trails, flashes, presupuesto | screen-space decals | Godot/Defold (2D fx), id Tech 4 (decals) |
| 13 | gfont | F3 | atlas TTF runtime, UTF-8, HUD estable | shaping avanzado no requerido | raylib rtext (mejorar), Defold (fonts) |
| 14 | gaudio3d | F3 | listener+emisores 3D, capas musicales, OGG stream | HRTF opcional | Godot (audio buses), LÖVE (audio) |
| 15 | goctree | F4 | insert/query/update 4096 ent en 0.5 ms | loose octree, frustum integrado | Godot (broadphase), id Tech 4 (BSP→octree) |
| 16 | gscene | F4 | jerarquía transforms, attach a huesos | notificación de cambios sucios | Godot (nodos), Irrlicht (scene graph) |
| 17 | gbuild | F5 | empaquetado con manifiesto hash | dedupe + patch | Defold (pipeline de assets) |

Módulos existentes que se PROFUNDIZAN (no se duplican): camera,
representa3d, gmat, postfx, particles, ganim, deform, gsprite, gtiles,
audio, gui, gworld, ia, gnav, gsave, gscript, gloc, gstream,
procedural, geditor, gpack, gnet, gtime, gevent.

Bugs de prototipos que entran como requisitos (laboratorio; estado 2026-12-18):

- FPS RESUELTOS en rondas 1-8: WASD (GI_Init), radar con mapeo
  correcto, viewmodel acoplado a cámara, menú de bienvenida y
  opciones, lean visible (B-F8), escopeta de abanico, rondas+DM A 10,
  heightmap procedural, audio en hilo sin bloqueo, sonidos
  normalizados (sin clipping), blancos-fantasma fuera del combate,
  anti-wallhack (última posición conocida), spawn seguro con
  protección, assets reales IQM de Red Eclipse (7 actores + 7 armas
  con animaciones), AK fallback con ruta corregida.
- FPS PENDIENTES: colisión de balas/granadas contra terreno de
  altura, IA por evolución completa sobre gjob (F4; el genoma
  FpsBotGen ya existe y está horneado), tuning visual IQM según
  feedback del admin.
- PONG RESUELTOS: estadios por punto con oráculo (T10/T11 11/11),
  menú, portales, rendimiento, audio en hilo, oráculo headless.
- PONG PENDIENTES: IA de saque, rebote a 90°, powerup/teleport,
  cámara cenital 360 por punto, música (los dos últimos también en el
  catálogo gvfx/gaudio3d como casos de prueba).

---

## 7. MÉTRICAS Y ANTI-MÉTRICAS

**Cuenta (métricas verdaderas):**
- Puertas pasadas por módulo (de 8).
- Presupuestos cumplidos medidos.
- Bugs de prototipo cerrados con test de regresión.
- Auditorías entre pares firmadas.
- Cobertura de features mínimas del catálogo (sección 6.10).

**NO cuenta (anti-métricas, prohíbas como logro):**
- Cantidad de módulos sellados por sesión.
- Líneas de registry escritas.
- Oráculos de píxeles re-usados sin demo nueva.
- "MADURO" autodeclarado sin las 8 puertas.
- Commits que solo tocan README/log/captura sin código de módulo.

Regla de reporte: cada IA cierra su turno reportando **puertas
pasadas por módulo y presupuestos medidos**, jamás conteo de módulos.

---

## 8. RIESGOS Y CONTRAMEDIDAS (lecciones ya vividas)

| Riesgo | Señal | Contramedida |
|---|---|---|
| Goodhart del paquete de evidencia | ráfaga de sellos, src/ sin cambios | Las 8 puertas; auditoría verifica puertas 1-3; anti-métricas |
| Churn de protocolo entre sesiones | IAs citan reglas viejas | Este documento es la fuente única; prompts de 1 página que apuntan aquí |
| Colisiones de reclamo | dos IAs toman lo mismo | Releída anti-colisión del registry antes de cada toma; timestamp decide |
| Duplicación de sistemas | dos módulos que hacen lo mismo | Puerta 3 + catálogo único (sección 6.10); profundizar > duplicar |
| Bloqueos por espera | IA dormida esperando revisión | Prohibido por regla dura; auditoría es unidad, nunca estado |
| Pausa de jornada (turno cerrado con texto) | agente se detiene tras pushear, con resumen u ofertas de continuar | §3.1: cola inagotable + checkpoint obligatorio + prohibición de chat entre unidades |
| Sobre-alcance en la API | reescrituras gigantes | Puerta 2: diseño escrito y commiteado ANTES del código |
| Presupuesto estimado, no medido | "debería correr bien" | Puerta 5: número medido con fecha, límite duro en el oráculo |

---

## 9. OBJETIVOS PARA TIRAR PARA EL TECHO (moonshots)

No bloquean ninguna fase. Se toman solo cuando la fase está verde:

1. **Skinned + sombras + 60 fps en HD 2000**: la demo de F3 corriendo
   en el peor hardware plausible del admin. Es EL hito técnico.
2. **Determinismo de red total**: rollback netcode (concepto GGPO)
   sobre el lockstep determinista de F6.
3. **Bots por evolución**: el sistema pedido para el FPS (neuroevolución
   simple sobre gjob, fitness por supervivencia/daño), entrenado
   headless en el sandbox con goldens de comportamiento.
4. **Editor colaborativo por gnet**: dos IAs editando la misma escena
   con lockstep.
5. **Perfil golden en CI**: cualquier regresión de rendimiento >5%
   rompe la build, automáticamente.
6. **Motor 100% libre de raylib en el backend** (bgfx-concepto): la
   capa plataforma aislada detrás de ganchos, con RLSW como segundo
   backend de verificación. Si raylib 6 cambia, ProtoLab no sufre.
7. **Juego completo del admin sobre ProtoLab**: Musi y ShakoTan
   desbloqueados usan este motor — es el destino final del proyecto
   y el criterio real de éxito.

---

## 10. CHECKLIST FINAL — "EL MOTOR ESTÁ TERMINADO"

- [ ] Los 34 módulos existentes + 17 nuevos: 8/8 puertas cada uno
- [ ] `make verify` global verde en un comando (oráculos + goldens +
      fuzz + ASan + presupuestos con límite duro)
- [ ] Demo vertical F7 a 60 fps en 1024x768 en HD 2000, presupuesto
      ≤13 ms medido con gprofile
- [ ] Replay determinista byte a byte de la demo vertical
- [ ] Cada módulo auditado y firmado por ≥1 par
- [ ] Manual del motor + tutorial "tu primer juego" + CREDITS
- [ ] 0 warnings, 0 stubs, 0 TODOs sin dueño
- [ ] El admin jugó la demo vertical y la considera a nivel comercial

---

*Escrito por el COORD (verificado con git y mediciones del sandbox)
por orden del admin, 2026-12-17. Este documento reemplaza cualquier
definición de madurez anterior. Próxima revisión: al cerrar F1.*
