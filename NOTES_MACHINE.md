# NOTES — Resumen de Máquina (Sandbox)

Fecha: 2026-12-23.

## Sistema Operativo

| Campo | Valor |
|-------|-------|
| OS | Debian GNU/Linux 13 (trixie) |
| Kernel | 6.18.62 |
| Arquitectura | x86_64 |
| Hostname | ff8b367c-f7e0-4e0c-affc-39d16db2444e |

## Hardware

| Campo | Valor |
|-------|-------|
| CPU | Intel Xeon Platinum 8581C @ 2.30GHz |
| Núcleos | 5 cores / 5 threads (1 thread por core) |
| RAM total | 5.9 GiB |
| RAM usable | 5.6 GiB |
| Swap | 0 B |
| GPU | No detectada (contenedor/VM sin GPU passthrough) |

## Compiladores

| Compilador | Versión |
|------------|---------|
| gcc | 14.2.0 (Debian 14.2.0-19) |
| g++ | 14.2.0 (Debian 14.2.0-19) |
| clang | No disponible |

## Disco

| Campo | Valor |
|-------|-------|
| Partición / | 968G total, 366G usado, 603G libre (38%) |
| Repo ProtoLab | 137M total |

## Tamaño del Repositorio

| Directorio | Tamaño |
|------------|--------|
| **Total** | **137M** |
| modules/ | 57M |
| prototypes/ | 24M |
| examples/ | 5.6M |
| test/ | 4.3M |
| docs/ | 648K |
| headers/ | 28K |

## Builds Generados

Directorios `build/` encontrados:

| Módulo | Binarios/Librerías |
|--------|-------------------|
| gmesh | demo_ufbx (1.1M), demo_tinyobj (40K) |
| gassets | demo_cgltf (132K), demo_assetkit (16K) |
| ganim | demo_ozz (60K), demo_cal3d (984K), demo_ganim_capi (1.1M), ganim_ozz.o (32K), ganim_cal3d.o (32K) |
| gphys | demo_jolt (24K) |

**Total builds**: ~3.5M

## Librerías Vendorizadas (tamaños)

| Librería | Ubicación | Tamaño |
|----------|-----------|--------|
| ufbx | modules/gmesh/vendor/ufbx/ | 1.4M |
| cgltf | modules/gassets/vendor/cgltf.h | 204K |
| AssetKit | modules/gassets/vendor/assetkit/ | 2.5M (.so: 2.2M) |
| ozz-animation | modules/ganim/vendor/ozz/ | 1.5M (.a: 232K) |
| Cal3D | modules/ganim/vendor/cal3d/ | 5.5M (.a: 5.0M) |
| Jolt/joltc | modules/gphys/vendor/joltc/ | ~28M (.a: 25M, .so: 2.6M) |
