# nogame — el motor vive sin assets (M1-4/G3)

Demo mínima sobre la fachada **gmotor** (P-17): arranca y muestra una demo
interna 100% procedural en un directorio SIN ningún asset — sin .pak, sin
texturas, sin fuentes (usa la fuente por defecto embebida de raylib), sin
sonidos. Espejo del `nogame.lua` de LÖVE (fichas L1/L12 del rescate).

```sh
make                 # build/nogame
./build/nogame       # demo en vivo
make shot            # captura headless determinista (120 frames, dt fijo)
```

## Oráculo (headless, sin GPU real; Xvfb del cuartel)

```sh
make shot                    # -> /tmp/nogame.png + línea de estado
./build/nogame --shot /tmp/nogame2.png --frames 120
cmp /tmp/nogame.png /tmp/nogame2.png   # DETERMINISTA: idénticos byte a byte
```

Dos corridas con los mismos `--frames` producen captura y línea de estado
idénticas: la semilla es fija (espiral dorada, cero aleatoriedad sin
sembrar) y el dt de captura es sintético 1/60 vía reloj inyectado a
`GM_Run`-style Tick/Draw del host.

Regla G3 demostrada: el binario corre desde un directorio vacío (sin
.pak) — el motor no pide nada del disco salvo la ventana.
