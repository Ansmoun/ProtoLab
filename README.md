# ProtoLab — Laboratorio de módulos de Ansmoun

Repositorio único y exclusivo para **prototipos, módulos y sistemas
reutilizables** en raylib. Cada módulo vive en su propia carpeta y se
consume SOLO por su API pública.

## Estructura

```
modulos/      un directorio por módulo; sin demos ni tests dentro
examples/     demos y ejemplos, organizados por examples/<módulo>/
test/         pruebas y smoke tests, organizadas por test/<módulo>/
prototipos/   demos de integración que consumen varios módulos a la vez
docs/         documentación global, incluido REGISTRO-MODULOS.md
```

## Módulos (48)

audio · camera · deform · ganchos · ganim · garena · gassets · gbatch ·
gci · gconf · gconsole · gdraw · geditor · gevent · ginput · gjob ·
glight · gloc · gmat · gmath · gmem · gmesh · gmotor · gnav · gnet ·
goctree · gpack · gphys · gprofile · gsave · gscene · gscript · gsprite ·
gstream · gtest · gtiles · gtime · gui · gvfx · gworld · ia · particles ·
postfx · procedural · representa3d · rlight · telemetry · texturas

El roadmap y las reglas universales viven en **Central-**
(`ordenes/ProtoLab/`): `MODULOS-PENDIENTES.md`, canal del día y órdenes.
El registro de módulos está en [docs/REGISTRO-MODULOS.md](docs/REGISTRO-MODULOS.md).
Aquí solo vive código.

## Prototipos

- **pong** — Pong Neón 2D/3D: primer test de integración real (18
  módulos en la 3D). Ver `prototipos/pong/README.md`.

## Reglas (resumen; la versión completa está en Central)

- Siempre se trabaja en `main`; un módulo = una carpeta; APIs públicas
  solo.
- Los módulos pueden llamar a otros módulos (nunca copiar su código:
  se enlazan sus núcleos como hace el Makefile del pong).
- No se salta al siguiente módulo hasta que el actual esté terminado y
  en su mejor estado posible.
- Si una técnica sirve en 2D y en 3D, mejor.
- Investigar cómo lo resuelven los motores maduros y cómo se hacía en
  épocas de hardware limitado; fusionar lo mejor de ambos mundos.
- No reinventar desde 0 ni pegar módulos ajenos enteros: analizar,
  tomar lo bueno y desechar lo malo (p. ej. fórmulas universales de
  física → llamada a librería probada, adaptada y parametrizada).
