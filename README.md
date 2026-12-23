# Formación católica

Aplicación de escritorio para la gestión de datos de catequesis de una parroquia. Está pensada como una herramienta sencilla y universal, para que cualquier sacerdote o responsable de catequesis pueda descargarla y usarla en su parroquia.

La aplicación conserva el modelo de datos y las funciones principales de la aplicación original de gestión de catequesis, con una página de inicio para acceder a las vistas del programa, exportación/importación a Excel, desplegables configurables y selector de idioma español/catalán.

## Características

- Formulario de inscripción de datos.
- Base de datos completa y vistas por categorías (datos personales, familiares, escolares, parroquiales, inscripción a catequesis y actualización de datos).
- Búsqueda, alta, edición y eliminación de registros.
- Exportación e importación en Excel (`.xlsx`).
- Exportación a PDF e impresión A4 del formulario.
- Base de datos local SQLite que se crea automáticamente al iniciar la aplicación (empieza vacía).
- Interfaz en español y catalán.

## Tecnologías

- C++17
- Qt 6 (Core, Gui, Widgets, Qml, Quick, QuickControls2, QuickDialogs2, PrintSupport, Sql)
- QML para la interfaz
- SQLite (driver `QSQLITE` de Qt)
- CMake y Ninja

## Requisitos

- Qt 6.5 o superior
- CMake 3.21 o superior
- Compilador C++17
- zlib

En Fedora, por ejemplo:

```bash
sudo dnf install qt6-qtbase-devel qt6-qtdeclarative-devel cmake ninja-build gcc-c++
```

## Compilar y ejecutar

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/appFormacion_catolica
```

Si no usas Ninja, omite `-G Ninja`.

## AppImage (Linux)

```bash
./packaging/build-appimage.sh
```

El AppImage se genera en `dist/`.

## Instalador de Windows

Con la carpeta `dist/Formacion_catolica-1.0.0-win64/` ya desplegada:

```bash
./packaging/build-windows-installer.sh
```

En Windows también puedes usar:

```powershell
powershell -ExecutionPolicy Bypass -File packaging\build-windows-installer.ps1
```

El instalador se genera en `dist/Formacion_catolica-1.0.0-win64-setup.exe`.

## Datos y base de datos

- La aplicación usa un archivo local `catequesi.db` (SQLite).
- Si no existe, se crea automáticamente al arrancar, con la estructura necesaria y sin datos.
- Esto permite usar el programa como plantilla: descarga, compila/ejecuta y empieza a registrar datos.

## Licencia

Este proyecto se distribuye bajo la licencia MIT. Consulta el archivo [LICENSE](LICENSE).

## Autor y contacto

- Autor: Juan Miguel Martin
- Contacto: diocesis.hispaniarum7@gmail.com
