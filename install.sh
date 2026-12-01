#!/bin/bash
set -e
set -o pipefail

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

# =============================================
#                  Helpers
# =============================================

print_step() { echo -e "\n${BLUE}==> $1${NC}"; }
print_ok()   { echo -e "${GREEN}[OK] $1${NC}"; }
print_warn() { echo -e "${YELLOW}[WARN] $1${NC}"; }
die()        { echo -e "${RED}[ERROR] $1${NC}" >&2; exit 1; }

# El juego se instala en el home del usuario (~/.local, ~/.config); solo apt necesita sudo.
reject_root() {
    if [[ $EUID -eq 0 ]]; then
        die "No ejecutes el instalador como root: se instalaría en /root. Ejecutalo con: ./install.sh"
    fi
}

build_target() {
    local target="$1"
    local label="$2"
    print_step "Compilando $label..."
    cmake --build "$BUILD_DIR" --target "$target" -j"$(nproc)" || die "Falló la compilación: $label."
    print_ok "Compilado: $label"
}

install_component() {
    cmake --install "$BUILD_DIR" --component "$1" > /dev/null
}

# =============================================
#               Verificaciones
# =============================================

reject_root
command -v apt-get > /dev/null || die "Este instalador requiere una distribución basada en Debian/Ubuntu (apt-get)."

echo -e "${BLUE}"
echo "  ╔═══════════════════════════════════════════════╗"
echo "  ║          Stardew Valley — Installer           ║"
echo "  ╚═══════════════════════════════════════════════╝"
echo -e "${NC}"

# =============================================
#         Actualizar repositorios apt
# =============================================

print_step "Actualizando lista de paquetes..."
sudo apt-get update -qq || print_warn "Algunos repositorios fallaron al actualizar. Continuando de todos modos..."
print_ok "Proceso de actualización finalizado"

# =============================================
#      Instalar dependencias del sistema
# =============================================

print_step "Instalando dependencias del sistema..."

PACKAGES=(
    # Herramientas base (git: CMake descarga libSDL2pp, toml++ y googletest)
    build-essential
    cmake
    git

    # SDL2 (cliente)
    libsdl2-dev
    libsdl2-image-dev
    libsdl2-ttf-dev
    libsdl2-mixer-dev

    # Qt6 (launcher del cliente y editor)
    qt6-base-dev
    qt6-multimedia-dev
)

sudo apt-get install -y "${PACKAGES[@]}"
print_ok "Dependencias instaladas"

# =============================================
#            Compilar con CMake
# =============================================

print_step "Configurando el proyecto..."

cmake -S "$REPO_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" \
    -DSTARDEW_ASSETS_DIR="$DATA_DIR" \
    -DSTARDEW_CONFIG_DIR="$CONFIG_DIR" \
    || die "Falló la configuración de CMake."
print_ok "Proyecto configurado"

build_target "server"         "servidor"
build_target "client"         "cliente"
build_target "stardew_editor" "editor"
build_target "run_tests"      "tests"

# =============================================
#            Correr unit tests
# =============================================

print_step "Corriendo unit tests..."
ctest --test-dir "$BUILD_DIR" --output-on-failure || die "Fallaron los tests: no se instala nada."
print_ok "Todos los tests pasaron"

# =============================================
#       Instalar binarios en ~/.local/bin
# =============================================

print_step "Instalando binarios en $BIN_DIR..."
install_component binaries
print_ok "Binarios instalados en $BIN_DIR"

# =============================================
#  Instalar configuración en ~/.config/<juego>
# =============================================

print_step "Copiando archivos de configuración a $CONFIG_DIR..."
install_component config
print_ok "Configuración copiada a $CONFIG_DIR"

# =============================================
#  Instalar assets en ~/.local/share/<juego>
# =============================================

print_step "Copiando assets a $DATA_DIR..."
install_component assets
print_ok "Assets copiados a $DATA_DIR"

# =============================================
#               Resumen final
# =============================================

STR_TITLE="¡Instalación de Stardew Valley completada!"
STR_BIN="Binarios   → $BIN_DIR/${GAME_NAME}-{server,client,editor}"
STR_CONF="Configs    → $CONFIG_DIR"
STR_DATA="Assets     → $DATA_DIR"
STR_PLAY="Para jugar:"
STR_PLAY1="  1. En una terminal: ${GAME_NAME}-server 8080"
STR_PLAY2="  2. En otra terminal: ${GAME_NAME}-client (conectar a localhost:8080)"
STR_PLAY3="  Editor de mapas: ${GAME_NAME}-editor"

MAX_LEN=0
for str in "$STR_TITLE" "$STR_BIN" "$STR_CONF" "$STR_DATA" "$STR_PLAY" "$STR_PLAY1" "$STR_PLAY2" "$STR_PLAY3"; do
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
print_row "$STR_BIN"
print_row "$STR_CONF"
print_row "$STR_DATA"
echo -e "╠${BORDER}╣"
print_row "$STR_PLAY"
print_row "$STR_PLAY1"
print_row "$STR_PLAY2"
print_row "$STR_PLAY3"
echo -e "╚${BORDER}╝${NC}"
echo ""

case ":$PATH:" in
    *":$BIN_DIR:"*) ;;
    *) print_warn "$BIN_DIR no está en el PATH: cerrá sesión y volvé a entrar, o agregalo a tu ~/.bashrc." ;;
esac
