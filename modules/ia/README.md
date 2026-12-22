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
  ../../examples/ia/demo.c         "la cacería": presas + cazador, WASD, calidad F2-F4
  ../../test/ia/test_core.c   oráculo determinista (24 checks con números)
  ../../test/ia/ghost.c       compile-out -DRLIA_DISABLED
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

Demo visual autónoma (protocolo de madurez): `../../examples/ia/captura_final.png` es
la captura de evidencia commiteada (producida por `make glshot`,
verificada por `../../test/ia/pixel_oracle.py` — stdlib pura: 0% negro, presas
azules errando, cazador dorado, overlay); resumen de la corrida en
`../../test/ia/ultima_corrida.log`.

## Parámetros (nada de todo-o-nada)

- Instintos on/off por agente: `seekEnabled`, `fleeEnabled`, `wanderEnabled`.
- Personalidad = tabla: `maxSpeed`, `turnRate`, `arriveRadius`, `seeRange`,
  `seeFovDeg`, `panicRange`, `wanderAmp`, `wanderFreq`.
- Calidad 0-3: decidir cada 1/2/4/8 Ticks (steering siempre; solo el
  pensamiento se espacia). Calidad 0 ≈ 3× más barata, invisible al ojo.
- Presupuesto: Tick con 64 agentes medido en 0.00039 ms (límite 0.05 ms).

## Dependencias de otros módulos (por API pública)

- **Telemetría (14)**: la demo se mide (scope `ia_tick`, gauge `ia_agentes`).
- **Físicas/mundo — NO EXISTE AÚN**: sin colisiones; el consumidor corrige
  posición tras `RLIA_Tick` y el núcleo la lee al siguiente Tick. Ver MOTOR.md §5.
