# gloc — REFERENCIAS (puerta 1, testamento v1.0)

Qué se estudió, qué se adopta, qué se descarta. Fichas del cuartel
(`Central-/ordenes/ProtoLab/rescate/fichas/`) + código del repo. La base
documental original vive en `docs/ENGINE.md`; este archivo la pone en el
formato de la puerta 1.

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta gloc |
|---|---|---|
| `godot/bravo-G33-translation.md` (TranslationServer: score de similitud de locale, dominios, fallback en cadena, pseudolocalización) + `bravo-G9-translation.md` (Translation como recurso, dominios con config propia) | cómo resuelve un motor moderno clave→texto por idioma | SÍ la CADENA DE CONSULTA documentada y de una sola política: activo → fallback → la clave misma, con `misses` contados (gloc simplifica el score de Godot a EXACTO: o tiene el idioma la clave o no — verificable, sin caché de comparación de locales). SÍ la tabla como DATO recargable. NO: dominios múltiples, plurales, pseudolocalización, backends polimórficos — una bolsa por idioma con presupuestos fijos (`maxLanguages`, `maxKeys`). |
| `defold/bravo-D16-configfile.md` (hash64→índice, valores como ventanas del buffer, documento congelado) | almacenamiento clave→valor sin copias | SÍ la lección de almacenamiento: tabla de entradas + arena propia; `GLC_Text` devuelve puntero DENTRO del mundo (sin copia por consulta, cero malloc en hot path). NO el hash64: gloc INTERNa claves en ids estables (`GLC_Intern` idempotente) porque el contrato de la casa es consultar por id cada frame sin guardar punteros. |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto | SÍ el corazón del diseño: los ids se internan UNA vez y sobreviven a la recarga (el mismo buffer produce los mismos ids siempre); el texto se VUELVE a pedir por id cada frame — nunca se guardan punteros, así la recarga en caliente no invalida a nadie (contrato RPG Maker documentado en gloc.h). El oráculo exige gemelos memcmp (dos mundos, misma secuencia = misma foto) y la unidad F0 añade fuzz 20k contra modelo exacto + golden del digest. |
| `verificacion/*` (práctica de la casa) | verificación entre pares | Oráculo migrado a gtest 1:1 (113 checks), fuzz `GT_Fuzz` con modelo exacto por op, golden byte a byte, presupuesto `GT_Budget` con límite duro. |

## Base vendored

Ninguna. C99 puro: parser propio (comentarios `#`, `clave = valor` con
recorte, `\n` escapado multilínea, duplicado gana la última, líneas sin
`=` ignoradas y contadas), interning propio, formato `{n}` posicional
propio (un pase, token sin argumento intacto, escape `{{0}}`).

## Práctica del repo que gloc ya sigue

- Errores como valores (retorno -1 / false / NULL / clave misma),
  presupuestos fijos en `GLC_New` (maxKeys 512, maxLanguages 8), sin
  malloc por consulta, sin reloj del sistema.
- Recarga en caliente contada (`reloads`) y distinguishada de la
  primera carga; unload que invalida el idioma activo de forma honesta
  (`GLC_Language → NULL`).
- ×gmotor: cambio de idioma en vivo DENTRO del bucle (demo commiteada).

## Qué se descarta y por qué

- **Score de similitud de locales** (G33): con fallback EXPLÍCITO del
  juego no hace falta adivinar `es_MX` desde `es`; una sola política.
- **Dominios / plurales / pseudolocalización** (G9/G33): alcance de
  herramientas de traducción, no de runtime de la era; el formato de
  tabla de la casa es una línea `clave = valor`.
- **PO/mo binario compilado**: el buffer de texto plano ES el formato
  (editable en vivo, diffable, sin toolchain); binarizarlo rompería la
  recarga en caliente por buffer.
- **Hash de claves 64** (D16): mata la iteración y el id estable entre
  recargas; interning con ids uint32 secuenciales es el contrato.

## Licencias

Sin código de terceros en el módulo. Las fichas citadas son material de
estudio del cuartel (MIT Godot, Defold License 1.0 en repos externos).
