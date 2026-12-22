# ai/ — Módulo 11: IA (agentes por prioridades)

Ver en tiempo real agentes que persiguen, huyen y erran — núcleo puro,
determinista, sin malloc, con la decisión por prioridades de los árboles
de conducta y el giro limitado de la era Pacman.

## Qué hay

```
ai/
  Makefile            test | ghost | demo | shot | clean
  src/rl_ai.h          API pública (init/tick/shutdown, compile-out)
  src/rl_ai_core.c     núcleo: percepción + prioridades + steering
  src/rl_ai_raylib.h   capa fina de DIBUJO (el núcleo decide, esto pinta)
  ../../examples/ai/demo.c         "la cacería": presas + cazador, WASD, calidad F2-F4
  ../../test/ai/test_core.c   oráculo determinista (24 checks con números)
  ../../test/ai/ghost.c       compile-out -DRL_AI_DISABLED
  docs/ENGINE.md       método de los dos mundos (escrito ANTES de programar)
  docs/API.md         referencia de la API
  docs/ROADMAP.md     qué falta (pathfinding, multitud, etc.)
  STATUS.md           unidades cerradas con evidencia
```

## Uso mínimo

```c
RL_AI_Init(12345);
RL_AI_AgentCfg cfg = { .maxSpeed = 90, .turnRate = 4, .panicRange = 130,
                      .fleeEnabled = true, .wanderEnabled = true,
                      .plane = RL_AI_PLANE_2D };
int id = RL_AI_AddAgent(&cfg);
RL_AI_SetThreat(id, depredador);
RL_AI_SetThreatActive(id, true);
// por frame:
RL_AI_Tick(GetFrameTime());
RL_AI_GetState(id);      // IDLE/WANDER/SEEK/FLEE
RL_AI_GetPos(id);
RL_AI_Shutdown();
```

## Verificar

```bash
make test    # oráculo: 24/24 PASS (arrive, flee x3, prioridad, giro exacto,
             #           determinismo, presupuesto 64 agentes, límites)
make ghost   # compila fuera con -DRL_AI_DISABLED
make demo    # demo raylib real (o STUB=1 headless)
make glshot  # demo visual autónoma: 240 frames headless (xvfb+llvmpipe),
             # captura glshot.png y la verifica con el oráculo de píxeles
```

Demo visual autónoma (protocolo de madurez): `../../examples/ai/capture_final.png` es
la captura de evidencia commiteada (producida por `make glshot`,
verificada por `../../test/ai/pixel_oracle.py` — stdlib pura: 0% negro, presas
azules errando, cazador dorado, overlay); resumen de la corrida en
`../../test/ai/last_run.log`.

## Parámetros (nada de todo-o-nada)

- Instintos on/off por agente: `seekEnabled`, `fleeEnabled`, `wanderEnabled`.
- Personalidad = tabla: `maxSpeed`, `turnRate`, `arriveRadius`, `seeRange`,
  `seeFovDeg`, `panicRange`, `wanderAmp`, `wanderFreq`.
- Calidad 0-3: decidir cada 1/2/4/8 Ticks (steering siempre; solo el
  pensamiento se espacia). Calidad 0 ≈ 3× más barata, invisible al ojo.
- Presupuesto: Tick con 64 agentes medido en 0.00039 ms (límite 0.05 ms).

## Dependencias de otros módulos (por API pública)

- **Telemetría (14)**: la demo se mide (scope `ai_tick`, gauge `ai_agentes`).
- **Físicas/mundo — NO EXISTE AÚN**: sin colisiones; el consumidor corrige
  posición tras `RL_AI_Tick` y el núcleo la lee al siguiente Tick. Ver ENGINE.md §5.
