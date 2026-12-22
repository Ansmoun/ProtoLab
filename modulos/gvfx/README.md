# gvfx — módulo NUEVO (catálogo §6.10 F3 #12): efectos de gameplay como datos

Decals, trails y flashes como DATOS con edad y ttl propios, fade derivado
en la vista con fórmula canónica, compactación estable (los ids vivos no
cambian — lección texturas), sin reloj/azar/malloc tras Init (H2: la misma
secuencia de llamadas produce vistas byte a byte idénticas). Compile-out
`-DGVFX_DISABLED`.

## Uso mínimo

```c
GVFx fx;
GV_Init(&fx);
GV_Decal(&fx, pos, normal, size, 0x333333FFu, 1.0f);   /* marca de bala */
GV_Flash(&fx, pos, 1.5f, 0xFFFF88FFu, 0.4f);           /* destello */
GV_TrailPoint(&fx, 42u, pos, 1.5f);                    /* estela por entidad */
GV_Tick(&fx, 0.016f);                                  /* envejece y compacta */
GVView v;
GV_View(&fx, &v);   /* streams de solo lectura para el backend */
```

## Verificación (oráculo F0, `make test`)

- `test_gvfx_f0` (gtest): 1104 checks, 0 fallos — fade con fórmula
  canónica repetida por el oráculo (flash cuadrática), expiración en el
  borde cerrado edad == ttl, rechazos -1 SIN efecto parcial (digest de
  la vista idéntico), compactación estable con orden preservado, anillo
  FIFO del trail (el más viejo muere y es el más tenue), techos exactos
  (1024/64/64), gemelos H2 memcmp, golden del digest
  (gvfx_digest_v1.txt), fuzz 20k con modelo espejo por iteración,
  presupuestos GT_Budget.
- `test_gvfx_ghost`: compile-out `-DGVFX_DISABLED`, 6 checks.
- Demo headless `make f0demo`: impact zone, fade visible, expiración
  estable, trail FIFO, determinismo ×2, presupuesto. 6/6 fases.
- ASan+UBSan limpio en los 3 binarios.

## Presupuesto (GT_Budget, gcc -O2, 2026-12-18)

Tick casa llena (1024 decals + 64 trails × 32 pts + 64 flashes) =
0.0016 ms ≤ 0.05; View casa llena = 0.0051 ms ≤ 0.10; Decal ×1024 =
0.0037 ms ≤ 0.10. ×4 bajo sanitizers documentado. Fecha y número exacto
en ESTADO.md y ../../test/gvfx/ultima_corrida.log.

## Pooling observable

`GVFx` expone `decalHighWater`, `flashHighWater` y `trailHighWater`:
máximo histórico de ocupantes de cada pool fijo. `GV_Clear` los conserva;
solo `GV_Init` los reinicia. El oráculo verifica reutilización sin malloc
y persistencia tras expirar (`make test`, `make asan`).
