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
demo/demo_gphys.c      demo de 9 fases (sin ventana: la física es simulación)
tests/test_gphys.c     ORÁCULO: 51 checks (determinismo memcmp exacto incluido)
docs/MOTOR.md          fusión de los dos mundos + hallazgos de implementación
ESTADO.md              log por versión (qué / por qué / evidencia)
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

Determinismo: `GP_WorldStateEquals(a, b)` verifica que dos mundos con la
misma creación y la misma secuencia de `GP_Step` tienen el MISMO estado al
float — el contrato que el replay de gnet (15) exige.

## Compilar y verificar

```sh
make test      # oráculo: 51 checks (debe estar verde)
make demo      # demo de 8 fases; sale 0 solo si TODO pasó
make asan      # oráculo bajo ASAN+UBSAN, fugas incluidas
```

Diseño y fusión de los dos mundos: [docs/MOTOR.md](docs/MOTOR.md).

## API pública completa

El flujo principal (WorldNew → AddBody → Step → leer GP_Body → WorldFree)
está en "En 10 líneas". Resto de la superficie (referencia canónica:
`src/gphys.h`):

| Símbolo | Papel |
| --- | --- |
| `GP_RemoveBody` | retira un cuerpo (swap-remove: los ids de otros no cambian) |
| `GP_BodyCount` | cuerpos vivos en el mundo |
| `GP_LinkCount` | restricciones de distancia activas |
| `GP_Raycast` | rayo contra círculos y cajas: primer golpe con punto, normal y distancia |
