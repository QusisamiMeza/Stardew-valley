#!/bin/bash
# Desinstalador de Stardew Valley: elimina lo que instala install.sh.
#   binarios -> ~/.local/bin/stardew-valley-{server,client,editor}
#   assets   -> ~/.local/share/stardew-valley (incluye los mapas creados con el editor instalado)
#   config   -> ~/.config/stardew-valley
#   build    -> build-install/ del repositorio (el build/ de desarrollo no se toca)
# No desinstala las dependencias del sistema (SDL, Qt, cmake, ...).
# Uso: bash uninstall.sh [-y]   (-y: no pide confirmación)
set -e

NAME="stardew-valley"
PREFIX="$HOME/.local"
BINARIES=(
    "$PREFIX/bin/$NAME-server"
    "$PREFIX/bin/$NAME-client"
    "$PREFIX/bin/$NAME-editor"
)
ASSETS_DIR="$PREFIX/share/$NAME"
CONFIG_DIR="$HOME/.config/$NAME"
REPO_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$REPO_DIR/build-install"

targets=()
for path in "${BINARIES[@]}" "$ASSETS_DIR" "$CONFIG_DIR" "$BUILD_DIR"; do
    if [ -e "$path" ]; then
        targets+=("$path")
    fi
done

if [ ${#targets[@]} -eq 0 ]; then
    echo "No hay nada instalado de $NAME."
    exit 0
fi

echo "Se van a eliminar:"
printf '  %s\n' "${targets[@]}"

if [ "$1" != "-y" ]; then
    read -r -p "¿Continuar? [s/N] " answer
    case "$answer" in
        [sS]*) ;;
        *) echo "Cancelado."; exit 1 ;;
    esac
fi

rm -rf -- "${targets[@]}"
echo "Desinstalación completa."
