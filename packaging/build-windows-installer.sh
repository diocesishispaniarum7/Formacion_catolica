#!/usr/bin/env bash
# Genera el instalador de Windows (setup.exe) para Formación católica a partir
# de la carpeta ya desplegada en dist/.
#
# Uso:
#   ./packaging/build-windows-installer.sh
#
# Requiere NSIS (makensis). En Fedora:
#   sudo dnf install mingw-nsis-base mingw32-nsis mingw64-nsis

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="$(sed -n 's/^project(.* VERSION \([0-9][0-9.]*\).*/\1/p' "${ROOT}/CMakeLists.txt" | head -n1)"
VERSION="${VERSION:-1.0.0}"

SOURCE_DIR="${ROOT}/dist/Formacion_catolica-${VERSION}-win64"
OUTPUT="${ROOT}/dist/Formacion_catolica-${VERSION}-win64-setup.exe"
MAKENSIS="${MAKENSIS:-makensis}"

log() { printf '%s\n' "==> $*"; }

if ! command -v "${MAKENSIS}" >/dev/null 2>&1; then
    printf 'No se encontró makensis (NSIS).\n' >&2
    printf 'Instala NSIS y vuelve a ejecutar este script.\n' >&2
    exit 1
fi

if [[ ! -f "${SOURCE_DIR}/bin/appFormacion_catolica.exe" ]]; then
    printf 'No existe la carpeta desplegada:\n  %s\n' "${SOURCE_DIR}" >&2
    printf 'Compila/despliega primero la versión de Windows en dist/Formacion_catolica-%s-win64/.\n' "${VERSION}" >&2
    exit 1
fi

log "Generando instalador para la versión ${VERSION}"
"${MAKENSIS}" \
    -DAPP_VERSION="${VERSION}" \
    -DSOURCE_DIR="${SOURCE_DIR}" \
    "${ROOT}/installer/formacion-catolica.nsi"

if [[ ! -f "${OUTPUT}" ]]; then
    printf 'No se generó el instalador esperado:\n  %s\n' "${OUTPUT}" >&2
    exit 1
fi

log "Instalador creado: ${OUTPUT}"
ls -lh "${OUTPUT}"
