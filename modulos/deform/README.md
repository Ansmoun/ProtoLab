# deform/ — Módulo 19: Deformación de mallas y materiales

Que una chapa se abolle y QUIEDA abollada, que una goma se hunda y
VUELVA: el material se declara con parámetros y el núcleo decide la
respuesta de los vértices.

## Qué hay

```
deform/
  Makefile            test | ghost | demo | shot | clean
  src/rldf.h          API pública (compile-out -DRLDF_DISABLED)
  src/rldf_core.c     núcleo: material + impacto + elástico/plástico
  src/rldf_raylib.h   capa fina de DIBUJO (wireframe de la malla viva)
  demo/demo.c         "la chapa": clic = abolladura, 1/2/3 material
  tests/test_core.c   oráculo determinista (18 checks con números)
  tests/ghost.c       compile-out
  docs/MOTOR.md       método de los dos mundos (ANTES de programar)
  docs/API.md         referencia de la API
  docs/ROADMAP.md     qué falta (PBD, viento/tejidos, morphs)
  ESTADO.md           unidades cerradas con evidencia
```

## Uso mínimo

```c
RLDF_Init(1);
RLDF_Material metal = RLDF_Metal();          // o declara el tuyo
int malla = RLDF_AddMesh(vertices, nVerts, &metal);
// al golpear (punto/fuerza/radio llegan como DATO):
RLDF_Impact(malla, punto, dir, fuerza, radio);
// por frame:
RLDF_Tick(dt);                // la parte elástica vuelve, la plástica queda
const float *v = RLDF_GetVertices(malla, &n);   // buffer vivo
RLDF_Shutdown();
```

## Verificar

```bash
make test    # 18/18: abolladura persiste, goma vuelve, falloff exacto,
             #        squash sqrt(2), determinismo, presupuesto, límites
make ghost   # compila fuera con -DRLDF_DISABLED
make demo    # "la chapa" en raylib real (o STUB=1 headless)
```

## Parámetros (nada de todo-o-nada)

- Material = 4 escalares: `stiffness`, `recovery`, `plasticity`, `damping`.
- Tres surface types de fábrica: Metal (abolladura queda), Rubber (vuelve),
  Clay (todo queda) — y cualquiera propio.
- Impacto paramétrico: fuerza y radio del falloff (kernel 1-t²).
- Calidad 0-3: submuestreo del kernel (paso 1/2/4 vértices con herencia
  suave al vecino). q0: 0.00161 ms, q3: 0.00284 ms (1024 vértices).
- Presupuesto: impacto + Tick sobre 1024 vértices = 0.00284 ms (límite 0.05).

## Dependencias de otros módulos (por API pública)

- **Telemetría (14)**: la demo se mide (scope `rldf_impact`, `rldf_tick`).
- **Cámara (3)**: trauma en cada golpe (`RLC_Trauma`) — por API.
- **Físicas (8) — NO EXISTE AÚN**: el impacto llega como dato; cuando
  exista, el consumidor hace de puente (MOTOR.md §5).
