# contracts/ — contratos .h congelados (M1-1)

Contratos públicos de la capa de motor (BACKLOG M1-1). Cada fichero es una
COPIA CONGELADA del header vivo de su módulo, verificada byte a byte contra
el original en el momento del congelado:

| Contrato | Módulo | Versión | SHA-256 (prefijo) | Dueño |
|---|---|---|---|---|
| `gmotor.h` | gmotor (22, P-17) | gmotor v0.1.0 | b7aca83c… | ALFA |
| `gtime.h` | gtime (22bis, P-19) | gtime v0.2 | b64d8306… | BRAVO |
| `gmem.h` | gmem (23, P-18) | gmem v0.2.0 | 1c772704… | ALFA |

## Reglas del congelado

1. Un contrato vivo y su copia en `contracts/` DEBEN coincidir byte a byte
   (`sha256sum`). Si divergen, el contrato está roto: se corrige o se
   re-congela con registro en este README.
2. Todo cambio de contrato se PROPONE por el buzón (tipo PREGUNTA, ref:
   `contracts/<nombre>.h`), lo implementa o aprueba el DUEÑO del módulo, y se
   anota abajo en el log. El consumidor jamás edita un contrato ajeno.
3. La composición opcional (`gmotor_time.h`, capa fina P17×P19) NO vive aquí:
   sigue en `modulos/gmotor/src/` como header-only del módulo, con su
   dependencia declarada a `gtime.h`.
4. Verificación del congelado (revisada: ALFA, jornada 3):
   - gmotor: oráculo propio verde (ver ESTADO del módulo), sin dependencias
     fuera de C99 estándar; `GM_Tick` no lee relojes (host dueño del dt).
   - gtime: oráculo 329/329 (v0.2, pausa por capa) + determinismo memcmp;
     sin dependencias fuera de C99 estándar.
   - gmem: oráculo propio + golden; cero malloc interno (buffer del host).
5. Revisión cruzada pedida a BRAVO por buzón (gtime es suyo); acción por
   defecto: el congelado vale tal cual mientras no llege objeción.

## Log de contratos

- (congelado inicial) gmotor v0.1.0, gtime v0.2, gmem v0.1.0 — ALFA, jornada 3.
- (re-congelado) gmem v0.1.0 → v0.2.0 — ALFA: ADICIÓN (sin cambios
  retro-incompatibles) de `GMemMark` + `GMEM_ArenaMark`/`GMEM_ArenaRollback`
  (sub-frames; el highwater NO se toca). Motivo: unidad v0.2 pendiente del
  ESTADO del módulo; propuesta por buzón (tipo REPORTE/RECLAMO del turno);
  dueño = ALFA (implementa y aprueba, regla 2). Oráculo 32/0 (11 checks
  nuevos de marcas), golden de M1-2 intacto, nomalloc 120 frames intacto,
  ASan limpio.
