# ESTADO — Representación 3D (7)

Inicio de jornada ALFA: **02:51 UTC 2026-12-15**. Módulo iniciado:
~03:46 UTC 2026-12-15.

## Unidades cerradas

### UNIDAD 1 — Núcleo datos → geometría (VERDE, commit 6328370)

- `docs/MOTOR.md` escrito ANTES de programar (dos mundos: datos crudos →
  malla parametrizada + LOD geomorfológico barato/Catmull-Rom de la
  época; descartados splatting-GLSL, chunk streaming, parsing geográfico).
- `src/rlr3.h` + `src/rlr3_core.c`: terreno desde floats o bytes
  grayscale (una imagen SON datos) con heightScale/gridStep/LOD step
  1-2-4 y regeneración en caliente, normales por diferencia finita,
  rutas Catmull-Rom interpolantes remuestreadas, buffers estáticos,
  compile-out `-DRLR3_DISABLED`, sin malloc.
- **Oráculo: 25/25 PASS**, evidencia con números:
  - alturas mapeadas exactas (1.0×10 = 10), XZ = índice×gridStep.
  - normal en llano = (0,1,0); en la ladera de un pico y = 0.97 < 1.
  - LOD 8→4→2 conservando el rasgo central (el pin y=10.000 permanece).
  - bytes 255→1.0, 0→0.0.
  - ruta: inicio/fin EXACTOS en waypoints (0,0) y (0,10); 64 puntos;
    determinismo memcmp = 0.
  - presupuesto: terreno 64×64 regenerado = **0.021 ms**; ruta 64 wp →
    512 pts = **0.00536 ms** (límite 0.05 cada uno).
  - límites: terreno 130×130 (16900 verts) rechazado, ruta extra
    rechazada, consultas fuera de rango y post-shutdown seguras.
- Ghost: compila fuera con `-DRLR3_DISABLED` (PASS).

### UNIDAD 2 — Demo "el valle" + docs (VERDE)

- `../../examples/representa3d/demo.c`: heightmap procedural O PNG importado (--png, grayscale)
  → terreno 3D wireframe con LOD F2/F3/F4, ruta Catmull-Rom apoyada sobre
  la superficie (alturas por bilinear de los datos), waypoints visibles,
  C recoloca la ruta, ESPACIO trauma de Cámara (3) por API; medido con
  Telemetría (14) (scope `rlr3_terrain`, gauge `r3_verts`).
- **Doble pasada**:
  - Pasada 1 (headless, oráculo): 25/25 PASS, costes de arriba.
  - Pasada 2 (raylib 6 real RLSW/Xvfb): `--shot` 240 frames procedural +
    120 frames con PNG importado, **EXIT 0** en ambas, capturas
    verificadas POR PÍXELES (quirk BGR+flip): terreno verde 3.1k/3.6k
    muestras, ruta amarilla 197/168 — "una imagen → 3D" demostrado con
    imagen real.

## Sigue

- ROADMAP.md CERRADO en el sandbox: índices, chunks+LOD, rutas y columnas
  voxel HECHOS; splatting queda para GPU real (RLSW sin GLSL, ver
  Bloqueos). Última unidad: chunks+LOD geomórfico (oráculo 63/63).

## Bloqueos

- Ninguno.

## Verificación doble (sesión 2026-12-15)
- Pasada 1: oráculo re-ejecutado en verde (ver números arriba).
- Pasada 2: API de `src/*.h` cotejada contra `docs/API.md` — sin lagunas.

ACUSE [R01] (ALFA) - 2026-12-15 04:12 UTC - visto [P01]/[P02] - doble pasada: Verificación 1: oráculo 25/25 re-corrido hoy, en verde. Verificación 2: demo real RLSW/Xvfb EXIT 0 (120 frames con PNG importado, capturas verificadas), API de src/*.h cotejada contra docs/API.md sin lagunas.

## UNIDAD — índices de triángulos (v0.2, 2026-12-15 ~05:10 UTC)

- **Qué**: `RLR3_MeshIndices(meshId, &out)` — index buffer de la malla
  del terreno: 2 triángulos por celda, winding CCW visto desde +Y
  (normal +Y verificada con producto cruz en TODOS los triángulos),
  cobertura completa de los 4096 vértices (sin islas). Se regenera
  junto con la rejilla en SetLOD. Buffer estático, sin malloc.
- **Dos mundos**: época = listas de índices de PS2/GameCube (la mitad
  de memoria por malla); moderno = el mismo index buffer que esperaría
  raylib rlgl o cualquier GPU. La malla queda lista para Draw con el
  material del consumidor (antes solo wireframe).
- **Doble pasada**: oráculo 25→35/35 (10 checks nuevos: recuento
  6·(gw−1)·(gh−1) = 23814, rango de índices, cobertura, winding CCW,
  reconstrucción bit a bit, SetLOD regenera (64×64 step 2 → 32×32,
  ni=5766), id inválido, presupuesto rebuild 32×32 = 0.0062 ms ≤
  0.2 ms) + ghost OK. RLSW/Xvfb EXIT 0 (demo sin regresión).
  ROADMAP: cerrado el punto 1 (splating queda para GPU; chunks/voxels
  siguen abiertos).

## UNIDAD — columnas voxel (Comanche) (v0.3, 2026-12-15 ~05:20 UTC)

- **Qué**: `RLR3_VoxelRender(meshId, out RGBA, w, h, camX, camZ, camH,
  pitch, fov)` — representación alternativa del MISMO heightmap: para
  cada columna se marcha por el rayo (paso progresivo), se consulta el
  heightmap de origen (clamp, sin wrap) y un y-buffer por columna pinta
  el span vertical. Paleta por altura (agua→pradera→roca→nieve).
  Núcleo puro, hasta 640×400, sin malloc.
- **Dos mundos**: época = Comanche Voxel Space (1992): un y-buffer por
  columna, sin GPU; moderno = el mismo truco para canvas 2D baratos sin
  depth buffer.
- **Evidencia**: oráculo 35→42/42 (7 checks nuevos: buffer completo con
  alpha=255, cielo arriba/terreno abajo, determinismo bit a bit, altura
  de cámara distinta = vista distinta, honestidad id/tamaño/NULL sin
  escribir, presupuesto 320×200 = 0.1106 ms ≤ 4 ms) + ghost OK. Perfil
  del volcado: horizonte exactamente en y=100 (h/2+pitch), cielo azul
  degradado (b≈200→214) y terreno verde debajo. RLSW/Xvfb EXIT 0.
  ROADMAP: cerrado el punto 5.

## UNIDAD — chunks + LOD geomórfico (2026-12-15 ~04:34 UTC)

- **Qué**: `RLR3_ChunkedTerrain` divide un heightmap en chunks
  (pool propio de hasta 64, lado 8..32, borde recortado, coords
  globales preservadas) + accesores `ChunkVerts/ChunkNormals/
  ChunkGrid/ChunkIndices/ChunkStep` + `RLR3_ChunkLOD(camX,camZ,
  stepNear,stepFar,distNear,distFar)`: step INTERPOLADO por distancia
  (LOD geomórfico continuo) y rebuild SOLO del chunk cuyo escalón cambia.
- **Dos mundos**: época = streaming de chunks (TES II: Daggerfall /
  Minecraft): el mundo en piezas que se gestionan solas. Moderno: LOD
  continuo por distancia con rebuild selectivo (cero trabajo cuando no
  cambia: 0.00006 ms).
- **Doble pasada**: oráculo 42→63/63 (21 checks nuevos: 4 chunks de
  64×64, orden fila-por-fila, coords globales en chunk 2 y 3, índices
  2 tri/celda, near=step1, banda media interpolada=step2, far=step4 con
  rejilla 8×8, identidad bit a bit al repetir sin mover cámara, rebuild
  al volver, chunkSize recortado a 8 → 64 chunks, borde 40×40=8×8,
  honestidad de ids/NULL, 128×128=16 chunks, presupuestos rebuild
  0.066 ms ≤ 2 y sin cambios 0.00006 ms ≤ 0.1) + ghost OK. El oráculo
  cazó un bug real: el rebuild perdía el offset global del centro del
  chunk (cx/cz recalculados en coords locales) — corregido antes del
  commit. Demo sin regresión: RLSW/Xvfb EXIT 0, escena verificada por
  píxeles (quirk BGR+flip).
- **ROADMAP R3**: quedan splatting (2, GPU — fuera del sandbox) y la
  nota de rutas GPX (4, cubierto por API).

## CIERRE DE MADUREZ (CHARLIE, 2026-12-17 00:20 UTC) — protocolo de madurez autónoma

**Paquete de evidencia (commiteado con esta declaración):**
- `../../examples/representa3d/captura_final.png` — captura real (240 frames, raylib 6.0 +
  Xvfb/llvmpipe, EXIT 0). Comando exacto en README (target `make glshot`).
- `../../test/representa3d/pixel_oracle.py` — PIXEL_ORACLE_OK (negro 0.00; terreno
  wireframe 1396 px, ruta 82 px, waypoints 49 px, HUD 237 px).
- `../../test/representa3d/ultima_corrida.log` — corrida completa: oráculo 63/63, ghost
  OK, costes a -O2 dentro de contrato, ASan limpio salvo el check de
  presupuesto bajo sanitizador (contrato a -O2 nativo, precedente
  gconf/gphys — documentado en el log), demo visual EXIT 0, pixel
  oracle OK.
- Presupuesto de rendimiento documentado en el README.

**MADURO** según los 4 requisitos del registry.
