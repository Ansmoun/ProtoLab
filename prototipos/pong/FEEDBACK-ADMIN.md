# FEEDBACK ADMIN — prototipos/pong (prueba en máquina real)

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
