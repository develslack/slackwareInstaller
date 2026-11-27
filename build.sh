#!/usr/bin/env bash
set -e

APP_NAME="slackInstaller"
APP_DISPLAY_NAME="Slackware Graphical NetInstaller"
APP_VERSION="0.1.0"

BUILD_DIR="build"
DIST_DIR="dist"
INITRD_STAGE_DIR="${DIST_DIR}/initrd_overlay"

# Valores por defecto
DO_CLEAN=false
BUILD_MODE="release"
DO_STATIC=false
DO_STAGE_INITRD=false
DO_RUN=false
AS_ROOT=false

# Colores para la salida en terminal
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
CYAN='\033[0;36m'
NC='\033[0m'

show_help() {
    cat << EOF
Uso: ./build.sh [OPCIONES]

Script de compilación y empaquetado para ${APP_DISPLAY_NAME} (${APP_NAME}).
Las opciones son combinables entre sí.

Opciones:
  -h, --help          Muestra esta ayuda y sale.
  -c, --clean         Limpia compilaciones previas ('${BUILD_DIR}', '${DIST_DIR}', Makefiles y cachés).
  -d, --debug         Compila en modo Debug para desarrollo en escritorio (salida en '${BUILD_DIR}/${APP_NAME}').
  -r, --release       Compila en modo Release optimizado (por defecto).
  -s, --static        Activa 'CONFIG+=static_build' para enlazar contra Qt estático y verifica librerías.
      --stage-initrd  Compila en Release, aplica strip y prepara '${INITRD_STAGE_DIR}/usr/bin/${APP_NAME}'.
  -x, --run           Ejecuta la aplicación tras compilar (ignorado en --stage-initrd).
      --root          Ejecuta la aplicación como root (implica --run, útil para probar detección de discos).

Variables de entorno opcionales:
  QMAKE               Ruta explícita a qmake (ej. QMAKE=/opt/qt5-static/bin/qmake ./build.sh --static).

Ejemplos:
  ./build.sh --clean --debug -x
  ./build.sh --clean --release --root
  QMAKE=/opt/qt5-static/bin/qmake ./build.sh --clean --static --stage-initrd
EOF
}

# Parseo de argumentos combinables
while [[ $# -gt 0 ]]; do
    case "$1" in
        -h|--help)
            show_help
            exit 0
            ;;
        -c|--clean)
            DO_CLEAN=true
            shift
            ;;
        -d|--debug)
            BUILD_MODE="debug"
            shift
            ;;
        -r|--release)
            BUILD_MODE="release"
            shift
            ;;
        -s|--static)
            DO_STATIC=true
            shift
            ;;
        --stage-initrd)
            DO_STAGE_INITRD=true
            shift
            ;;
        -x|--run)
            DO_RUN=true
            shift
            ;;
        --root)
            AS_ROOT=true
            DO_RUN=true
            shift
            ;;
        *)
            echo -e "${RED}[Error] Opción desconocida: $1${NC}"
            show_help
            exit 1
            ;;
    esac
done

# Verificar existencia del archivo .pro
if [ ! -f "${APP_NAME}.pro" ]; then
    echo -e "${RED}[Error] No se encontró '${APP_NAME}.pro' en el directorio actual.${NC}"
    exit 1
fi

# En modo --stage-initrd siempre se compila en Release y no se lanza en el host
if [ "$DO_STAGE_INITRD" = true ]; then
    BUILD_MODE="release"
    if [ "$DO_RUN" = true ]; then
        echo -e "${YELLOW}[Aviso] Se omite la ejecución automática porque se solicitó --stage-initrd.${NC}"
        DO_RUN=false
        AS_ROOT=false
    fi
fi

CORES=$(nproc 2>/dev/null || echo 2)

# Detectar qmake nativo (prioriza override QMAKE, luego Qt5 en Slackware 15, con fallback a qmake/qmake6)
detect_native_qmake() {
    if [ -n "${QMAKE:-}" ] && command -v "${QMAKE}" &> /dev/null; then
        echo "${QMAKE}"
    elif command -v qmake-qt5 &> /dev/null; then
        echo "qmake-qt5"
    elif command -v qmake &> /dev/null; then
        echo "qmake"
    elif command -v qmake6 &> /dev/null; then
        echo "qmake6"
    else
        echo ""
    fi
}

# ==============================================================================
# 1. Limpieza previa si se solicitó (--clean)
# ==============================================================================
if [ "$DO_CLEAN" = true ]; then
    echo -e "${YELLOW}==> Limpiando archivos de compilación previos...${NC}"
    rm -rf "${BUILD_DIR}" "${DIST_DIR}" Makefile Makefile.Debug Makefile.Release .qmake.stash
fi

mkdir -p "${BUILD_DIR}"

# ==============================================================================
# 2. Detección y validación de toolchain Qt
# ==============================================================================
QMAKE_BIN=$(detect_native_qmake)
if [ -z "${QMAKE_BIN}" ]; then
    echo -e "${RED}[Error] No se encontró qmake (qmake-qt5, qmake o qmake6) en el sistema.${NC}"
    exit 1
fi

QT_VER=$("${QMAKE_BIN}" -query QT_VERSION 2>/dev/null || echo "desconocida")
QT_CONF=$("${QMAKE_BIN}" -query QT_CONFIG 2>/dev/null || echo "")

EXTRA_QMAKE_CONFIG="${BUILD_MODE}"
if [ "$DO_STATIC" = true ]; then
    if [[ "${QT_CONF}" != *"static"* ]]; then
        echo -e "${YELLOW}[Aviso] '${QMAKE_BIN}' no parece ser una compilación estática de Qt.${NC}"
        echo -e "${YELLOW}        Si deseas un binario autocontenido, exporta QMAKE=/ruta/a/qt-static/bin/qmake${NC}"
    fi
    EXTRA_QMAKE_CONFIG="${EXTRA_QMAKE_CONFIG} static_build"
fi

# ==============================================================================
# 3. Configuración y compilación
# ==============================================================================
ABS_BUILD_DIR="$(pwd)/${BUILD_DIR}"

echo -e "${GREEN}==> Configurando ${APP_NAME} v${APP_VERSION} con ${QMAKE_BIN} (Qt ${QT_VER} | Config: ${EXTRA_QMAKE_CONFIG})...${NC}"
"${QMAKE_BIN}" "${APP_NAME}.pro" \
    "CONFIG+=${EXTRA_QMAKE_CONFIG}" \
    "DESTDIR=${ABS_BUILD_DIR}" \
    -o "${BUILD_DIR}/Makefile"

echo -e "${GREEN}==> Compilando con ${CORES} hilos...${NC}"
make -C "${BUILD_DIR}" -j"${CORES}"

BIN_PATH="${BUILD_DIR}/${APP_NAME}"
if [ ! -f "${BIN_PATH}" ]; then
    echo -e "${RED}[Error] No se encontró el binario esperado en '${BIN_PATH}'.${NC}"
    exit 1
fi

echo -e "${GREEN}==> Compilación exitosa: ${BIN_PATH} ($(du -h "${BIN_PATH}" | cut -f1))${NC}"

# Diagnóstico de enlazado si se pidió --static
if [ "$DO_STATIC" = true ]; then
    echo -e "${CYAN}==> Verificando tipo de binario y dependencias dinámicas:${NC}"
    file "${BIN_PATH}"
    ldd "${BIN_PATH}" 2>&1 || true
fi

# ==============================================================================
# 4. Preparación de overlay para initramfs (--stage-initrd)
# ==============================================================================
if [ "$DO_STAGE_INITRD" = true ]; then
    echo -e "${CYAN}==> Preparando estructura de initramfs en '${INITRD_STAGE_DIR}'...${NC}"
    rm -rf "${INITRD_STAGE_DIR}"
    mkdir -p "${INITRD_STAGE_DIR}/usr/bin" "${INITRD_STAGE_DIR}/etc/slack-installer"

    cp "${BIN_PATH}" "${INITRD_STAGE_DIR}/usr/bin/${APP_NAME}"
    strip --strip-all "${INITRD_STAGE_DIR}/usr/bin/${APP_NAME}" 2>/dev/null || true
    chmod 755 "${INITRD_STAGE_DIR}/usr/bin/${APP_NAME}"

    # Script de arranque directo sobre framebuffer tras udev
    cat > "${INITRD_STAGE_DIR}/usr/bin/start-installer.sh" << 'EOF'
#!/bin/sh
if [ -e /dev/fb0 ]; then
    export QT_QPA_PLATFORM=linuxfb:fb=/dev/fb0
    export QT_QPA_FB_HIDPI=1
    exec /usr/bin/slackInstaller
else
    echo "[slackInstaller] No se detectó /dev/fb0. Iniciando consola de respaldo..."
    exec /bin/sh
fi
EOF
    chmod 755 "${INITRD_STAGE_DIR}/usr/bin/start-installer.sh"

    echo -e "${GREEN}==> Overlay listo en '${INITRD_STAGE_DIR}' (Tamaño binario: $(du -h "${INITRD_STAGE_DIR}/usr/bin/${APP_NAME}" | cut -f1))${NC}"
    exit 0
fi

# ==============================================================================
# 5. Ejecución local de prueba (--run / --root)
# ==============================================================================
if [ "$DO_RUN" = true ]; then
    EXEC_TARGET="./${BIN_PATH}"
    if [ "$AS_ROOT" = true ]; then
        echo -e "${YELLOW}==> Ejecutando ${EXEC_TARGET} como root...${NC}"
        if [ "$(id -u)" -eq 0 ]; then
            "${EXEC_TARGET}"
        elif command -v pkexec &> /dev/null; then
            pkexec env DISPLAY="$DISPLAY" XAUTHORITY="$XAUTHORITY" "$(realpath "${EXEC_TARGET}")"
        elif command -v sudo &> /dev/null; then
            sudo -E "${EXEC_TARGET}"
        else
            su -c "${EXEC_TARGET}"
        fi
    else
        echo -e "${GREEN}==> Ejecutando ${EXEC_TARGET}...${NC}"
        "${EXEC_TARGET}"
    fi
fi
