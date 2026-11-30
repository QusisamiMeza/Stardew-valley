#!/bin/bash
# Instalador de Stardew Valley: dependencias, compilación, tests e instalación.
#   binarios -> ~/.local/bin
#   assets   -> ~/.local/share/stardew-valley
#   config   -> ~/.config/stardew-valley
set -e

NAME="stardew-valley"
PREFIX="$HOME/.local"
ASSETS_DIR="$PREFIX/share/$NAME"
CONFIG_DIR="$HOME/.config/$NAME"
BUILD_DIR="build-install"

cd "$(dirname "$0")"

echo "==> Instalando dependencias"
sudo apt update
sudo apt install -y build-essential cmake git \
    libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libsdl2-mixer-dev \
    qt6-base-dev

echo "==> Compilando"
cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" \
    -DSTARDEW_ASSETS_DIR="$ASSETS_DIR" \
    -DSTARDEW_CONFIG_DIR="$CONFIG_DIR"
cmake --build "$BUILD_DIR" -j"$(nproc)"

echo "==> Corriendo tests"
ctest --test-dir "$BUILD_DIR" --output-on-failure

echo "==> Instalando"
cmake --install "$BUILD_DIR"

echo
echo "Instalación completa:"
echo "  binarios: $PREFIX/bin/$NAME-{server,client,editor}"
echo "  assets:   $ASSETS_DIR"
echo "  config:   $CONFIG_DIR"
case ":$PATH:" in
    *":$PREFIX/bin:"*) ;;
    *) echo "Atención: $PREFIX/bin no está en el PATH." ;;
esac
