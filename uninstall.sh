#!/bin/bash
# Desinstalador de Stardew Valley: elimina lo que instala install.sh.
#   binarios -> ~/.local/bin/stardew-valley-{server,client,editor}
#   assets   -> ~/.local/share/stardew-valley (incluye los mapas creados con el editor instalado)
#   config   -> ~/.config/stardew-valley
#   build    -> build-install/ del repositorio (el build/ de desarrollo no se toca)
# Opcionalmente desinstala las librerías del juego (SDL2, Qt6); nunca build-essential, cmake ni git.
#
# Uso: ./uninstall.sh [-y] [--deps]
#   -y      no pide confirmación para borrar los archivos
#   --deps  desinstala las dependencias sin preguntar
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
DEPENDENCIES=(
    libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libsdl2-mixer-dev
    qt6-base-dev
)

assume_yes=false
remove_dependencies=false
for argument in "$@"; do
    case "$argument" in
        -y) assume_yes=true ;;
        --deps) remove_dependencies=true ;;
        *) echo "Uso: $0 [-y] [--deps]" >&2; exit 2 ;;
    esac
done

# Devuelve éxito si el usuario responde "s"; cualquier otra respuesta (o EOF) es "no".
confirm() {
    local answer=""
    read -r -p "$1 [s/N] " answer || true
    case "$answer" in
        [sS]*) return 0 ;;
        *) return 1 ;;
    esac
}

remove_installed_files() {
    local targets=()
    local path
    for path in "${BINARIES[@]}" "$ASSETS_DIR" "$CONFIG_DIR" "$BUILD_DIR"; do
        if [ -e "$path" ]; then
            targets+=("$path")
        fi
    done

    if [ ${#targets[@]} -eq 0 ]; then
        echo "No hay archivos instalados de $NAME."
        return
    fi

    echo "Se van a eliminar:"
    printf '  %s\n' "${targets[@]}"
    if [ "$assume_yes" = false ] && ! confirm "¿Continuar?"; then
        echo "Cancelado."
        exit 1
    fi

    rm -rf -- "${targets[@]}"
    echo "Archivos eliminados."
}

remove_system_dependencies() {
    local installed=()
    local package
    for package in "${DEPENDENCIES[@]}"; do
        if dpkg -s "$package" > /dev/null 2>&1; then
            installed+=("$package")
        fi
    done

    if [ ${#installed[@]} -eq 0 ]; then
        return
    fi

    if [ "$remove_dependencies" = false ]; then
        if [ "$assume_yes" = true ]; then
            return
        fi
        echo
        echo "Dependencias del sistema instaladas: ${installed[*]}"
        if ! confirm "¿Desinstalar también las dependencias del sistema (SDL2, Qt6)? Pueden usarlas otros programas."; then
            return
        fi
    fi

    sudo apt remove -y "${installed[@]}"
    echo "Dependencias desinstaladas."
}

remove_installed_files
remove_system_dependencies
echo "Desinstalación completa."
