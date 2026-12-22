# gworld — módulo 27: Entidades, escena y ciclo de vida (P-01 v0.1)

El dueño del mundo: tabla plana de entidades con ids generacionales
(estilo edict de Quake/GoldSrc), composición por componentes en tablas
planas por tipo, queries por tipo en orden de índice (determinista) y
ciclo de vida con lápidas. C99 puro, cero malloc tras `Init`, cero
reloj del sistema.

## Uso mínimo

```c
#include "gworld.h"

GWConfig cfg = { 0, 0 };        /* maxEntities (0=4096), maxTypes (0=16) */
GW_Init(&cfg);
int tPos = GW_RegisterType(&(GWCompType){ .slotSize = sizeof(Pos), .name = "pos" });

GWEntity e = GW_Spawn();                       /* handle gen<<16|index */
GW_Attach(e, tPos, &(Pos){ 10, 20, 100 });
Pos *p = GW_Get(e, tPos);                      /* O(1), mutación in situ */

GW_Destroy(e);                                 /* lápida: gen+1 */
GW_Alive(handle_viejo) == GW_ALIVE_NO;         /* el viejo no resucita */

for (GWEntity it = GW_QueryFirst(tPos); it; it = GW_QueryNext(tPos, it))
    ...;                                       /* orden de índice, determinista */

GW_Query2First(tPos, tIA);                     /* intersección de dos tipos */
```

## Contrato del motor

- **Ids generacionales**: handle = (gen<<16)|index. Spawn reusa ranuras
  muertas (pila LIFO determinista) subiendo la generación; un handle
  viejo devuelve `GW_ALIVE_NO` / `GW_ERR_NOT_FOUND` para siempre.
- **Componentes**: tipos registrados con tamaño y techo de slots;
  attach/detach/get O(1); la lápida limpia los componentes de la
  ranura. Tipos sin datos (slotSize=0) = flag puro.
- **Queries por tipo**: iteración en orden de índice — determinista sin
  schedule. Las espaciales las hacen gstream/gtiles (el mundo no
  duplica culling).
- **Tick por fases con orden fijo**: el consumidor llama en su orden
  (input → think → física → render); el mundo garantiza iteración
  determinista y que los muertos de la frame no piensan.

## Verificación

- Oráculo gtest: `make test` — 198 checks + 2 goldens GWLD en disco
  (lápida generacional, no-resurrección, componentes con datos/flags,
  limpieza en lápida, queries por tipo/2/máscara con muertos, mundos
  gemelos memcmp, jerarquía con cascada, FULL/ARG/NOT_FOUND, defectos
  4096/16) + puente BRAVO (169 checks) + FUZZ 12k ops con modelo de
  estado e invariantes por iteración. ASAN+UBSAN limpio.
- Golden: `make golden` — captura de la demo byte a byte.
- Demo: `make demo` — 5 fases (colonia, tick por fases, plaga con
  lápidas y reuso, gemelos memcmp, salvar/cargar GWLD1 con lápida
  preservada).
- Coste medido: tick completo (query+get+mutar 4096 entidades) =
  0.0174 ms (contrato ≤ 0.05 ms).
- Demo visual autónoma: `make glshot` — la colonia RENDERIZADA (48
  entidades con plagas periódicas: lápida + reuso de ranura; veteranos
  azules, recién nacidos dorados), 240 frames headless (xvfb+llvmpipe),
  verificada por `../../test/gworld/pixel_oracle.py` (stdlib pura: 0% negro). La
  captura de evidencia es `../../examples/gworld/captura_final.png`; resumen en
  `../../test/gworld/ultima_corrida.log`.

## Dependencias

NINGUNA en el núcleo. Consumidores naturales: todos los módulos
interactivos (se alimentan por API pública). Sin jerarquía de padres
(eso es ganchos, 20), sin eventos (gevent) y sin física (gphys 8).

## Serialización (v0.2)

`GW_Save(buf, cap, &size)` / `GW_Load(buf, size)` — formato GWLD1
determinista (little-endian, sin padding): preserva handles generacionales,
componentes y lápidas; los savegames que retienen handles siguen válidos
tras cargar. Exige mundo recién iniciado con los mismos parámetros y
tipos registrados en el mismo orden y tamaños.

## Documentación

- `docs/MOTOR.md` — dos mundos (edict de Quake/GoldSrc ×
  Godot/Unity/DOTS), fusión, descartes y coste declarado.

## Base adoptada (U69, 2026-12-15)

Evaluación de adopción de **flecs v3.2.11** (MIT, `vendor/`) con demo de
aceptación (`make demo_flecs`): entidades, query por tipo, ChildOf, tick,
iteración estable, 2M iteraciones en 0.01 s. La implementación propia de
`src/` sigue siendo el módulo vivo; `CREDITS.md` (raíz) indexa la atribución.
