# gloc — DISEÑO (puerta 2, testamento v1.0)

Contrato verificable del módulo. El PORQUÉ vive en `docs/MOTOR.md` y
`docs/REFERENCIAS.md`; la fuente de verdad de la API es `src/gloc.h`.
Este documento se escribió ANTES de la unidad de verificación F0
(migración del oráculo y fuzz a gtest).

## API pública (headers finales — `src/gloc.h`, 24 símbolos)

- Vida: `GLC_New(const GLCConfig*) → GLCWorld*`, `GLC_Free(w)`.
- Idiomas: `GLC_LoadLanguage(w, name, buffer) → entradas | -1` (carga o
  RECARGA in situ: misma tabla de ids, recarga en caliente contada),
  `GLC_UnloadLanguage(w, name) → bool`, `GLC_HasLanguage(w, name)`.
- Activo/fallback: `GLC_SetLanguage`, `GLC_SetFallbackLanguage`,
  `GLC_Language` (NULL si el activo se descargó), `GLC_FallbackLanguage`.
- Consulta: `GLC_Text(w, key)` (cadena activo→fallback→clave misma),
  `GLC_TextOf(w, lang, key)` (directo a un idioma, sin cambiar activo).
- Formato: `GLC_Format(w, key, out, cap, args, nargs) → len | -1`
  (tokens `{0}..{9}` posicionales, un pase izquierda→derecha, token sin
  argumento INTACTO, escape `{{0}}`, truncado con techo `cap`, buffer
  DEL HOST, sin estado).
- Interning: `GLC_Intern(w, key) → id` (idempotente, estable entre
  recargas; 0xFFFFFFFF si clave/world inválidos), `GLC_TextById(w, id)`
  (NULL si no existe), `GLC_KeyById(w, id)`, `GLC_FormatById` (igual que
  Format resolviendo por id; -1 si id inexistente).
- Stats: `GLC_GetStats(w, &out)` (languages, keys internadas, entries
  del activo, misses, reloads, ignoredLines).
- Tipos: `GLCConfig{maxKeys (0=512), maxLanguages (0=8)}`.

## Estructuras de datos

- Tabla de idiomas fija (`maxLanguages`): nombre en arena + array de
  `values[maxKeys]` (punteros a la arena).
- Mapa abierto de claves internadas (2*maxKeys entradas): clave en
  arena → id estable; los ids NUNCA se reutilizan ni reordenan.
- Arena única estática (`GLC_ARENA_BYTES`): claves permanentes + valores
  por idioma (la recarga reemplaza punteros, la arena de claves no se
  toca). Sin malloc tras `GLC_New`; sin malloc por consulta.

## Máquina de estados

1. `GLC_LoadLanguage`: parsea el buffer (una pasada): `#` comentario,
   `clave = valor` con recorte de espacios, `\n` escapado, duplicado
   gana la ÚLTIMA, línea sin `=` ignorada y contada; si el idioma ya
   existe sustituye valores in situ (reloads++ si tenía entradas).
2. `GLC_SetLanguage/SetFallbackLanguage`: solo idiomas cargados (falso
   y estado intacto si no).
3. `GLC_Text/TextById/Format(ById)`: cadena activo → fallback → clave
   misma, con miss contado; la clave se resuelve CADA llamada (nada
   cachea punteros: la recarga en caliente nunca invalida a nadie).
4. `GLC_UnloadLanguage`: el idioma desaparece; si era el activo,
   `GLC_Language → NULL` (consultas caen al fallback o a la clave).

## Códigos de error

`-1` (no cabe: maxLanguages/maxKeys, o argumento inválido NULL/vacío),
`false` (Set/Has/Unload de idioma inexistente), `NULL` (Language sin
activo, KeyById/TextById inexistente, Text con clave inválida → ""),
id `0xFFFFFFFF` (Intern inválido), Format `-1` (out NULL, cap 0,
nargs negativo, id inexistente). Clave ausente: la clave MISMA
(contrato honesto, contado en misses).

## Límites

- Claves/valores dentro de la arena estática (línea kilométrica:
  ignorada sin desbordar); maxKeys/maxLanguages del cfg.
- Formato: 10 tokens posicionales (n = 0..9), args como strings del
  host; sin tipos (el consumidor formatea números con snprintf antes).

## Determinismo (contrato §4.2 verificado)

- Mismo buffer → mismos ids, mismos textos, misma foto de estado
  (gemelos memcmp en el oráculo); sin reloj, sin RNG.
- Los ids sobreviven a recargas y a cambios de idioma activo.

## Presupuesto (puerta 5, límite duro en el oráculo)

- `GLC_Text` (lookup por clave en el idioma activo) ≤ 0.02 ms por
  consulta (GT_Budget; medición publicada con fecha en README tras la
  unidad F0). El formato es por evento de texto, no por token.

## Verificación (puerta 4 de esta unidad)

- Oráculo clásico (113 checks, 7 secciones: carga/consulta, idiomas y
  fallback, ids estables con recarga en caliente, límites y defensiva,
  determinismo gemelos, formato `{n}`, formato por id) MIGRADO 1:1 a
  gtest.
- Fuzz `GT_Fuzz` 20k iteraciones LCG con modelo EXACTO: LoadLanguage
  de buffers generados (subconjunto de claves k0..k7, retorno = pares
  válidos del modelo), SetLanguage/SetFallback, Text/TextOf contra la
  cadena del modelo, Intern idempotente + TextById coherente, stats
  (languages/keys/entries) contra el modelo, golden byte a byte del
  digest final (textos de k0..k7 en los 4 idiomas hashados).
- ASan+UBSan sobre oráculo y fuzz; `make test` = ambos en un comando.
