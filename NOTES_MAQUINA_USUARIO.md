# NOTES — Máquina del Usuario (Ansmoun)

Fecha: 2026-12-23.
Fuente: datos proporcionados directamente por el usuario.

## Sistema Operativo

| Campo | Valor |
|-------|-------|
| OS | Void Linux |
| Kernel | No especificado |
| Arquitectura | No especificada (probablemente x86_64) |

## Hardware

| Campo | Valor |
|-------|-------|
| CPU | Intel Celeron 847 |
| Núcleos | 2 (dual-core, sin hyperthreading) |
| RAM total | 2 GB |
| GPU | No especificado |
| Disco | No especificado |

## Compiladores

| Compilador | Versión |
|------------|---------|
| gcc | No especificado (Void Linux typically ships gcc 13+ or 14+) |
| g++ | No especificado |
| clang | No especificado |

## Rutas en tu máquina (de MAQUINA-ANSMOUN.md)

| Recurso | Ruta |
|---------|------|
| Repositorios | `/home/ansmoun/proyectos/<Repo>` |
| ProtoLab local | `/home/ansmoun/proyectos/Protolab` |
| open-aurum local | `/home/ansmoun/proyectos/open-aurum` |
| raylib | `/home/ansmoun/Descargas/raylib/src/` |
| RAYLIB_HOME (ProtoLab) | `/home/ansmoun/Descargas/raylib/src` |

## Comandos de build en tu máquina

```bash
# Actualizar + compilar + ejecutar open-aurum:
cd /home/ansmoun/proyectos/open-aurum && ./build.sh

# ProtoLab (pong):
cd /home/ansmoun/proyectos/Protolab/prototypes/pong
git pull
make RAYLIB_HOME=/home/ansmoun/Descargas/raylib/src build/pong2d build/pong3d
./build/pong2d
./build/pong3d
```

## Nota de Compilación

### Librerías vendorizadas — compile una sola vez

Las librerías vendorizadas (ufbx, cgltf, AssetKit, ozz, Cal3D, Jolt) se
compilan UNA SOLA VEZ. Los builds incrementales solo recompilan lo que
cambia. No es un riesgo — es un coste puntual del primer build.

### Módulos C++ — build inicial

| Librería | Lenguaje | Tamaño build inicial | Tiempo aprox (Celeron 847, 2GB RAM) |
|----------|----------|---------------------|-------------------------------------|
| ozz-animation | C++17 | ~232K (.a) | 2-5 min |
| Cal3D | C++11 | ~5.0M (.a) | 5-15 min |
| AssetKit | C | ~2.2M (.so) | 3-10 min |
| Jolt/joltc | C++ | ~25M (.a) + 2.6M (.so) | 10-30 min |
| ufbx | C | ~1.1M | 1-3 min |

### Comando de build recomendado (primer build)

En tu máquina (2GB RAM, Celeron 847), usa `-j1` para evitar picos de
memoria durante el build inicial:

```bash
# Build inicial de librerías vendorizadas (una sola vez):
cd /home/ansmoun/proyectos/Protolab/modules/ganim
make -j1  # ozz + Cal3D

cd /home/ansmoun/proyectos/Protolab/modules/gassets
make -j1  # AssetKit + cgltf

cd /home/ansmoun/proyectos/Protolab/modules/gmesh
make -j1  # ufbx

cd /home/ansmoun/proyectos/Protolab/modules/gphys
make -j1  # Jolt/joltc
```

Después de este build inicial, los builds incrementales son rápidos
(solo recompilan archivos modificados).

## Notas

- Tu máquina es considerablemente más lenta que el sandbox (Intel Xeon Platinum 8581C, 5.9GB RAM).
- Con 2GB RAM y Celeron 847, los builds de C++ (ozz, Cal3D) pueden ser lentos.
- Tienes GPU según MAQUINA-ANSMOUN.md ("En el PC con GPU los LDFLAGS default..."), pero el modelo no está especificado.
- Void Linux usa el gestor de paquetes xbps — los compiladores suelen ser gcc/g++ recientes.
