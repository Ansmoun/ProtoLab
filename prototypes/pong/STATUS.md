# ESTADO — NeoPong / ProtoLab

## 2026-12-22 — Integración garena + gscene 3D

- `pong3d` conserva sus módulos de integración y añade `garena`, `gscene` y
  `gmath` para bola y palas procedural 3D. No carga texturas ni modelos.
- `PONG_PROCEDURAL=0` conserva el render clásico como fallback A/B.
- `make oraculo`: verde, 0 fallos.
- `make shot3d-procedural`: captura clásica, procedural y repetición;
  oráculo A/B con 4198 píxeles diferentes en bola/palas y doble render
  byte a byte idéntico.
- RLSW usa renderer software y puede invertir R/B; el oráculo registra el
  quirk sin ocultarlo.
