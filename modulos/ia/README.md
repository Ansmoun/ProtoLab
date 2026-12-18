# ia/ — Módulo 11: IA (agentes por prioridades)

Ver en tiempo real agentes que persiguen, huyen y erran — núcleo puro,
determinista, sin malloc, con la decisión por prioridades de los árboles
de conducta y el giro limitado de la era Pacman.

## Qué hay

```
ia/
  Makefile            test | ghost | demo | shot | clean
  src/rlia.h          API pública (init/tick/shutdown, compile-out)
  src/rlia_core.c     núcleo: percepción + prioridades + steering
  src/rlia_raylib.h   capa fina de DIBUJO (el núcleo decide, esto pinta)
  demo/demo.c         "la cacería": presas + cazador, WASD, calidad F2-F4
  tests/test_core.c   oráculo determinista (24 checks con números)
  tests/ghost.c       compile-out -DRLIA_DISABLED
  docs/MOTOR.md       método de los dos mundos (escrito ANTES de programar)
  docs/API.md         referencia de la API
  docs/ROADMAP.md     qué falta (pathfinding, multitud, etc.)
  ESTADO.md           unidades cerradas con evidencia
```

## Uso mínimo

```c
RLIA_Init(12345);
RLIA_AgentCfg cfg = { .maxSpeed = 90, .turnRate = 4, .panicRange = 130,
                      .fleeEnabled = true, .wanderEnabled = true,
                      .plane = RLIA_PLANE_2D };
int id = RLIA_AddAgent(&cfg);
RLIA_SetThreat(id, depredador);
RLIA_SetThreatActive(id, true);
// por frame:
RLIA_Tick(GetFrameTime());
RLIA_GetState(id);      // IDLE/WANDER/SEEK/FLEE
RLIA_GetPos(id);
RLIA_Shutdown();
```

## Verificar

```bash
make test    # oráculo: 24/24 PASS (arrive, flee x3, prioridad, giro exacto,
             #           determinismo, presupuesto 64 agentes, límites)
make ghost   # compila fuera con -DRLIA_DISABLED
make demo    # demo raylib real (o STUB=1 headless)
make glshot  # demo visual autónoma: 240 frames headless (xvfb+llvmpipe),
             # captura glshot.png y la verifica con el oráculo de píxeles
```

Demo visual autónoma (protocolo de madurez): `demo/captura_final.png` es
la captura de evidencia commiteada (producida por `make glshot`,
verificada por `tests/pixel_oracle.py` — stdlib pura: 0% negro, presas
azules errando, cazador dorado, overlay); resumen de la corrida en
`tests/ultima_corrida.log`.

## Parámetros (nada de todo-o-nada)

- Instintos on/off por agente: `seekEnabled`, `fleeEnabled`, `wanderEnabled`.
- Personalidad = tabla: `maxSpeed`, `turnRate`, `arriveRadius`, `seeRange`,
  `seeFovDeg`, `panicRange`, `wanderAmp`, `wanderFreq`.
- Calidad 0-3: decidir cada 1/2/4/8 Ticks (steering siempre; solo el
  pensamiento se espacia). Calidad 0 ≈ 3× más barata, invisible al ojo.
- Presupuesto: Tick con 64 agentes medido en 0.00039 ms (límite 0.05 ms).

## v0.5.0 (pase F0): GOAP/utilidad + pathfinding + oído + spawns

- **GOAP como consulta pura** (`RLIA_GoapDefine`/`RLIA_GoapPlan`): acciones
  con precondiciones/efectos como máscaras de hechos (uint32) y coste
  ENTERO; planificador A* con dominancia por máscara, expansión por slot
  ascendente, profundidad ≤ 6 y ≤ 256 nodos, cero malloc. La decisión de
  instintos (HUIR > PERSEGUIR > ERRAR) no cambia: el plan dice QUÉ hecho
  perseguir.
- **Seguimiento de waypoints** (`RLIA_SetPath`/`PathLeft`/`ClearPath`):
  ia CONSUME el contrato exacto de `GNAV_Path` (pares int16 sin origen,
  con destino); steering de la casa + arrive propio; HUIR cancela el
  camino (la prioridad manda). 2D = XY; 3D = waypoints X,Z, Y intacta.
- **Oído radial** (`RLIA_CanHear`): distancia sin cono ni oclusión
  (XY en 2D, XYZ en 3D — se oyen alturas); la reacción sigue siendo la
  alarma v0.4.
- **Spawns D11** (`RLIA_QueueSpawn`/`Despawn`/`SpawnPending`/
  `DroppedSpawns`): cola FIFO deferida al Tick, tope declarado, error
  tipado visible, free-list de índices (los ids de los demás NUNCA
  cambian: sin swap-with-last).
- Presupuestos F0 (medidos 2026-12-18, límites duros del oráculo):
  GoapPlan 0.00010 ms ≤ 0.05 · Tick 64 agentes (32 con camino)
  0.00247 ≤ 0.05 · CanHear 0.000002 ≤ 0.0002 · flush 8 spawns
  0.00042 ≤ 0.01; holgura ASan ×10 documentada.
- Demo `--goap`: el cazador planifica (BUSCAR → PERSEGUIR) y sigue rutas
  de un A* real de gnav (enlace declarado en el Makefile de demo); rutas
  en verde. La captura por defecto del protocolo NO cambia (md5 igual a
  `demo/captura_final.png`); evidencia goap: `demo/captura_goap.png`.

## Dependencias de otros módulos (por API pública)

- **Telemetría (14)**: la demo se mide (scope `ia_tick`, gauge `ia_agentes`).
- **Físicas/mundo — NO EXISTE AÚN**: sin colisiones; el consumidor corrige
  posición tras `RLIA_Tick` y el núcleo la lee al siguiente Tick. Ver MOTOR.md §5.
