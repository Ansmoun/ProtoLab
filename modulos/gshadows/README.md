# gshadows — mapas de sombras direccionales (F3 #11, catálogo §6.10)

Capa matemática headless de shadow maps direccionales: splits log-uniformes
de la distancia de vista, base de luz ortonormal con fallback para luz
vertical, fit del slice de cámara en espacio luz con texel snap hacia
fuera, matrices world->shadow por cascada (ortho z→[0,1]), selección de
cascada con borde inferior inclusive y clamp honesto, y test de receptor
con bias (constante + pendiente). El raster del mapa de profundidad es del
backend; aquí vive toda la decisión numérica. Núcleo C99 sin raylib, cero
malloc, sin reloj ni azar propios.

## Uso

```c
GSH_Config c = {0};
c.dir[0] = 0.35f; c.dir[1] = -0.9f; c.dir[2] = 0.25f;
/* esquinas: 0-3 near, 4-7 far del frustum de cámara en mundo */
for (int k = 0; k < 4; ++k) {
    c.esquinas[k][2] = -0.5f;      /* near */
    c.esquinas[k + 4][2] = -250.0f;/* far  */
}
c.cerca = 0.5f; c.lejos = 250.0f;
c.cascadas = 3; c.mapa = 1024; c.lambda = 0.65f;
c.bias_const = 0.0015f; c.bias_slope = 1.0f;

GSH_Resultado r;
GSH_Calcular(&c, &r);                    /* splits, matrices, texel */
uint32_t i = GSH_CascadaDe(&r, z_vista); /* borde inferior inclusive */
float uvz[3];
GSH_Coord(&r, i, p_mundo, uvz);          /* uvz en [0,1]³ */
int sombra = GSH_EnSombra(&c, z_mapa, uvz[2], pendiente);
```

Errores como valores: `GSH_OK / GSH_ERR_ARGS / GSH_ERR_LLENO`
(`GSH_ResultStr`). `mapa = 0` usa el default 1024. Cascadas 2..3
(`GSH_MAX_CASCADAS`); `lambda` 0 = uniformes, 1 = logarítmicos puros.

## Verificación

- `make test`: oráculo gtest 164 checks (splits contra modelo espejo con
  lambda 0/0.75/1, base ortonormal con fallback para luz vertical,
  contención uv∈[0,1] de las 8 esquinas de cada slice, total = proj×vista
  contra multiplicación manual, borde inferior inclusive y clamp honesto,
  coplanar = iluminado con frontera de bias exacta, args honestos) +
  fuzz 20k con modelo espejo (splits, ortonormalidad, contención,
  monotonicidad de selección) + golden de traza SIN timings
  (tests/golden/gshadows_f0_trace.golden, 3 corridas idénticas e idéntico
  bajo ASan/UBSan).
- `make asan`: lo mismo bajo ASan+UBSan (0 errores).
- `make demo`: demo headless 6/6 fases EXIT 0 (tabla de cascadas con
  texel por cascada incluida en la salida).
- Presupuestos (GT_Budget, gcc -O2, medidos 2026-12-18): GSH_Calcular
  ≤ 0.05 ms; CascadaDe+Coord ≤ 0.002 ms. Holgura ASan ×10.
- Evidencia: tests/ultima_corrida.log.
