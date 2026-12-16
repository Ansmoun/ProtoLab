# geditor (P-06) — herramienta de autor de ProtoLab

Inspector de escena en vivo (contrato S5). Núcleo headless en `src/`
(schema + entidades + edición validada + undo/redo con merge
determinista); la capa Nuklear llega en la unidad 2.

- Contrato: `docs/INSPECTOR.md`
- Estado: `ESTADO.md`
- Oráculo: `make test` (84 checks + golden espejo + modo fantasma)
- Compile-out: `-DGED_DISABLED`
