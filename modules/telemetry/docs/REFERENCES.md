# telemetry — REFERENCIAS (puerta 1, testamento v1.0)

Qué se estudió, qué se adopta, qué se descarta. Fichas del cuartel
(`Central-/ordenes/ProtoLab/rescate/fichas/`). La base documental original
vive en `docs/ENGINE.md` (porqués) y `docs/API.md` (contrato rlt/rld
previo); este archivo las pone en el formato de la puerta 1.

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta telemetry |
|---|---|---|
| `telemetry/alfa-AB-telemetry.md` (A/B contra Godot RENDER_TIMESTAMP/frame-profile y bgfx frame stats, refs G1/B1/B2) | qué le falta al contrato propio de profiling | VEREDICTO CONSERVAR + ABSORBER 2: (1) stats de frame estilo bgfx como gauges estándar (draws/peaks/latencia — ya cubierto por canales gauge genéricos, documentado como convención para los consumidores), (2) convención de zonas nombradas por pasada del pipeline (nombres estables para S4). La correlación GPU queda fuera por diseño (raylib no la expone; concepto en S4). |
| `telemetry/alfa-S4-sintesis-telemetry.md` (contrato Godot+bgfx: zonas nombradas, captura en el frame, coste ~0 apagado) | el contrato de profiling de render que el módulo debe sostener | Los 4 puntos del contrato verificados por B10: zonas nombradas por el propio código (RLT_SCOPE/RLT_ENDZ), números EN EL FRAME (ring buffer de historia por canal, no muestreo aparte), coste ~0 apagado (soft-toggle RLT_SetEnabled + compile-out RLT_DISABLED al estilo Tracy), captura determinista (reloj INYECTADO RLT_SetClock = oráculo sin reloj de pared). |
| `telemetry/bravo-B10-auditoria-s4.md` (auditoría del contrato S4 contra el módulo) | verificación punto por punto | Los 4 puntos CUBIERTOS con evidencia de código; se mantienen como contrato de puerta 3 en docs/DESIGN.md. |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto | El reloj del sistema JAMÁS entra en la lógica verificada: inyectado y manual en el oráculo (mismo guion → mismos números, checksum FNV-1a por frame, captura golden byte a byte). El fuzz usa el reloj falso avanzado por LCG. |
| `bgfx/alfa-B1-arquitectura-abstraccion.md` + `alfa-B2-views-orden-frame.md` | stats de frame y presupuesto visible | Convención: los números viven en el frame y se exponen en una captura consultable; presupuesto por canal con aviso (over) — bgfx no avisa, telemetry sí (ventaja documentada en el A/B). |
| `verificacion/*` (práctica de la casa) | verificación entre pares | Oráculo migrado a gtest (checks contabilizados, jamás exit() implícito), fuzz determinista por semilla con goldens (`GT_UPDATE_GOLDEN=1` + cmp/sha256), presupuesto con límite duro GT_Budget, comparador propio de capturas (tolerancia 0) para regresión entre corridas. |

## Qué se descarta y por qué

- **Correlación CPU+GPU timestamps** (Godot G1): raylib 6 no expone
  timestamps de GPU; se queda como concepto (S4 §4). El módulo mide CPU
  por diseño y lo declara.
- **Muestreo aparte / profiler externo** (Tracy-like con buffers propios
  y visualización pesada): la casa exige captura determinista dentro del
  frame y overlay fino; el módulo es registro consultable, no IDE.
- **Reloj de pared en la lógica** (roadmap §4.2): prohibido; el reloj se
  inyecta y el oráculo usa uno manual.
- **Formatos binarios de perfil**: la captura es TEXTO estable (filas
  `f;` y resúmenes `s;`) — diffable, golden-able y legible por el
  comparador con tolerancia.

## Licencias

Núcleo rlt/rld y capa raylib: implementación propia C99. Fichas:
lectura-concepto (Godot MIT, bgfx BSD concepto-con-cita de rutas).
