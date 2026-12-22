# FEEDBACK ADMIN — prototypes/pong (prueba en máquina real)

Fecha: 2026-12-16 (~21:45 VET) · Build: main ~`99c9b0f` · Máquina: `void`
(Intel HD 2000, Mesa 26.2.6, GL 3.3).

## Pong 2D

### Bugs

1. **IA falla el saque inicial** muchas veces y en general es estúpida:
   a veces tapa bien y al momento justo se aparta.
2. **Rebote infinito en ángulos ~90°**: si la pelota pega casi
   perpendicular, rebota sin parar hasta desaparecer (ángulo degenerado
   sin normalización mínima horizontal).
3. **Powerup pala más grande**: tocarlo con un EXTREMO de la pala
   teleporta al jugador a un lado y pierde el set (colisión por bounding
   mal calculada en los extremos).

### Diseño pedido

4. **Saque**: primero al azar; después saca el perdedor del set anterior.
5. **Música**: no hay. Aplicar el mismo fix de audio de Musi en sus
   inicios (ver `github.com/Ansmoun/Musi` README: `tools/diag_audio.sh`
   de 3 caminos ALSA/Pulse-PipeWire/motor + `pulseaudio -k` como quick
   fix + diagnóstico por variables de entorno).

### Referencia de IA de Pong (tarea de la COORD — resumen técnico)

IA clásica competitiva por INTERCEPTACIÓN PREDICTIVA (no seguir la
pelota): cuando la pelota viene hacia la IA, simular su trayectoria con
reflexiones en muros hasta el plano de la pala y apuntar a ese y de
intercepción; error de reacción proporcional a velocidad y distancia
(dificultad); cuando se aleja, volver al centro con deriva lenta.
Anti-bug "se aparta en el momento justo": zona muerta (deadzone) de unas
decenas de px alrededor del objetivo para matar la oscilación, y hysteresis
en el cambio de estado. Nivel de la IA = rapidez de pala + tamaño del
error + frecuencia de re-plan. Con eso los dos bugs 1) y el "se aparta"
se corrigen de raíz.

## Pong 3D

Todo lo anterior, más:

6. **Cámara**: hoy está inclinada sobre el estadio; debe ser CENITAL
   (desde arriba). Al completarse un punto: la cámara se inclina, gira
   360° y vuelve a la posición original (cámaras de replay de punto).
7. **Estadio variable entre sets**: primero rectángulo normal; después
   formas distintas (p. ej. una Z), lados que cambian, jugar con altura
   y dimensiones — variedad que haga cada set interesante.

## Regla de verificación para quien corrija

El oráculo headless actual no cubre estos casos (lección de A-111):
agregar tests de ángulo degenerado (rebote ~90°), colisión de powerup en
extremos de pala, y trazas de cámara 3D antes de dar por cerrada cada
unidad.

---

## Ampliación 2026-12-16 (~22:15 VET) — el admin quiere un juego MÁS MADURO

Nuevas peticiones de diseño para Pong (todas prioritarias — añadir a la cola A-112):

8. **Portales** en el estadio (la pelota entra por uno y sale por otro).
9. **Más obstáculos** dentro del campo.
10. **Estadio en constante movimiento** (oscilando).
11. **Pantallas de modos de juego** y **dificultad de la IA** (menú
    completo de juego maduro, no una demo).

Nota COORD: 8–10 son puro motor (colisiones dinámicas = gphys, portales
= teletransporte con conservación de velocidad, oscilación = transform
animado por gtime). 11 es gui + gconf. Este prototipo se convierte en la
muestra VERTICAL del motor: cada feature madura un módulo y se ve en
pantalla.

---

## Resolución COORD — 2026-12-17 (rama `vibe/pong-pulido-145b7d`)

Los 11 puntos de este feedback están implementados y verificados con un
**oráculo headless nuevo** (`tools/test_oraculo.c`, `make oraculo` — núcleo
C99 puro sin raylib, 21/21 verde + ASan/UBSan limpio), tal como pide la
regla de verificación de arriba:

1. **IA del saque / "se aparta"**: reescrita por intercepción predictiva con
   reflexiones, error UNA vez por pase (hysteresis) + zona muerta por nivel.
   Causa raíz hallada y corregida: el agente RLIA orbitaba su objetivo
   (steering con arriveRadius 6 y giro limitado) y al llegar conservaba la
   última velocidad (IDLE no frena) — de ahí el "tapa bien y se aparta".
   arriveRadius 30 + deadzone: devuelve 8/8 saques a nivel DIFÍCIL (T3).
2. **Rebote ~90°**: `normalizar_bola` impone componente horizontal mínima
   (20% de la velocidad) en cada frame, también tras muros/obstáculos (T1).
3. **Powerup CRECER en extremos**: el crecimiento se difiere si la bola
   queda dentro del rectángulo nuevo (era el teleport del solver); además
   arreglado que CRECER nunca expiraba (`crecerT` no se asignaba) (T2).
4. **Saque**: primer saque al azar; después saca el perdedor del punto, y
   el perdedor del set saca el set siguiente; la bola nace en la mitad de
   quien saca (T6).
5. **Música**: loop sintetizado (`assets/musica.wav`, `make assets`) en
   RLA_BUS_MUSIC + `tools/diag_audio.sh` (3 caminos ALSA/Pulse/motor,
   `--fix` = `pulseaudio -k` + niveles, informe a fichero — enfoque Musi).
6. **Cámara 3D**: toma de juego CENITAL; al anotar, replay orbital que se
   inclina (34°) y gira 360° con `RLC_SetOrbitShot` y vuelve a la cenital.
   La decisión vive en el núcleo; trazas verificadas (T5).
7. **Estadio variable entre sets** (modo CAOS): set 1 rectángulo, luego
   forma Z, pilares y muescas laterales — cada set un campo distinto (T4).
8. **Portales**: pareja por estadio con conservación de velocidad y
   anti-reentrada 0.4 s (T4).
9. **Más obstáculos**: hasta 2 simultáneos en CAOS (antes 1).
10. **Estadio en movimiento**: muros oscilantes (`muros_tick`) y el pilar
    central del set 3 oscila ±130 px.
11. **Menú maduro**: MODO (CLASICO/CAOS) + IA FACIL/MEDIA/DIFICIL + JUGAR +
    SALIR, clicables, modo persistido en gconf/gsave. HUD con modo/set.

Binarios 2D/3D: sin cambios de API de módulos; requieren la máquina del
cuartel con raylib (`make RAYLIB_HOME=...`) — este sandbox no lo tiene.

## Resolución COORD — maduración de módulos (post-pulido)

Rama `vibe/pong-pulido-145b7d`, commits posteriores al pulido:

1. **ia (11) v0.5**: freno exponencial en IDLE (ya no conserva la última
   velocidad), `RLIA_SetPos` (teleport con vel/sep a cero; el pong lo usa en
   `PONG_NuevaPartida`: la pala derecha ya no salta tras un reset) y
   anti-órbita en SEEK (freno cuadrático dentro del radio de giro v/ω —
   causa raíz del "tapa y se aparta"). Oráculo 58+7 PASS, ghost OK.
2. **camera (3) v0.4.1**: `RLC_Go` publica la transformada al instante
   (corte seco: la toma activa; blend: la previa, que es lo que el primer
   Tick produce con e=0). Antes `Get3D` devolvía ceros hasta el primer Tick.
   46/46 core + suites intactas.
3. **audio (5) v0.4.1**: `RLA_StopBus` (para todas las voces de un bus) y
   stub compile-out completo (`RLA_VoiceAlive`/`RLA_StopBus` faltaban).
   Oráculo + fantasma verdes.
4. **IA evolutiva estilo antena ST5 (NASA)**: `PONG_SetIaGenoma` (6 genes ×
   3 niveles) + `make evoluciona` (GA headless determinista que pone cada
   candidato a jugar; fitness medido contra tasa objetivo F 0.65 / M 0.85 /
   D máx; verificación con semillas de retención). **Resultado honesto: el
   GA NO supera a las tablas horneadas** (retención difícil 0.89 vs 0.89 con
   2 y 4 semillas de train; sobreajuste hacia "devolver todo"). Las tablas
   actuales quedan VALIDADAS como óptimo local de la arquitectura; el genoma
   no se hornea y el harness queda como herramienta re-ejecutable.

## Resolución COORD — ronda 2 de feedback (jugada en máquina del admin)

1. **Arranque en partido en vez de menú**: el clic con el que se enfoca la
   ventana caía sobre JUGAR del menú. Fix: gracia de input de 0.45 s tras
   `PONG_Init`; el primer clic ya no arranca nada (T8/infra del oráculo).
2. **Portal ping-pong en CAOS**: el anti-reentrada era un timer fijo (0.4 s)
   y con bocas cercanas o bola rápida se re-armaba dentro del radio →
   A->B->A->B. Fix: tras cada teleport el portal se DESARMA y solo se
   re-arma cuando la bola se aleja de su punto de salida una distancia >=
   la separación entre bocas (seguro máximo 2.5 s). Oráculo T7.
3. **Pala "se teletransporta" al tocar la bola**: el clamp anti-cruce de
   `pala_mover` se disparaba aunque la bola YA estuviera en contacto
   (solapada), pateando la pala al borde de la bola. Fix: el anti-cruce
   solo aplica sin contacto previo; en contacto manda el solver. Oráculo T9.
4. **3D: el partido seguía durante la cinemática**: ahora el replay
   CONGELA la lógica (ni saque ni física ni obstáculos) y al terminar la
   animación continúa el saque del perdedor. Oráculo T8.
5. **Rendimiento** (CPU descartada: `PONG_Update` = 0.005 ms/frame medido):
   - 3D: fuera MSAA x4 (en HD 2000 a 1280x800 costaba la mitad del frame).
   - postfx: render target a MEDIA RESOLUCIÓN (0.5) — cada pase fullscreen
     cuesta 4x menos; look retro intacto. Override: env `PONG_FXSCALE`
     (0.25..1.0, 1.0 = como antes).
   - FPS counter siempre visible en el HUD de 2D y 3D (verde/ámbar/rojo).
   - Si aun así hay caídas: `F` apaga postfx al vuelo (se persiste).

Oráculo: VERDE 9/9 (T1-T9), ASan+UBSan limpio.

## Ronda 3 (feedback admin tras probar ronda 2)

1. **Paredes invisibles (sospecha: el cubo)** — DOS causas, ambas fijadas:
   - El obstáculo en `MURIENDO` (último segundo, parpadeo) mantenía su
     cuerpo físico VIVO hasta desaparecer: la bola rebotaba contra una
     caja que a veces ni se veía. Fix: el cuerpo se remueve al ENTRAR en
     MURIENDO; el parpadeo es solo despedida visual, ya no colisiona.
     Oráculo T10 (la bola atraviesa el obstáculo moribundo).
   - El pilar central oscilante (set de pilares) es un estático que se
     MUEVE: si su barrido alcanzaba a la bola, el solver la expulsaba de
     golpe (rebote fantasma). Fix: el pilar no avanza sobre la bola;
     espera a que salga de su barrido.
2. **El estadio cambia por PUNTO, no por partida** — al anotar (evento
   `punto`, sin victoria) se recalcula `setIdx = puntosI + puntosD` y se
   reconstruye el estadio: rectángulo -> Z -> pilares -> muescas, ciclo
   continuo dentro de la misma partida. El `setIdx` por victorias se
   conserva como semilla al iniciar cada partida. Oráculo T11.
   Verificado que ningún muro nace sobre la bola de saque (W/2±180).

Oráculo: VERDE 11/11 (T1-T11), ASan+UBSan limpio.
