# MOTOR — Cámara (módulo 3): qué es y cómo funciona

> Escrito ANTES de programar (método de los dos mundos, orden admin).
> Módulo ALFA nº 4 (media: lógica propia, sin infraestructura pesada).
> Mismo camino del laboratorio: el NÚCLEO decide (tomas, blends, shake,
> handheld — matemática pura, headless, determinista) y la capa raylib
> APLICA (Camera2D/Camera3D por frame).

## 1. Qué ES la cámara aquí (modelo central)

- **Toma (shot)**: una cámara virtual con nombre y transformada (2D:
  posición/zoom/rotación; 3D: posición/target/fov). Puede haber muchas
  definidas a la vez.
- **Corte y mezcla**: activar una toma hace un CORTE instantáneo o un
  BLEND parametrizado (duración + curva de easing). El motor moderno llama
  a esto virtual cameras + blending; la época lo llamaba planos.
- **Shake por trauma** (Cinemachine): el golpe añade trauma 0..1; el shake
  es proporcional a trauma² y DECAE con la tasa declarada. Determinista.
- **Handheld (navegación a mano)**: ruido parametrizado (amplitud +
  frecuencia) sumado a la toma activa — el mismo generador de ruido barato
  de la época (tablas de seno encadenadas), determinista sin RNG.
- **Por frame**: `RLC_Tick(dt)` produce la transformada FINAL de la cámara
  (toma activa × blend × shake × handheld); la capa raylib la copia a
  Camera2D/Camera3D. La cámara no sabe de raylib.

Restricción declarada: **Tick con 8 tomas definidas y blend activo
≤ 0.01 ms**, sin malloc, determinista (mismo guion → misma transformada).

## 2. Mundo moderno

- **Cinemachine (Unity)**: virtual cameras con brains; blending por curva
  entre tomas; **impulse** para shake con decaimiento; noise profiles para
  handheld. Lección: el shake es un EVENTO con energía (trauma) que decae,
  no una animación repetida; el blend entre tomas es el estado normal.
- **Unreal CameraModifiers**: ruido por curvas (FOscillator) aplicado por
  capa. Lección: handheld = ruido en la transformada, no mueve el target.

## 3. Mundo de época

- **Resident Evil (planos fijos)**: la cámara no sigue al jugador: cambia
  de PLANO por zona, con cortes secos. Lección: el corte instantáneo es una
  herramienta de dirección tan válida como el seguimiento.
- **Shakes por tabla** (arcade/consola): offsets fijos precalculados por
  impacto; amplitud según la fuerza del golpe. Lección: tabla barata,
  coste cero, se ve "a propósito".
- **Mode 7/wobble**: distorsiones de la toma como identidad visual de la
  máquina (no como realismo).

## 4. La fusión

| Capacidad | Tomado de | Por qué |
|---|---|---|
| Tomas virtuales con nombre, muchas a la vez | Cinemachine | el juego declara planos; la cámara activa es decisión de datos |
| Blend con easing parametrizable | Cinemachine | transiciones limpias; easing de la época (seno) por defecto |
| Corte instantáneo | Resident Evil | blendTime 0 = corte: la época cabe en el parámetro |
| Shake por trauma² con decaimiento | Cinemachine | proporcionalidad correcta (dos golpes suaves < uno fuerte) |
| Handheld por ruido de tablas de seno | época (tablas) + Unreal (capas) | determinista, coste ~0, amplitud/frecuencia parametrizables |
| Núcleo decide / capa raylib aplica | camino rlight/rla/rlt/rlp | testeo headless exacto y backend intercambiable |

**Descartado en v1**: secuenciales de cinemática (timeline), motes de
enfoque/DOF (es post-proceso, no cámara), rigs de colisión de cámara
(cámara que rebota con muros: requiere geometría de Físicas por API, fase
posterior), motion blur (recae en Post-proceso 18 por API).

## 5. Parametrización

- Blend: duración y easing (lineal/suave) por transición.
- Shake: tasa de decaimiento, amplitud máxima en px/unidades, ejes
  afectables.
- Handheld: amplitud y frecuencia parametrizables, ON/OFF por toma.
- 2D y 3D con el mismo núcleo de decisión (la transformada es un dato).

## 6. Límites honestos

- No sigue objetivos (follow/look-at con deadzones) en v1: el juego mueve
  la toma (RLC_MoveShot) — el follow con deadzone es fase siguiente.
- Sin colisiones de cámara; sin cinemáticas por timeline.
- El ruido handheld es determinista de tablas, no aleatorio por frame.
