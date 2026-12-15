# MOTOR.md — gstream (módulo 6): Carga y Descarga de 3D

## 1. Qué ES aquí

Un director de ESCENA para entornos 3D: decide QUÉ se representa en cada
frame sin representar lo que no hace falta. El mundo se parte en SECCIONES
(AABB con malla asociada, la "celda" descargable); un tick con la cámara
produce: visibilidad (frustum culling), nivel de detalle por distancia
(escalones parametrizables), cola de carga con PRESUPUESTO por tick y
descarga con HISTÉRESIS (nunca thrashing). Determinista, C99 puro, sin
raylib en el núcleo: el director no renderiza nada — entrega listas al
render del turno. Como todo el ecosistema: init / tick por frame / shutdown.

## 2. Mundo moderno — motores maduros

- **Unreal/Unity streaming (World Partition, cell streaming):** el mundo se
  parte en celdas con distancia de carga/descarga; la cola de carga es
  PRESUPUESTADA (N assets por frame) para no dar tirones; histéresis entre
  radio de carga y descarga.
- **Frustum culling estándar:** 6 planos de la cámara, AABB vs planos con
  test p-vertex; rechazo barato antes de cualquier render.
- **LOD discreto (Unreal, ROV de Id):** escalones por distancia con
  umbrales por sección; LOD continuo (GEOMorph) se descarta: complica el
  determinismo y el presupuesto no lo pide.
- **Instancing (moderno):** muchas copias del mismo recurso = 1 draw; el
  director CUENTA instancias por sección y las expone.

Se toma: celdas con carga presupuestada, frustum culling por planos, LOD
discreto por umbrales, conteo de instancias.

## 3. Mundo de época — hardware limitado

- **Quake (PVS/portales, 1996):** precalcular QUÉ sector ve QUÉ sector y
  solo cargar/representar eso. La lección eterna: la visibilidad se DECIDE,
  no se descubre cada frame.
- **Build engine (sectores):** el mundo como grafo de sectores conectados —
  la celda descargable de aquí.
- **PS2/era 32-bit (LOD por distancia):** 2-3 mallas por objeto (alta/media/
  baja) con umbrales fijos: barato, predecible, sin poping si los umbrales
  se afinan.
- **Zonas con pantalla de transición (PSX-era):** la carga NUNCA es gratis
  ni instantánea: se presupuesta y se anuncia. El presupuesto por tick es
  eso mismo sin pantalla.

Se toma: secciones precalculadas con AABB, carga/descarga por zonas con
histéresis, LOD de 2-3 escalones con umbrales fijos.

## 4. La FUSIÓN — qué se toma de cada lado y por qué

| Decisión | De dónde | Por qué |
|---|---|---|
| Mundo = secciones AABB descargables | época (Build/Quake) | la unidad de carga/descarga/culling es UNA |
| Frustum culling por 6 planos + p-vertex | moderno | rechazo O(1) por sección, sin dependencias |
| Cola de carga con presupuesto por tick | moderno (World Partition) + época (transiciones) | sin tirones: el tick carga N y punto |
| Histéresis load/unload | moderno + época | nunca thrashing en una frontera |
| LOD discreto por umbrales parametrizables | época (PS2) | predecible, determinista, barato |
| Conteo de instancias por sección | moderno | el render decide batching con datos, no suposiciones |
| Determinismo total del director | contrato del ecosistema | misma cámara = mismas listas: el replay de gnet (15) lo exige |

Descartes explícitos: PVS precalculado con portales (la celda + frustum
cubre el caso sin precálculo de escena), GPU occlusion culling (sin GPU en
el núcleo), LOD continuo (determinismo), compresión de mallas (es trabajo de
carga, no del director), hilos de carga (sin hilos: presupuesto por tick).

## 5. Composición por capas

- El núcleo NO renderiza y NO carga bytes: las secciones declaran su AABB y
  sus escalones de LOD como datos; el DUEÑO del recurso (representa3d, ganim,
  el juego) registra callbacks de carga/descarga o consulta las listas. El
  director manda sobre el QUÉ, nunca sobre el CÓMO.
- Depende de NADA de los módulos hermanos en v1. La cámara es un dato
  (posición + forward + fov + aspecto), no un objeto de raylib.
- La capa raylib (dibujar lo visible) vive en la demo, no en el núcleo.

## 6. Coste declarado (contrato, verificado en el oráculo)

- `GST_Tick` O(secciones) sin malloc por tick (pools fijos).
- 512 secciones: tick completo ≤ 0.05 ms (medido y registrado en el oráculo).
- Cola de carga: exactamente `budget` secciones por tick como máximo.

## 7. Hallazgos de implementación (U2/U3)

1. **Plano far con signo invertido:** la distancia del plano far es
   `f·cam + far` (no `- far`): con el signo mal, el p-vertex del AABB caía
   siempre fuera y NADA era visible. El oráculo lo cazó en el primer tick.
2. **La normal de un plano lateral NO es el canto:** usar la dirección del
   canto del frustum (`f ± right·sw`) como normal del plano es el error
   clásico — el canto vive DENTRO del plano; la normal es `±right + sw·f`
   (y análoga con up). Derivación: plano que contiene el eje vertical y el
   canto → normal = cruz de ambos.
3. **Semántica del tick decidida y documentada:** la carga cierra el tick
   (se encola y se presupuesta en el MISMO tick); lo recién cargado se
   vuelve visible al tick siguiente. Evita cargar y listar en el mismo
   paso, y hace el flujo predecible para el render.
4. **AABB degenerado rechazado:** una sección sin volumen (`min >= max`) es
   un error de argumentos, no una sección vacía.

## 8. Lecciones de las bases del ecosistema (revisadas, NO copiadas)

representa3d ya muestra el camino del "núcleo puro + capa raylib fina" (el
método rlight): el director aquí NO toca meshes ni GPUs — solo decisiones.
open-aurum arrastra un streaming que confundía carga de recursos con
renderización de recursos y se bloqueaba: lección inversa — aquí la carga es
una COLA presupuestada y el render consume listas; jamás al revés.
