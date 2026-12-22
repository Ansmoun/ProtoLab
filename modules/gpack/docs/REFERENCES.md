# gpack — REFERENCIAS (puerta 1)

Qué se estudió, qué se adopta, qué se descarta. Fichas del cuartel
(`Central-/ordenes/ProtoLab/rescate/fichas/`) + la ficha propia del
módulo. Cero código externo: lectura-concepto, GPL jamás copiado.

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta gpack |
|---|---|---|
| `godot/bravo-G16-pck-runtime.md` | formato .pck versionado: alineación, tabla de entradas, incrustación one-file | Tabla de entradas con offsets y alineación a 16; cabecera versionada (GPK1/GPK2); la idea de paquete reproducible (orden determinista). |
| `godot/bravo-G24-file-access-pack.md` | índice en runtime: FileAccessPack como VENTANA sobre el contenedor | Zero-copy total: `GPK_Mount` no copia nada y `GPK_Data` devuelve punteros DENTRO del buffer del host (la ventana de Godot, llevada al extremo C: sin objetos ventana). |
| `godot/bravo-G36-packeddata.md` | múltiples fuentes enchufables (pck/zip/directorio), reemplazo y borrado | Descartado para v1/v2 (ver abajo): un solo paquete montado; las fuentes múltiples son trabajo de gassets, no de gpack. |
| `defold/bravo-D2-assets-empaquetado.md` | arcd v6: entradas content-addressed por hash de path, mounts con prioridad, liveupdate | El aprendizaje del hash de path se toma como INSPIRACIÓN del orden: la tabla de gpack se ordena por nombre plano (búsqueda binaria O(log n), dos builds con igual contenido = bytes idénticos). Hash-por-path y mounts con prioridad: descartados (fuera de presupuesto del módulo; el remap es de gassets). |
| `love/bravo-L11-fs-mount.md` + `love/bravo-L2-filesystem.md` | el paquete montable como filesystem; transparencia (.love = zip) | La honestidad de LÖVE: gpack NO cifra NI comprime — el paquete es inspeccionable con un editor hexagonal y la integridad vive en el checksum FNV-1a por entrada (GPK2), no en cifrado. |
| `handmade-hero/bravo-H1-streaming-assets.md` | streaming por presupuesto, memoria ownada | La disciplina de presupuesto: cero malloc por consulta tras `GPK_Mount` (el mount aloja UNA estructura de tamaño conocido); el streaming fino es de gstream, no de gpack. |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto: misma entrada → misma salida | El paquete es DETERMINISTA por contrato: mismo conjunto de archivos en cualquier orden → bytes idénticos (golden del oráculo + test_export ×2 byte a byte). El manifiesto (gexport S5) es diff-able en git. |
| `gpack/alfa-S5-gexport.md` (ficha propia del pipeline) | el paso final: paquete jugable + test de carga | `tools/gexport.sh` + `pack_tool` (pack/verify/manifest) + `../../../test/gpack/test_export.c`: fixture determinista → export ×2 idéntico → montaje → verificación por entrada (tamaño, bytes, FNV-1a almacenado == recalculado) → arranque (config por nombre, assets por prefijo). |
| `verificacion/*` (práctica de la casa) | verificación entre pares re-corriendo oráculos y goldens | Fuzz con gtest (LCG determinista, invariantes por iteración), goldens con regeneración explícita (`GT_UPDATE_GOLDEN=1`) + `cmp`, presupuesto con límite duro `GT_Budget`. |

## Qué se descarta y por qué

- **Cifrado por archivo** (Godot G46/FaEncrypted): el cifrado existe en
  el motor por encima (la ficha G46 ya lo documentó); meterlo dentro del
  formato rompe la inspeccionabilidad que LÖVE enseñó a valorar.
- **Compresión** (arcd por chunks, G45/FaCompressed): la compresión por
  entrada es trabajo de la capa de transporte o de una v3; rompería el
  zero-copy (GPK_Data tendría que descomprimir y copiar).
- **Rutas con directorios virtuales y remap** (PackedDir de G24): los
  nombres planos con ruta aplastada (`sub/x.y` → `sub_x.y`) son simples,
  ordenables y sin ambigüedad; el remap virtual pertenece a gassets.
- **Fuentes múltiples con prioridad** (G36, liveupdate de Defold): el
  montaje de varios paquetes con reemplazo es política del host
  (gassets), no del formato.
- **Deduplicación content-addressed** (arcd): en el tamaño objetivo del
  motor (PC del admin, paquete de MB) el coste del índice de hashes no
  se paga; la deduplicación real es del empaquetador externo (gbuild F5).

## Licencias

Cero código externo: implementación propia C99. Godot/Defold/LÖVE se
citaron por ficha y ruta de archivo, sin copiar fragmentos (Godot MIT;
Defold NO-EXTRACCIÓN según su ficha; LÖVE zlib — solo concepto).
