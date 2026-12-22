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

## HOST GPK (v0.2) — puente con gpack (25)

`src/gassets_gpk.h`: monta paquetes GPK1 como fuentes (último montado
gana = semántica de parche) e importa explícitamente:

```c
GPKPack *p = GPK_Mount(buf, size);
GA_GPK_RegisterSource(p);
GA_GPK_Import(atlas);        /* busca el nombre en fuentes, publica */
```

Composición SOLO por APIs públicas de ambos módulos; el núcleo de
gassets sigue sin dependencias.

## HOST de ficheros por mtime (v0.3) — hot-reload en vivo

`src/gassets_host.h`: el vigía del hot-reload. Vigila ficheros; en cada
`GA_HOST_Tick` consulta su mtime y, si cambió, lee y publica SOLO si el
contenido difiere del vigente (un touch sin cambios no genera churn).

```c
GA_HOST_Init(&hc);
GA_HOST_Watch("assets/tex/hero.png");   /* nombre de asset = path, id estable */
GA_HOST_Tick(&pub);                     /* un frame del vigía */
GA_DrainReloads(fn, user);              /* el juego consume los recargados */
```

- El reloj y la lectura son INYECTABLES (`GA_HOST_SetStatFn`,
  `GA_HOST_SetReadFn`): determinismo total en ../../test/gassets/oráculo (disco en
  memoria) y demos (reloj por "frame" del editor); por defecto
  stat()/fread() POSIX.
- Carga inicial: el primer tick que ve el fichero publica v1; la primera
  observación publica siempre (consumidores ven v1).
- Lectura fallida NO avanza el mtime visto → reintento en el siguiente
  tick; fichero borrado cuenta error y no corrompe el estado.
- Oráculo hot-reload 43/43 (edición en vivo, cero churn, dos ediciones
  en el mismo tick en orden de id, borrado/reintento, gemelos memcmp),
  ASAN+UBSAN limpio, demo S2 con golden propio (captura_hot_v1).
- Aviso por gevent: pendiente (v0.4).

## F0 (v0.4.0) — handles con refs, bundles GAB1 y carga asíncrona

Según `docs/DESIGN-F0.md`: el consumidor referencia assets por HANDLE
(GA_ERR_STALE si caducó), el mundo completo viaja en un bundle GAB1
serializable y la carga diferida se resuelve sin hilos.

```c
GAConfig cfg = {0};
GA_Init(&cfg);
int tex = GA_Id("tex_ladrillo");
GA_Handle h = GA_Acquire(tex);          /* refs++; 0 si id inexistente */
GA_Publish(tex, "PNG...", 4);           /* versión++, gen++ */
uint32_t sz; const void* b = GA_HandleBytes(h, &sz); /* NULL+STALE si el
handle es de otra gen/versión: re-adquiere */
GA_Release(h);                          /* refs-- con clamp; devuelve refs */

/* bundle: ids desordenados → bytes en orden canónico id ASC (dedupe) */
uint8_t buf[64*1024];
uint32_t n = GA_BundleSerialize(ids, nIds, buf, sizeof buf);
GA_BundleLoad(buf, n);                  /* carga atómica en 2 pasadas:
validar TODO, luego registrar→aristas→publicar con versión exacta;
causa ausente = arista omitida (política tolerante) */

GA_Request(id); GA_Fulfill(id, bytes, n); GA_Cancel(id); /* cola FIFO sin
hilos; Fulfill publica (versión++, suciedad transitiva); Cancel desencola */
```

Contratos: handle 0 jamás es válido (gen arranca en 1 al registrar);
handle adquirido ANTES del primer publish no ve bytes (NULL + GA_OK, no
STALE); un handle viejo tras publish = NULL + GA_ERR_STALE; bundle
truncado/corrupto/con sobrantes se rechaza SIN aplicar nada (atómico);
mismo orden de Fulfill = mismas versiones (determinista).

Verificación F0 (oráculo gtest `make test`, binario `test_gassets_f0`):
114 checks, 0 fallos — paleta de handles con STALE por publish, orden
canónico ASC con dedupe, roundtrip completo (serialize → Shutdown →
Init → load) idempotente byte a byte (golden `gab1_bundle_v1.bin`),
truncado cada 7 bytes rechazado sin aplicar, causa ausente tolerante,
FIFO de peticiones + determinismo ×2, fuzz 20k con modelo espejo de
refs/pending/version + golden final (`gab1_fuzz_final_v1.bin`).
Demo headless `make f0demo`: 7/7 fases DEMO_OK. ASan+UBSan limpio en
los 4 binarios (el presupuesto corre con factor ×4 bajo sanitizers: el
muro es la instrumentación, no el núcleo). Suite íntegra: 42+25+43+114.

Presupuestos medidos (2026-12-18, GT_Budget, gcc -O2, 2000 muestras):
BundleSerialize 64 assets = 0.011 ms (≤ 0.05); BundleLoad 64 assets
con Shutdown+Init = 0.045 ms (≤ 0.10); Acquire+Release = 0.0000038 ms
(≤ 0.0001).

## Documentación

- `docs/ENGINE.md` — dos mundos (WAD/PK3/GRP con búsqueda por nombre
  ficha X20 × UIDs/manifiestos Godot-Unity-Unreal ficha G2), fusión,
  descartes y coste declarado.

## Bases adoptadas (U69, 2026-12-15)

Evaluación de adopción de **miniz** (zip = contenedor .pak) y **cgltf**
(glTF = asset de autor), MIT, `vendor/`, con demo de aceptación
(`make demo_adopt`, 11/11). La implementación propia de `src/` sigue siendo
el módulo vivo; `CREDITS.md` (raíz) indexa la atribución.

## v0.3.1 — mtime con nanosegundos

El stat POSIX por defecto (`GA_HOST_Tick` sin fns inyectadas) mide el
mtime con `st_mtim` (segundos × 1e9 + nanosegundos): dos escrituras en el
mismo SEGUNDO ya se detectan — antes, un par de regeneraciones rápidas
era invisible para el vigía. Los oráculos no cambian (reloj inyectado);
lo ejercita el oráculo del visor del soldado (`modules/ganim`,
`test_ganim_solidado`, 52 checks).
