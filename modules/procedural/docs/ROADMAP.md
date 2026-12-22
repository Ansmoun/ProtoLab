# ROADMAP — Generación Procedural (9)

## Cerrado

- [x] PRNG xorshift64* entero portable (misma semilla = misma secuencia).
- [x] Streams derivados por sistema (splitmix64), independientes entre sí.
- [x] Value noise entero 2D/3D + fBm por octavas con campo optimizado
      (hash por rejilla, no por píxel: 0.183 → 0.038 ms).
- [x] Mazos de Rogue parametrizados + BFS de conectividad.
- [x] Oráculo 29/29; ghost compile-out; presupuestos verificados.
- [x] Demo "el taller de mundos": mazo + terreno con UNA semilla,
      R = mundos idénticos (el determinismo a la vista), verificada por
      píxeles bajo RLSW/Xvfb (salas ~20k, pasillos ~15.6k muestras).

## Pendiente (siguientes unidades, en orden)

1. ~~**Ruido de flujo (flow noise)**~~ — **HECHO (2026-12-15)**:
   `RLPG_Fbm2Warped`/`RLPG_Fbm2WarpedField` (warpAmp/warpScale
   parametrizados; degenera en fBm plano con warpAmp 0; 64×64 4 octavas
   = 0.52 ms por-punto, ver nota de porqué en API.md). Oráculo 37/37.
2. ~~**Biomas por capas**~~ — **HECHO (2026-12-15)**:
   `RLPG_BiomeTable` + `RLPG_BiomeAt`/`RLPG_BiomeField` (agua/playa/
   pradera/bosque/desierto/roca/nieve; clima NULL = templado; 32×32 =
   0.0016 ms). Oráculo 50/50.
3. ~~**Generadores componibles sobre el mazo**~~ — **HECHO (2026-12-15)**: `RLPG_Populate` (cofres/enemigos anclados a salas, stream POR SALA vía RLPG_Stream; determinista, 0.00015 ms). Oráculo 59/59.
   por stream separado (rooms como anclas).
4. ~~**Wave Function Collapse**~~ — **HECHO (2026-12-15)**: `RLPG_WfcRun` (aristas N/E/S/W, máscaras de compatibilidad, 8 reintentos deterministas; 32×32 con 16 tiles ≈ 4.8 ms). Oráculo 68/68.
   (unidad grande; se decidió sacarla del núcleo inicial).
5. ~~**Cuevas por autómatas celulares**~~ — **HECHO (2026-12-15)**:
   `RLPG_CavesCfg`/`RLPG_CavesGen` (siembra fBm + smoothing CA estilo
   Juego de la Vida; birth/survive/steps/fbmBias/border parametrizados;
   48×48 5 pasos = 0.24 ms). Oráculo 79/79.
6. **Semillas legibles**: codificar/decodificar semilla ↔ texto ("TALLER-42")
   para compartir mundos.

## Fuera de alcance deliberado (ver ENGINE.md §4)

- Simplex/OpenSimplex (portabilidad y patentes).
- rand()/srand() de la plataforma (no determinista entre máquinas).
- Cualquier dependencia de coma flotante en el PRNG (entero puro).
