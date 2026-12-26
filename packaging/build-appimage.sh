#!/usr/bin/env bash
# Construye un AppImage de Formación católica (Linux x86_64).
# Requiere: cmake, g++, Qt 6 (Core/Gui/Widgets/Qml/Quick/QuickControls2/Sql/QuickDialogs2/PrintSupport),
# curl y FUSE (o APPIMAGE_EXTRACT_AND_RUN=1).
set -euo pipefail

RAIZ="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="$(sed -n 's/^project(.* VERSION \([0-9][0-9.]*\).*/\1/p' "${RAIZ}/CMakeLists.txt" | head -n1)"
VERSION="${VERSION:-1.0.0}"
TRABAJO="$RAIZ/build-appimage"
APPDIR="$TRABAJO/AppDir"
DIST_DIR="$RAIZ/dist"
SALIDA="$DIST_DIR/catholic-formation-${VERSION}-x86_64.AppImage"

mkdir -p "$TRABAJO"

echo "==> 1/6 Configurando y compilando"
cmake -S "$RAIZ" -B "$TRABAJO/build" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr
cmake --build "$TRABAJO/build" -j"$(nproc)"

echo "==> 2/6 Preparando AppDir"
rm -rf "$APPDIR"
DESTDIR="$APPDIR" cmake --install "$TRABAJO/build"

install -Dm644 "$RAIZ/packaging/catholic-formation.desktop" \
    "$APPDIR/usr/share/applications/catholic-formation.desktop"
install -Dm644 "$RAIZ/assets/programa_icon.png" \
    "$APPDIR/usr/share/icons/hicolor/256x256/apps/catholic-formation.png"

echo "==> 3/6 Descargando herramientas (si falta alguna)"
descargar() {
    local destino="$1" url="$2"
    if [[ ! -x "$destino" ]]; then
        echo "    descargando $(basename "$destino")…"
        curl -fL --retry 3 -o "$destino" "$url"
        chmod +x "$destino"
    fi
}

export APPIMAGE_EXTRACT_AND_RUN=1   # funciona también sin FUSE
descargar "$TRABAJO/linuxdeploy" \
    "https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage"
descargar "$TRABAJO/linuxdeploy-plugin-qt.AppImage" \
    "https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage"
rm -f "$TRABAJO/linuxdeploy-plugin-qt"
descargar "$TRABAJO/appimagetool" \
    "https://github.com/AppImage/AppImageKit/releases/download/continuous/appimagetool-x86_64.AppImage"

echo "==> 4/6 Parcheando el plugin de Qt"
# El plugin trae un 'strip' antiguo que no entiende los ELF recientes
# (sección .relr.dyn de binutils nuevos). Se sustituye por el del sistema.
rm -rf "$TRABAJO/squashfs-root"
(
    cd "$TRABAJO"
    APPIMAGE_EXTRACT_AND_RUN=1 ./linuxdeploy-plugin-qt.AppImage --appimage-extract >/dev/null
)
cat > "$TRABAJO/squashfs-root/usr/bin/strip" <<'WRAPPER'
#!/bin/sh
exec /usr/bin/strip "$@"
WRAPPER
chmod +x "$TRABAJO/squashfs-root/usr/bin/strip"

echo "==> 5/6 Empaquetando bibliotecas y recursos de Qt"
"$TRABAJO/linuxdeploy" --appdir "$APPDIR"

export PATH="$TRABAJO/squashfs-root/usr/bin:$PATH"
export LD_LIBRARY_PATH="$TRABAJO/squashfs-root/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QML_SOURCES_PATHS="$RAIZ/src/qml"
export EXTRA_PLATFORM_PLUGINS="libqoffscreen.so;libqminimal.so"
"$TRABAJO/squashfs-root/usr/bin/linuxdeploy-plugin-qt" --appdir "$APPDIR"

# La interfaz QML está incrustada en recursos, pero los módulos de Qt deben
# estar disponibles en el AppDir para que funcionen en otros equipos.
QMAKE_BIN="$(command -v qmake6 || command -v qmake-qt6 || command -v qmake)"
mkdir -p "$APPDIR/usr/qml"
for modulo in QtQuick QtQml QtCore QML Qt; do
    if [ -d "$("$QMAKE_BIN" -query QT_INSTALL_QML)/$modulo" ]; then
        cp -a "$("$QMAKE_BIN" -query QT_INSTALL_QML)/$modulo" "$APPDIR/usr/qml/"
    fi
done

"$TRABAJO/linuxdeploy" --appdir "$APPDIR"

echo "==> 6/6 Generando AppImage"
mkdir -p "$DIST_DIR"
"$TRABAJO/appimagetool" "$APPDIR" "$SALIDA"
chmod +x "$SALIDA"

echo
echo "Listo: $SALIDA"
