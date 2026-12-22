# MOTOR — gloc: cómo localizan los motores, y qué fusionamos

## Los dos mundos

**RPG Maker / era JRPG.** Las tablas son DATOS leídos en arranque ($data con
arrays indexados) y los consumidores nunca retienen nada: piden texto por
índice/clave en el momento de dibujar. Recargar = releer el archivo: nadie
se entera. Es exactamente el contrato que hace trivial la traducción
comunitaria (que reescribe $data sin tocar el motor).

**Moderno (gettext, ICU, engines con asset DB).** Claves simbólicas
internadas, catálogos por locale, pluralización/reglas por género, fallback
por cadena de locales (es-ES → es → en). El hot reload es un evento del
pipeline de assets (Godot: `translation_removed`/rescan; Defold: mount de
colecciones).

## Qué fusionamos (y qué dejamos fuera)

1. **Claves internadas con ids estables** (moderno) + **consulta por frame**
   (RPG Maker). El id es el puente: la recarga puede reconstruir la tabla
   entera sin invalidar a nadie.
2. **Cadena de fallback activo → fallback → clave misma** (gettext), con la
   clave visible como última reserva: un texto sin traducir se VE como clave,
   no como hueco — el traductor encuentra su trabajo solo.
3. **Recarga = reemplazo in situ del idioma** (RPG Maker), contada en stats
   para que un editor sepa cuándo repintar (`reloads`).
4. **Formato plano key=value con comentarios** (estilo .properties/.ini de
   mods de la era indie): parseable por un humano en el bloc de notas, sin
   dependencias. Multilínea con `\n` escapado; duplicado: gana el último
   (comportamiento de parche: el parche pisa la base).
5. **Fuera de alcance consciente**: pluralización/ICU (los RPG de la época
   no la tenían; cuando gui/dialogo la pida, se añade sobre `GLC_TextById`),
   fuentes por locale (eso vive en texturas/gui), y detección de idioma del
   SO (cosa del host).

## Hallazgos de implementación

1. **Un arena compartida con dos vidas distintas**: claves permanentes
   (internadas, nunca se liberan) y valores por idioma (se pisotear en cada
   recarga). Los valores muertos de una recarga quedan como hole — aceptado:
   256 KB fijos, cero malloc por recarga, y el hole se reusa al primer hueco.
2. **entries cuenta claves distintas**, el retorno de `GLC_LoadLanguage`
   cuenta pares parseados: un parche con clave duplicada suma 1 a cada uno.
3. **Los tests del oráculo se clavaron en la semántica de recarga**: la
   recarga REEMPLAZA la tabla completa (una clave no re-declarada desaparece
   del idioma y cae al fallback) — es lo que un traductor espera de un
   archivo que editó, no una unión.
4. **Determinismo**: mismo buffer → mismos ids (FNV-1a sobre bytes, tabla
   abierta); dos mundos con la misma secuencia de carga/consulta producen la
   misma foto (memcmp del oráculo). El orden de la tabla de hash no se expone
   nunca (GLC_KeyById escanea, O(n) raro y solo para debug).
5. **Coste**: 512 claves cargadas, 100k consultas = 1.0 ms (10 ns por
   consulta, hash + índice); recarga completa de 512 entradas = 0.04 ms.

## Qué NO es gloc

No lee archivos (el host alimenta buffers: la recarga en caliente es
responsabilidad del editor/hotloader), no dibuja, no decide la fuente ni
maneja shaping: entrega el texto correcto del idioma correcto, ya caído en
fallback, por clave o por id estable.
