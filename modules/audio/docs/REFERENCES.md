# REFERENCIAS — audio (pase F0, 2026-12-18, BRAVO)

Puerta 1 del testamento. Fichas del cuartel leídas con citas verificadas.

## Fichas leídas

| Ficha | Sistema | Veredicto |
|---|---|---|
| `handmade-hero/bravo-H1-streaming-assets.md` | streaming single-buffer (day526) | **ADOPTAR CONCEPTO**: el streaming es decisión de buffers, no del frame; audio "no tolera placeholder" — la carga va FUERA del frame |
| `love/bravo-L22-datastream.md` | interfaz Stream única (audio/Files/red) | **ADOPTAR CONTRATO**: el stream de audio habla el MISMO contrato que gassets (P-02); no se duplica interfaz |
| `audio/docs/ENGINE.md` (propio) | decisión FMOD/Wwise: volumen como grafo | BASE absorbida (buses×duck×espacial); verificar, no repetir |
| `audio/docs/ROADMAP.md` (propio) | deudas declaradas | "efectos por bus (low-pass por distancia) — exige shaders del backend": la DECISIÓN es del núcleo, no del backend |

## ADOPTA (con cita)

1. **Música dinámica por capas (ficha catálogo §1.1)** — el volumen como
   grafo ya adoptado de FMOD/Wwise se extiende a la MÚSICA: N capas
   (≤4) sobre el bus MUSIC con peso propio, cross-fade determinista por
   Tick (peso actual → objetivo a ritmo fijo por dt). La intensidad del
   juego (combate, sigilo) es un DATO que el juego escribe; el núcleo
   funde. Las voces se adscriben a capa (`RLA_PlayLayer`) y su gain
   efectivo multiplica el peso de la capa.
2. **Low-pass por distancia como DATO del núcleo** — la deuda del
   ROADMAP propio: el núcleo DECIDE el filtro (Q8: 0=off, 255=paso
   completo, función exacta de la distancia espacial ya normalizada) y
   lo publica en `RLA_Eff`; el backend lo aplica cuando GL/miniaudio lo
   permita (raylib 6 no expone filtros: el dato queda listo, igual que
   el material para RLSW). Patrón decidir/aplicar del laboratorio.
3. **Streaming fuera del frame** — H1 day526: "el audio no tolera
   placeholder, su streaming fuerza el diseño de buffers múltiples";
   "nada que pueda hacerse fuera del frame se hace dentro". La cola de
   streaming (cuántos buffers, cuándo rellenar) es política declarable;
   la lectura de OGG la hace miniaudio — no se reimplementa (MOTOR §79).

## DESCARTA (y por qué)

1. **Interfaz Stream propia del audio** — L22: "todos los productores/
   consumidores de datos (archivos, audio, red) hablan el mismo
   contrato". El stream de audio será el de gassets (F3); duplicarlo
   aquí rompe el contrato único.
2. **Mezcla de samples propia / VCAs anidados** — ya descartados en
   MOTOR (§79-81): miniaudio decodifica y mezcla; nosotros decidimos
   ganancia/pan/filtro. Re-evaluar solo si el presupuesto del Celeron
   847 obliga a mezclar en software propio.
3. **HRTF / espacialización avanzada** — gaudio3d es módulo aparte (F3
   del roadmap); audio F0 se queda en la fórmula lineal clampada ya
   testeada.

## Code-first / neon_survivor (conceptos, sin licencia detectada)

- **ADOPTA (concepto) — sintetizar SFX en el propio motor**: osciladores,
  ruido con seed, envelopes y WAV mono a 22050 Hz, generado al Init y
  guardado en buffer fijo. No se copian las rutinas Rust: `rla_synth.c`
  es C99 propio con la misma semántica de PCM determinista.
- **ADOPTA (concepto) — rate limiting por evento**: HIT/DIE/XP tienen
  cooldowns independientes para no saturar voces cuando hay enjambres.
- **DESCARTA — mezclar audio en software dentro del tick**: la mezcla y
  espacialización siguen en `rla_core.c` y el backend; el synth solo
  produce PCM, no decide buses ni gain.
