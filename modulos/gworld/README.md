# gworld — base ECS ADOPTADA: flecs v3.2.11 (P-01)

Regla de adopción del admin (2026-12-15): base open-source madura + capa fina
amigable propia. Base adoptada: **flecs v3.2.11** (MIT, amalgamado vendored:
`vendor/flecs.c` + `vendor/flecs.h` + `vendor/LICENSE`).

## Demo validada (`make run`, headless) — 6/6 PASS

| # | Característica | Oráculo |
|---|----------------|---------|
| 1 | Entidad + componente | `Posicion {1,2}` recuperada |
| 2 | Tags + query por tipo | 2 enemigos iterados |
| 3 | Jerarquía `ChildOf` | hijos consultados por padre |
| 4 | Sistema de movimiento (query + tick) | pos 3→4 |
| 5 | Iteración estable | hash idéntico en 2 pasadas |
| 6 | Presupuesto | 20k entidades x 100 ticks (2M iteraciones) en **0.01 s** |

## Por qué flecs y no nuestro ECS propio

- C99 puro, MIT, cero dependencias; el ECS es el componente más difícil de
  hacer maduro rápido (archetypes, queries cacheadas, relaciones) — flecs
  tiene años de producción y es el ECS de facto en C.
- Resuelve de base TODOS los requisitos de P-01: ciclo de vida, composición,
  queries por tipo, jerarquías (ChildOf = composición de escena), orden de
  iteración estable (determinismo verificado en demo).

## Plan de integración (unidad de P-01)

1. Capa fina `gw_*` sobre flecs: namespaces de componentes del motor
   (Posicion/Sprite/Luz/Ancla), queries por área integradas con gstream,
   tick ordenado determinista (mismo desglose, misma reducción).
2. `flecs.c` amalgamado se compila UNA vez (demo: < 30 s a -O2); para el
   runtime se compila como objeto del módulo.
3. gevent y ganchos conservan su rol (bus + anclas) y se enchufan como
   componentes/hooks de flecs; el bus de eventos NO se reemplaza.
