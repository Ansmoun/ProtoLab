# ProtoLab — Laboratorio de módulos de Ansmoun

Repositorio único y exclusivo para **prototipos, módulos y sistemas
reutilizables** en raylib. Cada módulo vive en su propia carpeta y se
consume SOLO por su API pública.

## Estructura

```
modules/      un directorio por módulo; sin demos ni tests dentro
examples/     demos y ejemplos, organizados por examples/<módulo>/
test/         pruebas y smoke tests, organizadas por test/<módulo>/
prototypes/   demos de integración que consumen varios módulos a la vez
headers/      contratos públicos congelados de cabeceras
```

## Módulos (48)

audio · camera · deform · ganchos · ganim · garena · gassets · gbatch ·
gci · gconf · gconsole · gdraw · geditor · gevent · ginput · gjob ·
glight · gloc · gmat · gmath · gmem · gmesh · gmotor · gnav · gnet ·
goctree · gpack · gphys · gprofile · gsave · gscene · gscript · gsprite ·
gstream · gtest · gtiles · gtime · gui · gvfx · gworld · ia · particles ·
postfx · procedural · representa3d · rlight · telemetry · texturas

El roadmap, las reglas y la documentación operativa viven en **Central**
(`Ansmoun/Central`):

- `roadmaps/ProtoLab.md`
- `ordenes/ProtoLab/REGISTRO-MODULOS.md`
- `ordenes/ProtoLab/MAQUINA-ANSMOUN.md`
- `ordenes/ProtoLab/prompts/`

Aquí solo vive código, ejemplos, pruebas y contratos de cabeceras.

## Prototipos

- **pong** — Pong Neón 2D/3D: primer test de integración real (18
  módulos en la 3D). Ver `prototypes/pong/README.md`.

## Reglas (resumen; la versión completa está en Central)

- Las reglas de ramas y merges están en Central (`PROTOCOLO.md`); APIs
  públicas solo.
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
