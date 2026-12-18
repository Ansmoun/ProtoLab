# ProtoLab — gfont (F3 #13, U-13)

Atlas TTF en runtime y layout UTF-8 para C99, sin dependencia de raylib en
el núcleo. `GF_Create` valida la TTF, copia los bytes y construye un atlas
alpha de 512×512 con hasta 256 glifos. `GF_LayoutUtf8`, `GF_MeasureUtf8` y
`GF_DrawUtf8` no hacen malloc, no leen reloj ni azar y no usan globals
mutables. El contexto es opaco y tiene dueño explícito.

Incluye ASCII, Latin-1 por defecto, codepoints personalizados, `\n`,
spacing, kerning legacy horizontal format 0 y fallback `.notdef`. GPOS,
shaping avanzado, RTL, ligaduras, SDF y render GPU quedan fuera de v0.1.0.
Las fuentes deben ser de confianza: la validación estructural no convierte
`stb_truetype` en un parser de fonts hostiles.

## Estructura

```
src/gfont.h                 API pública
src/gfont_core.c            validación, atlas, UTF-8, layout y draw
src/vendor/stb_truetype.h   base stb v1.28, dominio público
tests/assets/test.ttf       TTF sintética propia (5.240 bytes)
tests/test_gfont.c          oráculo gtest: 85 checks
tests/fuzz_gfont.c          fuzz LCG 12k con modelo espejo
demo/demo_gfont.c           --auto y --shot, PNG software, H2 x2
```

## Ejemplo que compila

```c
#include "gfont.h"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    FILE *f = fopen("font.ttf", "rb");
    unsigned char *data;
    long size;
    GFContext *font = NULL;
    GFGlyphPlacement glyphs[64];
    int n;
    if (!f) return 1;
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    data = malloc((size_t)size);
    if (!data || fread(data, 1, (size_t)size, f) != (size_t)size) return 1;
    fclose(f);
    if (GF_Create(&font, data, (size_t)size, 32, NULL, 0) != GF_OK) return 1;
    free(data);
    n = GF_LayoutUtf8(font, "ProtoLab \xCE\xA9", 0, GF_Ascent(font),
                      0.5f, glyphs, 64);
    printf("glifos: %d, ascent: %.2f\n", n, GF_Ascent(font));
    GF_Destroy(font);
    return n < 0;
}
```

Compilar desde este directorio:

```sh
cc -O2 -std=c99 -Wall -Wextra -Isrc ejemplo.c src/gfont_core.c -lm -o ejemplo
```

## Verificación

```sh
make test    # oráculo 85/85 + fuzz 12k
make asan    # ASan+UBSan: oráculo, fuzz y demo
make demo    # DEMO_OK 10/10
make shot    # captura + pixel_oracle PIXEL_ORACLE_OK
make log     # regenera tests/ultima_corrida.log con las corridas reales
```

Desde la raíz del repo: `make verify-solo m=gfont`.

## Presupuesto medido (2026-12-18, gcc -O2, 1000 muestras)

- `GF_LayoutUtf8` de 64 glifos: **0.000613 ms ≤ 0.05 ms**.
- `GF_DrawUtf8` de 64 glifos a 2048×128: **0.024324 ms ≤ 0.10 ms**.
- Bajo ASan/UBSan se reportan sin certificar el timing: 0.005547 ms y
  0.121047 ms; la certificación nativa sigue siendo la de arriba.

Evidencia completa: `tests/ultima_corrida.log` (2026-12-18T22:00:55Z).
Captura: `demo/captura_final.png`, verificada por
`tests/pixel_oracle.py` con 8 checks. Dos renders por proceso y dos
procesos produce la misma imagen.

## Límites honestos

- Atlas fijo de 512×512 y 256 codepoints; atlas lleno = `GF_ERR_ATLAS_FULL`.
- Solo TTF glyf; CFF/OTF se rechaza con `GF_ERR_FORMAT`.
- Kerning limitado a 512 pares legacy ordenados; GPOS se ignora.
- UTF-8 inválido se sustituye por `?` consumiendo un byte; si falta `?` se
  usa `.notdef`.
- No hay hot-reload implícito: una fuente nueva requiere Create/Destroy nuevo.
- No es parser de fonts no confiables.

Referencias y adopciones: `docs/REFERENCIAS.md`. Contrato completo:
`docs/DISENO.md`. Estado de puertas: `ESTADO.md`.
