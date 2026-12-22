# ProtoLab — gphys (módulo 8: Motor de Físicas)

Motor de físicas con **coherencia manda sobre realismo**: cuerpos estáticos,
cinemáticos y dinámicos; paso fijo con acumulador y substepping (determinismo
primero); solver de impulsos secuencial parametrizable (iteraciones,
restitución, fricción); broadphase sweep-and-prune; capas y máscaras de
colisión; raycast para disparos y sensores. C99 puro, sin raylib ni
dependencias, sin malloc por tick. Reciclable = extraíble: copia la carpeta
y usa `src/gphys.h`.

```
src/gphys.h            API pública (mundo, cuerpos, step, raycast, config)
src/gphys_core.c       núcleo: integración, broadphase SAP, solver de impulsos,
                       raycast, presupuestos fijos
../../examples/gphys/demo_gphys.c      demo de 9 fases (sin ventana: la física es simulación)
../../test/gphys/test_gphys.c     ORÁCULO: 51 checks (determinismo memcmp exacto incluido)
docs/ENGINE.md          fusión de los dos mundos + hallazgos de implementación
STATUS.md              log por versión (qué / por qué / evidencia)
```

## En 10 líneas

```c
GPWorld* w = GP_WorldNew(NULL);           // presupuestos y gravedad por defecto

GPBodyDesc d = {0};
d.shape = GP_SHAPE_BOX; d.type = GP_STATIC; d.hx = 50; d.hy = 1;
GP_AddBody(w, &d);                        // el suelo

d.shape = GP_SHAPE_CIRCLE; d.type = GP_DYNAMIC; d.mass = 1;
d.hx = 0.5f; d.y = 5; d.restitution = 0.8f;
GPBody* bola = GP_AddBody(w, &d);

for (;;) GP_Step(w, GetFrameTime());      // una llamada por frame: todo dentro
// lee bola->x, bola->y, bola->grounded ...

GP_WorldFree(w);
```

Ragdoll barato: `GP_LinkAdd` une dos cuerpos con una restricción de
distancia (corrección posicional ponderada por masa + proyección de
velocidad, el patrón Verlet/PBD de la era) — cadenas, cuerdas y muñecos.
Con motor: `motorVel` anima la longitud de reposo (cabrestante, grúa,
elevador) a velocidad parametrizada, con límites unilaterales `limitMin`/
`limitMax` (0 = abierto por ese lado); a velocidad fija sube la carga
contra la gravedad y al llegar al límite aguanta (demo 10).

Determinismo: `GP_WorldStateEquals(a, b)` verifica que dos mundos con la
misma creación y la misma secuencia de `GP_Step` tienen el MISMO estado al
float — el contrato que el replay de gnet (15) exige.

## Compilar y verificar

```sh
make test      # oráculo: 78 checks (debe estar verde)
make demo      # demo de 10 fases; sale 0 solo si TODO pasó
make asan      # oráculo bajo ASAN+UBSAN, fugas incluidas
make glshot    # demo VISUAL autónoma: --shot bajo Xvfb/GL 3.3 + oráculo de
               # píxeles (la captura debe mostrar el estado de la física)
```

Diseño y fusión de los dos mundos: [docs/ENGINE.md](docs/ENGINE.md).

## Verificación opcional contra raylib real

El núcleo es headless; contra raylib de verdad (setup rlsw del cuartel,
requiere ventana: Xvfb :99), opcional:

```
make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
```

Prueba: una bola dinámica cae con gravedad y reposa sobre un suelo estático
en el estado que la física dice (y = top + radio exacto, `grounded=1`) y
PINTADA en una ventana real cae a píxel exacto donde toca. Convención del
módulo: down = -y (la gravedad por defecto es -9.8 en y).

## API pública completa

El flujo principal (WorldNew → AddBody → Step → leer GP_Body → WorldFree)
está en "En 10 líneas". Resto de la superficie (referencia canónica:
`src/gphys.h`):

| Símbolo | Papel |
| --- | --- |
| `GP_RemoveBody` | retira un cuerpo (swap-remove: los ids de otros no cambian) |
| `GP_BodyCount` | cuerpos vivos en el mundo |
| `GP_LinkCount` | restricciones de distancia activas |
| `GP_Raycast` | rayo contra círculos y cajas (giradas incluidas): primer golpe con punto, normal y distancia |
| `GPBodyDesc.angle` | rotación de la caja en radianes (0 = AABB): propiedad del cuerpo, no dinámica |
| `GP_WorldCfg` | configuración efectiva del mundo |

## Garantías (verificadas por el oráculo)

DETERMINISMO: la misma secuencia de `GP_Step` sobre dos mundos creados
igual produce el mismo estado al float (`GP_WorldStateEquals`, 65 checks,
con rotación incluida). Paso fijo con acumulador y tope de substeps (sin
espiral de la muerte). Solver de impulsos con Baumgarte: sin hundimiento
en reposo; restitución coherente. Broadphase por grid con celda
parametrizable; capas por bits (layer/mask AND mutuo). `grounded` solo
con normal "desde abajo". Raycast círculo/caja con punto, normal y
distancia del primer golpe. Cajas orientadas: círculo-vs-OBB exacto en
aristas y vértices (clamp en espacio local), caja-caja por SAT de 4 ejes,
raycast transformado al local; el camino `angle = 0` es el mismo de
siempre (bit a bit). Bola que cae sobre una rampa a 45° apoya y desliza
cuesta abajo con `grounded` en verde. Links de distancia estilo
Verlet/PBD: una cadena de 7 con latigazo sigue colgada sin estirarse
(demo 10/10). Coste: `GP_Step` de 128 cuerpos = 0.0138 ms (contrato
<= 0.20; los extents envolventes se cachean en `AddBody`). ASAN+UBSAN
limpio (U58).

## Límites honestos (v0.3)

Solo 2D, círculos y cajas (la caja gira: `angle` es propiedad del cuerpo,
para rampas/muros/pinball — NO hay velocidad angular ni respuesta de
torsión: el replay determinista de la era se paga así). Sin polígonos
convexos genéricos ni OBB 3D. Sin fricción rodante ni physique de
vehículos (curvas arcade: capa del proyecto sobre `GP_LinkAdd` y
velocidades). Sin continuo/CCD (túneles a velocidades extremas: substeps y
tamaños de cuerpo lo ATENÚAN, verificado con números en el oráculo —
regla de la ventana en docs/ENGINE.md §11; el empate del centro exacto se
resuelve por velocidad relativa, fix U76). Sin sleeping (128 cuerpos caben en el
presupuesto). Detalles: docs/ENGINE.md §6-§7.
