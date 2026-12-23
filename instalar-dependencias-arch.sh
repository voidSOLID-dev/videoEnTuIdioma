#!/usr/bin/env bash
# Dependencias para Arch Linux. No compila la aplicacion.
# whisper-cpp es el paquete oficial (con guion); la variante de AUR
# arrastra OpenVINO. translate-shell sustituye a Argos Translate,
# que arrastra PyTorch y no cabe en el /tmp en RAM de la Dell.
set -eu

sudo pacman -S --needed base-devel cmake qt6-base qt6-declarative yt-dlp ffmpeg curl python-pipx translate-shell unzip whisper-cpp

pipx install --force edge-tts
pipx ensurepath
cat <<'EOF'

Comprueba al final:
  yt-dlp --version
  ffmpeg -version
  whisper-cli --help
  edge-tts --version
  trans -b en:es "hello"
EOF
