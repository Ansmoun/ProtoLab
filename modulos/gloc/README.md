# ProtoLab — gloc (módulo 23: Localización, P-20)

Tablas de texto por idioma con **recarga en caliente**. C99 puro, sin raylib,
sin malloc por consulta. DETERMINISTA: las claves se internan en ids estables
y el texto se consulta CADA frame (por clave o por id) — nunca se guardan
punteros, así la recarga no invalida a nadie (contrato RPG Maker: `$data` se
relee, los consumidores no).

```
src/gloc.h           API pública (carga/recarga, idiomas, fallback, ids, stats)
src/gloc_core.c      núcleo: internado de claves (FNV-1a + abierto), parser
                     key=value, recarga in situ, arena única
demo/demo_gloc.c     demo de 7 fases (sin ventana)
tests/test_gloc.c    ORÁCULO: 73 checks (determinismo y límites incluidos)
docs/MOTOR.md        modelos de referencia + hallazgos
ESTADO.md            log por versión
```

## En 10 líneas

```c
GLCWorld* w = GLC_New(NULL);
GLC_LoadLanguage(w, "es", buffer_es);   // key = valor, # comentarios
GLC_LoadLanguage(w, "en", buffer_en);
GLC_SetLanguage(w, "es");
GLC_SetFallbackLanguage(w, "en");

for (;;) {                              // por frame
    const char* t = GLC_Text(w, "menu.start");   // activo -> fallback -> clave
    /* recarga en caliente: el editor llama GLC_LoadLanguage con el MISMO
       nombre — los ids no cambian y nadie guarda punteros */
}
GLC_Free(w);
```

Formato: `clave = valor` por línea (UTF-8, espacios recortados, `\n`
escapado, `#`/`;` comentarios); duplicado dentro del buffer: gana el último.

## Compilar y verificar

```sh
make test      # oráculo: 73 checks
make demo      # 7 fases; sale 0 solo si TODO pasó
make asan      # oráculo bajo ASAN+UBSAN
```
