#!/bin/sh
# diag_audio.sh — diagnostico de audio del Pong Neón (prototipos/pong).
# Mismo enfoque del fix de Musi en sus inicios: 3 caminos de prueba en orden
# de aislamiento + quick fix + diagnostico por variables de entorno.
#   1. aplay  -> ALSA directo, sin servidor de sonido
#   2. paplay -> a traves de PulseAudio/PipeWire
#   3. ./build/pong2d (miniaudio/raylib: el camino del juego)
#
# Uso:   sh tools/diag_audio.sh
#        sh tools/diag_audio.sh --fix   (reinicia el servidor y sube niveles)

cd "$(dirname "$0")/.." || exit 1
OUT="audio-diag-$(date +%Y%m%d-%H%M%S).txt"

echo "Informe: $OUT"

{
  echo "== diagnostico de audio del Pong - $(date) =="
  echo
  echo "-- servidor de sonido en ejecucion --"
  ps aux 2>/dev/null | grep -Ei 'pulse|pipewire|jackd' | grep -v grep || echo "(ninguno)"
  echo
  echo "-- variables de entorno relevantes --"
  env | grep -Ei 'PULSE|PIPEWIRE|ALSA|AUDIODRIVER|SDL_AUDIODRIVER' || echo "(ninguna)"
  echo
  echo "-- herramientas --"
  for t in aplay paplay pactl amixer fuser; do
    command -v "$t" >/dev/null 2>&1 && echo "$t: presente" || echo "$t: NO presente"
  done
  echo
  echo "-- tarjetas ALSA --"
  cat /proc/asound/cards 2>/dev/null || true
  echo
  echo "-- niveles ALSA (Master / PCM) --"
  amixer get Master 2>&1 || true
  amixer get PCM 2>&1 || true
  echo
  echo "-- PulseAudio / PipeWire --"
  if command -v pactl >/dev/null 2>&1; then
    pactl info 2>&1 || true
    echo
    pactl list short sinks 2>&1 || true
  else
    echo "pactl no esta instalado"
  fi
  echo
  echo "-- caminos de prueba --"
  if [ ! -f assets/musica.wav ]; then
    echo "(assets/musica.wav no existe: corre 'make assets' desde pong/)"
  fi
  if command -v aplay >/dev/null 2>&1 && [ -f assets/musica.wav ]; then
    echo "[1/3] ALSA directo (aplay):"
    timeout 3 aplay assets/musica.wav 2>&1 && echo "  -> OK" || echo "  -> FALLO"
  fi
  if command -v paplay >/dev/null 2>&1 && [ -f assets/musica.wav ]; then
    echo "[2/3] Pulse/PipeWire (paplay):"
    timeout 3 paplay assets/musica.wav 2>&1 && echo "  -> OK" || echo "  -> FALLO"
  fi
  echo "[3/3] motor del juego:"
  if [ -x build/pong2d ]; then
    echo "  corre './build/pong2d' y mira los TraceLog de audio; si nada suena,"
    echo "  el fallo esta entre el servidor de sonido y raylib (ver caminos 1-2)."
  else
    echo "  build/pong2d no existe: corre 'make' primero."
  fi
  echo
  echo "-- quick fix aplicado --"
  if [ "$1" = "--fix" ]; then
    command -v pulseaudio >/dev/null 2>&1 && { pulseaudio -k 2>&1; sleep 1; pulseaudio --start 2>&1; } || true
    command -v pipewire >/dev/null 2>&1 && { systemctl --user restart pipewire 2>&1 || true; } || true
    amixer set Master 100% unmute 2>&1 || true
    amixer set PCM 100% unmute 2>&1 || true
    echo "pulseaudio -k + --start y niveles a 100% (quick fix de Musi)."
  else
    echo "(usa 'sh tools/diag_audio.sh --fix' para reiniciar el servidor y subir niveles)"
  fi
} > "$OUT" 2>&1

cat "$OUT"
echo
echo "informe completo en $OUT (pegalo en el chat para seguir el diagnostico)"
