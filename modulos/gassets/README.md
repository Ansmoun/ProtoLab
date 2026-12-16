# gassets — módulo 28: Pipeline de recursos (P-02 v0.1)

El ESTADO PURO del pipeline de recursos: ids estables internados por
nombre, versiones por publish, manifiesto EXPLÍCITO de dependencias con
propagación sucia transitiva y máquina de recarga con consumo en orden
determinista. El HOST detecta el cambio (mtime, montaje GPK, red) y
llama `GA_Publish`: aquí solo estado, sin I/O ni relojes. C99 puro,
cero malloc tras `Init` (arena de bytes de 256 KB).

## Uso mínimo

```c
#include "gassets.h"

GA_Init(&(GAConfig){ 0, 0 });

int atlas = GA_Id("atlas.pak");          /* id estable, internado */
int tex   = GA_Id("tex/hero.png");
GA_Depend(tex, atlas);                    /* manifiesto explícito */

GA_Publish(atlas, bytes, size);           /* v1; tex queda SUCIA */
if (GA_IsDirty(tex)) { ...reconstruir...; }

GA_DrainReloads(mi_callback, &user);      /* consume en orden de id */
```

## Contrato del motor

- **Id estable**: `GA_Id` interna el nombre (id corto estable toda la
  sesión); `GA_Find` consulta SIN registrar.
- **Versiones**: cada publish sube la versión del asset; el consumidor
  compara la versión que retuvo con `GA_Version`.
- **Dependencias**: `GA_Depend(dependiente, causa)` — arista
  idempotente, anti-ciclo verificado al vuelo. Publicar la causa deja
  SUCIO al dependiente, TRANSITIVAMENTE (mat ← tex ← atlas).
- **Recarga determinista**: `GA_DrainReloads` consume los sucios en
  ORDEN DE ID (no en orden de suciedad) con callback opcional;
  contador de recargas por asset.
- **Bytes**: `GA_Publish` copia a la arena interna; `GA_Bytes` devuelve
  los vigentes + tamaño.

## Verificación

- Oráculo: `make test` — 42 checks (ids estables, versiones, bytes
  copiados, propagación transitiva, anti-ciclo, idempotencia, consumo
  en orden de id, mundos gemelos memcmp, FULL/ARG/NOT_FOUND, defectos
  1024 assets / 4096 aristas / arena 256 KB). ASAN+UBSAN limpio.
- Golden: `make golden` — captura de la demo byte a byte.
- Demo: `make demo` — 4 fases (manifiesto, carga inicial en orden,
  mod que pisa el atlas con propagación sucia, gemelos memcmp).
- Coste medido: ciclo publish+propagar+consumir de 1000 assets en
  cadena de dependencias = 0.004 ms (contrato ≤ 0.05 ms).

## Dependencias

NINGUNA en v0.1. v0.2 anotada: I/O de ficheros, montaje de contenedores
GPK (gpack, módulo 25) y detección de cambios por mtime — como HOST de
este estado puro. Consumidor natural de gevent para avisar recargas.

## Documentación

- `docs/MOTOR.md` — dos mundos (WAD/PK3/GRP con búsqueda por nombre
  ficha X20 × UIDs/manifiestos Godot-Unity-Unreal ficha G2), fusión,
  descartes y coste declarado.
