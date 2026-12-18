# gprofile — Referencias (puerta 1)

Unidad de creación U-4 (ficha catálogo §6.10 #7, fase F2). Mínimo: zonas
jerárquicas con presupuesto, top-10, overlay. Techo: flame graph textual,
golden de perfil. Cada ficha: qué ADOPTA el módulo y qué DESCARTA, con cita.

## Fichas de motor

### B1 — bgfx, "Statistics and Profiling" (docs del repo, `bgfx` stats view + `bgfx::Stats`)
- ADOPTA: el perfil como DATO consultable (`bgfx::Stats` es una struct plana
  leída por la CPU, no un volcado de log): stats por zona con conteo de llamadas,
  tiempo acumulado y máximo; el overlay consume la struct, no la genera.
  gprofile expone `GFP_ZoneStats` plana y `GFP_Top` ordenada — el consumidor
  (HUD/overlay) solo lee.
- ADOPTA: presupuesto explícito por operación de instrumentación: bgfx documenta
  que su CPU profiler es lo bastante barato para dejarlo encendido. gprofile fija
  límite duro: Begin+End emparejados ≤ 0.0005 ms medidos con GT_Budget.
- DESCARTA: el modelo de "views" de render de bgfx como unidad de perfil — gprofile
  perfila zonas de código arbitrarias (anidadas), no pases de render.

### F1 — Filament, "Filament materials and budgets" (docs/filament, sección de presupuestos)
- ADOPTA: la disciplina de presupuesto medido y publicado: Filament publica
  costes de frame por subsistema contra un presupuesto. gprofile publica su
  propio coste de instrumentación en el README con GT_Budget (límite duro, no
  orientativo) y exige el mismo reporte a quien lo use.
- ADOPTA: jerarquía con tiempo EXCLUSIVO (self) además del inclusivo: el panel
  de presupuestos de Filament separa lo que cuesta el subsistema de lo que
  cuesta lo que llama. `GFP_ZoneStats` lleva `self_ns` calculado restándole los
  hijos — el top-10 se ordena por self, no por total.
- DESCARTA: integración con backends gráficos (GPU timing queries) — fuera del
  mínimo; las zonas de gprofile son de CPU.

### H2 — handmade-hero (Casey Muratori, episodios de profiling)
- ADOPTA: zonas por pila conBegin/End manual, cero asignación: la tabla de
  zonas es estática (fija por compilación), los nombres se internan una vez y
  el anidamiento es la pila de llamadas del juego. Sin malloc en ningún camino.
- ADOPTA: el reporte de texto determinista como evidence: el compilado de
  top-10 a texto (`GFP_Report`) es puro y golden-able byte a byte — la misma
  disciplina de las goldens de la casa.
- DESCARTA: reescritura de funciones por macro (`TIMED_BLOCK`) que instrumenta
  sin editar: en ProtoLab la instrumentación es explícita (Begin/End visibles
  en el código) para que el presupuesto de cada zona sea un contrato revisado.

### T2 — id Tech 4 (doom3, `Common->Printf` + timers de zona en cmdSystem)
- ADOPTA: el comando de consola que vuelca el estado actual como texto plano:
  `GFP_Report` es el equivalente: un volcado estable, legible y reproducible
  del estado del profiler.
- DESCARTA: la consola interactiva dentro del profiler (gconsole es otra ficha
  del catálogo #9).

## Descartes globales
- Tracy Profiler / Remotery / Optick (protocolos de red en tiempo real): techo,
  no mínimo — exigen hilo de red y cliente; gprofile es local, determinista y
  sin hilos.
- Flame graph gráfico: techo de la ficha ("flame graph textual") — se apunta en
  DISENO y no entra en las 8 puertas del mínimo.
