# ROADMAP — Camara (modulo 3)

## Fase 1 — Nucleo de decision (CERRADA, UNIDADES 1-2)
- [x] `rlc.h` API publica completa (tomas 2D/3D, corte/blend, trauma, handheld).
- [x] `rlc_core.c`: smoothstep, ruido de 3 senos, blend prev->activo, trauma².
- [x] Oraculo: `../../../test/camera/test_core.c` **38/38 checks** con numeros exactos
      (corte, blend 0.5 exacto, trauma² = 1/4 a medio trauma, decaimiento a
      cero sin residuo, handheld on/off, determinismo bit a bit, limites).
- [x] Presupuesto de coste verificado: **0.00007 ms/tick** con 16 tomas
      activas + trauma + handheld (contrato ≤ 0.01 ms; ~140x de margen).
- [x] Compile-out `-DRLC_DISABLED` probado (`make ghost`).

## Fase 2 — Capa raylib + demo (CERRADA, UNIDAD 3)
- [x] `rlc_raylib.h`: RLC_Apply2D / RLC_Apply3D (copiar transformada).
- [x] `../../../examples/camera/demo.c` "el plato": 3 tomas, corte 1/2/3, blend B (1 s),
      trauma ESPACIO, handheld H, WASD mueve la toma activa; medido con
      Telemetria (14) por su API publica (scopes + overlay F1).
- [x] Validada contra stub de raylib: compila sin warnings, enlaza, corre
      y captura (`--shot`); `make test` sigue 38/38.

## Fase 3 — Validacion con GPU/display real (BLOQUEADA POR ENTORNO)
- [ ] Correr `make demo` en el laboratorio con raylib + X11 y comprobar el
      "look" en movimiento (shake a 60 fps, fundido de 1 s, handheld).
- Bloqueo identico al de Telemetria/Audio/PostFX: este sandbox no tiene
  display ni raylib; aqui la demo queda validada headless contra stub.
- Accion para el COORD/admin: abrir la demo en el laboratorio y revisar
  visualmente trauma y handheld (lo numerico ya esta en verde aqui).

## Fase 4 — Extensiones posteriores (propuestas, NO empiezan sin orden)
- Camara con seguimiento (follow + deadzone) sobre la toma activa.
- Ruta de tomas (timeline de disparadores por tiempo, estilo guion tecnico).
- Confinamiento 3D por volumen simple (prohibir atravesar paredes) — solo si
  un modulo de colision existe para llamar por API.
- Impulsion local de shake por origen (trauma con punto de impacto).
