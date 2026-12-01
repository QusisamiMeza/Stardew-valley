#!/bin/bash
set -e
set -o pipefail

# Elimina lo que instala install.sh.
#   binarios -> ~/.local/bin/stardew-valley-{server,client,editor}
#   assets   -> ~/.local/share/stardew-valley (incluye los mapas creados con el editor instalado)
#   config   -> ~/.config/stardew-valley
#   build    -> build-install/ del repositorio (el build/ de desarrollo no se toca)
# Opcionalmente desinstala las librerías del juego (SDL2, Qt6); nunca build-essential, cmake ni git.
#
# Uso: ./uninstall.sh [-y] [--deps]
#   -y      no pide confirmación para borrar los archivos
#   --deps  desinstala las dependencias sin preguntar

# =============================================
#                 Color codes
# =============================================

GREEN='\033[0;32m'
BLUE='\033[94m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
NC='\033[0m'  # No color

# =============================================
#                  Config
# =============================================

GAME_NAME="stardew-valley"
REPO_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$REPO_DIR/build-install"
PREFIX="$HOME/.local"
BIN_DIR="$PREFIX/bin"
DATA_DIR="$PREFIX/share/$GAME_NAME"
CONFIG_DIR="$HOME/.config/$GAME_NAME"
BINARIES=(
    "$BIN_DIR/$GAME_NAME-server"
    "$BIN_DIR/$GAME_NAME-client"
    "$BIN_DIR/$GAME_NAME-editor"
)
DEPENDENCIES=(
    libsdl2-dev
    libsdl2-image-dev
    libsdl2-ttf-dev
    libsdl2-mixer-dev
    qt6-base-dev
    qt6-multimedia-dev
)

# =============================================
#                  Helpers
# =============================================

print_step() { echo -e "\n${BLUE}==> $1${NC}"; }
print_ok()   { echo -e "${GREEN}[OK] $1${NC}"; }
print_warn() { echo -e "${YELLOW}[WARN] $1${NC}"; }
die()        { echo -e "${RED}[ERROR] $1${NC}" >&2; exit 1; }

# El juego está instalado en el home del usuario; solo apt necesita sudo.
reject_root() {
    if [[ $EUID -eq 0 ]]; then
        die "No ejecutes el desinstalador como root: buscaría la instalación en /root. Ejecutalo con: ./uninstall.sh"
    fi
}

# Devuelve éxito si el usuario responde "s"; cualquier otra respuesta (o EOF) es "no".
confirm() {
    local answer=""
    read -r -p "$1 [s/N] " answer || true
    case "$answer" in
        [sS]*) return 0 ;;
        *) return 1 ;;
    esac
}

# =============================================
#               Argumentos
# =============================================

assume_yes=false
remove_dependencies=false
for argument in "$@"; do
    case "$argument" in
        -y) assume_yes=true ;;
        --deps) remove_dependencies=true ;;
        *) die "Argumento inválido: $argument. Uso: $0 [-y] [--deps]" ;;
    esac
done

# =============================================
#               Verificaciones
# =============================================

reject_root

echo -e "${BLUE}"
echo "  ╔═══════════════════════════════════════════════╗"
echo "  ║         Stardew Valley — Uninstaller          ║"
echo "  ╚═══════════════════════════════════════════════╝"
echo -e "${NC}"

# =============================================
#       Eliminar archivos instalados
# =============================================

print_step "Buscando archivos instalados..."

targets=()
for path in "${BINARIES[@]}" "$DATA_DIR" "$CONFIG_DIR" "$BUILD_DIR"; do
    if [[ -e "$path" ]]; then
        targets+=("$path")
    fi
done

if [[ ${#targets[@]} -eq 0 ]]; then
    print_warn "No hay archivos instalados de $GAME_NAME."
    STR_FILES="Archivos      → no había nada instalado"
else
    echo "Se van a eliminar:"
    printf '  %s\n' "${targets[@]}"
    if [[ "$assume_yes" = false ]] && ! confirm "¿Continuar?"; then
        die "Cancelado: no se eliminó nada."
    fi

    rm -rf -- "${targets[@]}"
    print_ok "Archivos eliminados"
    STR_FILES="Archivos      → ${#targets[@]} rutas eliminadas"
fi

# =============================================
#     Desinstalar dependencias del sistema
# =============================================

print_step "Buscando dependencias del sistema..."

installed=()
for package in "${DEPENDENCIES[@]}"; do
    if dpkg -s "$package" > /dev/null 2>&1; then
        installed+=("$package")
    fi
done

if [[ ${#installed[@]} -eq 0 ]]; then
    print_ok "No hay dependencias del juego instaladas"
    STR_DEPS="Dependencias  → no estaban instaladas"
elif [[ "$remove_dependencies" = false ]] && { [[ "$assume_yes" = true ]] || \
        ! confirm "Dependencias instaladas: ${installed[*]}. ¿Desinstalarlas? Pueden usarlas otros programas."; }; then
    print_ok "Dependencias conservadas"
    STR_DEPS="Dependencias  → conservadas"
else
    sudo apt-get remove -y "${installed[@]}"
    print_ok "Dependencias desinstaladas"
    STR_DEPS="Dependencias  → desinstaladas (${#installed[@]} paquetes)"
fi

# =============================================
#               Resumen final
# =============================================

STR_TITLE="¡Desinstalación de Stardew Valley completada!"

MAX_LEN=0
for str in "$STR_TITLE" "$STR_FILES" "$STR_DEPS"; do
    if [[ ${#str} -gt $MAX_LEN ]]; then
        MAX_LEN=${#str}
    fi
done

MAX_LEN=$((MAX_LEN + 4))

BORDER=$(printf '%*s' "$MAX_LEN" '')
BORDER=${BORDER// /═}

print_row() {
    local str="$1"
    local pad=$(( MAX_LEN - ${#str} - 2 ))
    printf "║  %s%*s║\n" "$str" "$pad" ""
}

echo ""
echo -e "${GREEN}╔${BORDER}╗"
print_row "$STR_TITLE"
echo -e "╠${BORDER}╣"
print_row "$STR_FILES"
print_row "$STR_DEPS"
echo -e "╚${BORDER}╝${NC}"
echo ""
