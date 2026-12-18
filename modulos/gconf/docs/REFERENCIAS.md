# REFERENCIAS — gconf (pase F0, 2026-12-18, BRAVO)

Puerta 1 del testamento. El pase F0 NO reescribe el núcleo (schema como
ley + INI de la era + hot-reload con callbacks + overrides binarios para
gsave + capa TOML, 118/118 checks y demo 7/7): lo formaliza contra la
ficha del cuartel y fija los presupuestos con límite duro.

## Fichas leídas

| Ficha | Sistema | Veredicto |
|---|---|---|
| `gconf/bravo-S1-sintesis-gconf.md` | síntesis G34 (Godot) + D25 (Defold) + X15 (Xash) | BASE — contrato de configuración de proyecto ya construido en su subconjunto F0 |
| `S1` §2 (Godot G34) | cascada de orígenes | "pack explícito → PCK → project file → override.cfg" → adoptado como TRES capas de autoridad: default del schema ← override del usuario ← sesión (la cascada completa de pack/CLI/features queda para el techo) |
| `S1` §2 (Defold D25) | configfile C | "setjmp/longjmp vs Result" → adoptado Result tipado (GCResult) + conteo de líneas malas (badLines/unknown en stats, el trackeo de m_Line de Defold) |
| `S1` §3 | extras de valor | "SÍ: override por feature... NO: hot-reload en runtime (ninguno de los tres lo hace)" → gconf SÍ lo hace: hot-reload EXPLÍCITO con callbacks (el juego decide cuándo), superando a los tres motores de la ficha |
| `S1` §4 | límites | "formatos ECFG/gameinfo.txt son de Godot/Valve: definir formato propio" → INI plano propio de la era + overrides binarios propios; TOML solo como capa con parser vendor (tomlc99, MIT) |

## ADOPTA (con cita) — ya en el núcleo, verificado

1. **Schema como ley** (S1/G34: validación en frontera): "declarar es
   CREAR"; clave no declarada = GC_ERR_NOT_FOUND honesto en Set, reload
   y LoadOverrides; lectura O(1) por id.
2. **Validación en la frontera parametrizable** (S1 §2): CLAMP (satura,
   defecto de la era) o STRICT (rechaza con GC_ERR_REJECT).
3. **Hot-reload explícito con callbacks** (S1 §3: "ninguno de los tres
   lo hace en runtime" — nuestro valor añadido): GC_ReloadText (INI de
   una pasada, comentarios # y ;, conteo de saltadas) + GC_OnChange/
   OffChange con stats.changes/reloads.
4. **Persistencia fuera del módulo** (S1 §2, P-02/gsave): overrides
   binarios compactos (solo lo no-default) con roundtrip exacto; la
   atomicidad/CRC/espejo los da gsave (demo fase 5: contrato real entre
   módulos).
5. **Errores Result tipado + diagnóstico** (S1/D25): GCResult con
   códigos; badLines/unknown contados, jamás aborta el archivo entero.

## DESCARTA (y por qué)

1. **Cascada completa pack → CLI → features** (G34/D25): la línea F0 del
   roadmap es "INI + hot-reload"; la cascada con `clave.feature`, CLI
   y plugins de resolución (HTTP) queda para el techo (Cvars en vivo y
   presets).
2. **Mapa ordenado de Variant tipadas** (Godot): la ficha recomienda
   "hash→arena para strings escalares + tipos taggeados"; gconf usa
   arrays planos con id O(1) — mismo espíritu, sin malloc en frame.
3. **Formatos ECFG/gameinfo.txt/liblist.gam** (S1 §4): de Godot/Valve;
   formatos propios (INI plano + binario propio + TOML vendor MIT).
4. **watcher de sistema de archivos** (descarte ya documentado en
   MOTOR.md): el hot-reload es explícito, sin hilos ni watchers.
