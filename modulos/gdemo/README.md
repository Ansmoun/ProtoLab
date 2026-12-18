# gdemo v0.1.0

Framework de escenas compuestas para demos verticales de ProtoLab (F2 #10,
catálogo §6.10). Ejecuta escenas C99 deterministas con callbacks
`init → steps → shutdown`, modos `--auto`, `--list` y `--shot`, traza
textual y estadísticas por run. No crea ventanas ni carga assets.

## Uso

```sh
make test   # oráculo gtest + fuzz 12k
make demo   # run compuesta --auto con traza H2 + perfil headless
make shot   # captura PNG + oráculo de píxeles
make asan   # oráculo + fuzz + demos con ASan/UBSan
```

## Ejemplo

```c
#include "gdemo.h"

static int cb(GDMEvent event, uint32_t step, void *user)
{
    (void)event;
    (void)step;
    (void)user;
    return 0;
}

int main(void)
{
    GDMSceneDef def = {"demo", 2, cb, 0};
    int rc;
    GDM_Init();
    if (GDM_AddScene(&def) != GDM_OK) return 2;
    rc = GDM_Run();
    GDM_Shutdown();
    return rc;
}
```

Compilación desde la raíz del módulo:

```sh
cc -std=c99 -Wall -Wextra -O2 -Isrc example.c src/gdemo_core.c -o example
./example
```

## Contrato

- Hasta 8 escenas y 64 steps por escena; nombres truncados a 31 chars y
  duplicados rechazados por esa forma truncada.
- Callbacks reciben `(event, step, user)`; un callback nulo es no-op.
- Un error de callback detiene la run y devuelve `GDM_ERR_CALLBACK`.
- `--shot <path>` guarda el path en el núcleo; la demo lo usa para escribir
  la captura con su canvas software.
- `GDM_Profile` exporta perfil headless determinista; `--auto` lo imprime
  después de la traza.
- Límites: 8 escenas, 64 steps, path de 255 chars y traza de 16 KiB con
  truncado limpio por línea completa.

## Rendimiento

Medido 2026-12-18 con gcc -O2 y 1000 muestras por operación:

- Run compuesta de 8 escenas × 64 steps con callback no-op:
  **0.034052 ms ≤ 0.20 ms**.
- `GDM_List` de 8 escenas: **0.000645 ms ≤ 0.02 ms**.

Los mismos límites duros están en el oráculo `GT_Budget`.

## Demo y evidencia

`make shot` ejecuta dos pasadas idénticas (H2), escribe
`demo/captura_final.png` (160×120) y verifica pixeles exactos con
`tests/pixel_oracle.py`. La traza golden está en
`tests/golden/traza_v1.txt`; la corrida completa está en
`tests/ultima_corrida.log`.

## Límites conocidos y no-objetivos

- No dibuja ni gestiona ventanas por sí mismo; la demo inyecta un canvas.
- No ejecuta escenas concurrentes ni reordena por prioridad.
- No persiste trazas ni perfiles entre sesiones; el perfil headless es por run.
- Referencias y descartes: `docs/REFERENCIAS.md`; contrato completo:
  `docs/DISENO.md`.
