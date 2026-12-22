# ProtoLab — gstream (módulo 6: Carga y Descarga de 3D)

El **director de escena** para entornos 3D: decide QUÉ se representa en cada
frame. El mundo se parte en SECCIONES (AABB descargables, las celdas de la
época Build/Quake); un tick con la cámara produce visibilidad (frustum de 6
planos), nivel de detalle por distancia (escalones declarados), cola de carga
PRESUPUESTADA por tick y descarga con HISTÉRESIS (cero thrashing). No
renderiza ni carga bytes: entrega listas al dueño del render. Determinista:
misma cámara = mismas listas (contrato con gnet). C99 puro, sin raylib, sin
malloc por tick.

```
src/gstream.h          API pública (config, cámara-dato, secciones, tick, listas)
src/gstream_core.c     núcleo: frustum p-vertex, LOD por umbrales, cola
                       presupuestada, histéresis load/unload
../../examples/gstream/demo_gstream.c    demo de 8 fases (sin ventana: el director decide)
../../test/gstream/test_gstream.c   ORÁCULO: 912 checks (determinismo de 60 frames incluido)
docs/ENGINE.md          fusión de los dos mundos + hallazgos de implementación
STATUS.md              log por versión (qué / por qué / evidencia)
```

## En 10 líneas

```c
GSTWorld* w = GST_New(NULL);   // 512 secciones, presupuesto 2/tick, radios 80/100

GSTSectionDesc d = {0};
d.minx = 40; d.maxx = 60; d.miny = -10; d.maxy = 10; d.minz = -10; d.maxz = 10;
d.lodCount = 3; d.lods[0] = 30; d.lods[1] = 60; d.instances = 12;
GST_AddSection(w, &d);

for (;;) {                     // por frame
    GSTCamera c = { .px = x, .fy = 1, .fx = fx, .fz = fz, .fovYDeg = 60 };
    GST_Tick(w, &c);
    for (uint32_t i = 0; i < GST_VisibleCount(w); i++) {
        const GSTSection* s = GST_VisibleAt(w, i);
        // dibujar la sección s->id con s->lod y s->instances instancias
    }
}
GST_Free(w);
```

Eventos de streaming: `GST_JustLoadedCount/At` y `GST_JustUnloadedCount/At`
dicen QUÉ cargar/librar este tick — el dueño del recurso decide CÓMO.

## Compilar y verificar

```sh
make test      # oráculo: 919 checks (debe estar verde)
make demo      # demo de 8 fases; sale 0 solo si TODO pasó
make asan      # oráculo bajo ASAN+UBSAN, fugas incluidas
make glshot    # demo VISUAL --shot + oráculo de píxeles (raylib real)
```

### Demo visual: "el director en pantalla"

```sh
make glshot    # o: ./build/demo_visual --shot ../../examples/gstream/capture_final.png --frames 240
```

Las 32 secciones (8×4 en XZ) vistas desde arriba, cada una pintada con su
ESTADO real del tick: visible por LOD (verde/ámbar/naranja), cargada no
visible (pizarra), contorno tenue si descargada, flash magenta al cargar y
rojo al descargar, cámara-dato con su cuña de frustum en cian y HUD con los
contadores. Trayectoria de cámara determinista (el frame manda): dos
corridas con la misma `--frames` dejan capturas byte a byte idénticas
(verificado con `cmp`). El oráculo de píxeles (`../../test/gstream/pixel_oracle.py`,
solo stdlib, robusto al quirk BGR del backend software) falla si la captura
es negra o falta alguno de los estados.

Diseño y fusión de los dos mundos: [docs/ENGINE.md](docs/ENGINE.md).

## API pública completa

El flujo principal (New → AddSection → Tick(cámara) → listas Visible/
JustLoaded/JustUnloaded) está en "En 10 líneas". Resto de la superficie
(referencia canónica: `src/gstream.h`):

| Símbolo | Papel |
| --- | --- |
| `GST_RemoveSection` | retira una sección (swap-remove) |
| `GST_SectionCount` / `GST_SectionAt` | recorrido de las secciones vivas por índice |
| `GST_LoadedCount` | secciones cargadas (independiente de visibilidad) |
| `GST_SectionDist` | distancia de la cámara al AABB de la sección (0 si dentro) |

## Garantías (verificadas por el oráculo)

DETERMINISMO: misma cámara = mismas listas de visible/cargando/descargando
(contrato con gnet: el replay reproduce el streaming; 912 checks). Frustum
de 6 planos con p-vertex y far correcto; LOD por umbrales crecientes con
histéresis de carga/descarga (`unloadDist >= loadDist`); cola PRESUPUESTADA
(`loadBudget` cargas por tick, 0 = 2): nunca un hitch de streaming. La
carga cierra el tick y la visibilidad se decide al siguiente (un paso por
frame). AABB degenerado rechazado en la frontera. Coste: `GST_Tick` de 512
secciones = 0.0021 ms (contrato <= 0.05). ASAN+UBSAN limpio (U58).

## Límites honestos (v0.1)

Occlusión solo por frustum: sin PVS/portales precalculados (camino Quake,
pendiente de proponer como escalón) ni GPU occlusion. AABB de sección
alineado a ejes: una sección = una caja (sub-seccionar es tarea del
generador). El módulo NO carga bytes ni renderiza: entrega listas al dueño
del render y de los recursos. Detalles: docs/ENGINE.md §6-§7.

## Pase F0 (v0.3.0 — OMEGA, 2026-12-18)

Tres features del hueco de roadmap §1.1: **priorización por distancia**,
**presupuesto de IO** y **precarga predictiva**. API v0.2 intacta (todo
aditivo; la cola FIFO pasa a prioridad por distancia, que es el hueco
declarado). Fuentes: `docs/REFERENCES.md` + `docs/DESIGN.md`.

- **Prioridad por distancia** (Godot World Partition): cada tick la cola
  se reordena — banda REAL (dist ≤ loadDist) antes que PRECARGA, dentro
  de la clase por distancia ASC, desempate por índice (determinismo con
  gnet). Insertion sort estable sobre buffers del world: sin malloc.
- **Presupuesto de IO por coste**: `GSTSectionDesc.loadCost` (0 = 1) +
  `GSTConfig.ioBudget` (0 = sin techo). El tick raciona: el que no cabe
  VUELVE a la cola (una más chica puede caber), anti-hambre garantizado
  (si nada cargó, carga con overshoot ≤ 1 coste). `GST_IoLeft(w)` =
  consulta del restante ANTES de pedir (estilo `getAvailTransient*` de
  bgfx B4 — ficha cuartel gstream, relectura F2). Convive con
  `loadBudget` (secciones/tick): corta el primero que se agote.
- **Precarga predictiva**: `GSTConfig.preloadDist` (0 = OFF) encola la
  banda (loadDist, preloadDist] en clase baja; sesgo por velocidad
  (`velBias`, 0 = 0.25, clamp 0..0.95): `key = dist·(1−bias·dot)` con la
  velocidad DERIVADA de las cámaras inyectadas (delta de posiciones, sin
  reloj de pared) — lo que está EN la dirección de marcha se adelanta.
- **Oráculo F0** (`make f0`): 33 checks — cercana-primero, clase real >
  precarga, desempate por índice, racionado exacto con `GST_IoLeft`,
  anti-hambre, ioBudget 0 = sin techo, sesgo con números exactos,
  histéresis de banda, golden `../../test/gstream/golden/f0_stream_v1.txt` (60 ticks,
  regen estable ×2), fuzz 12k con modelo espejo (carga/descarga/orden de
  cola/ioLeft), presupuesto GT_Budget duro.
- **Presupuesto (medido 2026-12-18, GT_Budget, gcc -O2)**: `GST_Tick`
  512 secciones + cola llena de precarga = **0.00265 ms** ≤ 0.05 ms
  (franja compartida gstream+gassets §5: 0.20 ms).
- **Demo headless** (`make f0demo`): 13/13 fases EXIT 0 — las 3 features
  con números exactos + determinismo ×2 + regresión frustum/LOD.
- **Fix de auditoría (CHARLIE)**: `make glshot` no enlazaba en máquina
  fresca — ahora añade `-L$(X11ROOT)/usr/lib/x86_64-linux-gnu`.
- **Evidencia visual v0.2 vigente**: captura + pixel_oracle re-verificados
  2026-12-18 (PIXEL_ORACLE_OK: 3 LODs + cargadas + cámara + HUD); la cola
  priorizada se refleja en el HUD existente (orden de recién cargadas).
