# Máquina de Ansmoun (referencia para compilar ProtoLab)

Copias locales: `~/proyectos/Protolab` (actualizar solo con `git fetch origin <rama>` + `git pull origin <rama>`).

## raylib
- Carpeta descargada: `/home/ansmoun/Descargas/raylib`
- `raylib.h`: `/home/ansmoun/Descargas/raylib/src/raylib.h` (también en `build/raylib/include/`)
- `libraylib.a`: **`/home/ansmoun/Descargas/raylib/src/libraylib.a`**
- Todos los Makefiles esperan en `RAYLIB_HOME` la carpeta que contiene
  `raylib.h` + `libraylib.a`, o sea:
  `make RAYLIB_HOME=/home/ansmoun/Descargas/raylib/src`

## Hardware / entorno
- GPU: Intel HD Graphics 2000 (Sandy Bridge, OpenGL 3.3 Core, Mesa).
- Display: 1024x600 físico, ventana 1280x800 (MSAA x4 activo).
- Escritorio: i3 **sin audio configurado** → `InitAudioDevice` (ALSA) puede
  tardar varios segundos o fallar; por eso el audio arranca en un hilo
  aparte y los juegos nunca se bloquean por él.

## Compilar y probar (fps)
```
cd ~/proyectos/Protolab/prototipos/fps
make test && make asan
make RAYLIB_HOME=/home/ansmoun/Descargas/raylib/src
./build/fps_demo
```

## Compilar y probar (pong)
```
cd ~/proyectos/Protolab/prototipos/pong
make assets
make RAYLIB_HOME=/home/ansmoun/Descargas/raylib/src
make oraculo          # headless, debe salir VERDE
./build/pong2d ; ./build/pong3d
```
