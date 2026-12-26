cmake_minimum_required(VERSION 3.21)

project(catholic-formation
    VERSION 1.0.0
    DESCRIPTION "Formación católica (Qt 6 + QML)"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(GNUInstallDirs)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Qml
    Quick
    QuickControls2
    QuickDialogs2
    Sql
    PrintSupport
)

find_package(ZLIB REQUIRED)

qt_standard_project_setup()

# Contenido importado de Figma (opcional).
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/importedcontent)
endif()

# ---------------------------------------------------------------------------
# Núcleo de la aplicación: configuración, idiomas, acceso a datos y modelos
# ---------------------------------------------------------------------------

add_library(catholic-formation-core STATIC
    src/config.h
    src/config.cpp
    src/tablesconfig.h
    src/tablesconfig.cpp
    src/i18n.h
    src/i18n.cpp
    src/optionsstore.h
    src/optionsstore.cpp
    src/xlsx.h
    src/xlsx.cpp
    src/database.h
    src/database.cpp
    src/peopletablemodel.h
    src/peopletablemodel.cpp
    src/appbackend.h
    src/appbackend.cpp
)

target_link_libraries(catholic-formation-core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::PrintSupport
    Qt6::Sql
    ZLIB::ZLIB
)
target_include_directories(catholic-formation-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(MSVC)
    target_compile_options(catholic-formation-core PRIVATE /W4)
else()
    target_compile_options(catholic-formation-core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Ejecutable y recursos QML incrustados
# ---------------------------------------------------------------------------

set(APP_QML_FILES
    src/qml/Main.qml
    src/qml/HomePage.qml
    src/qml/SettingsDialog.qml
    src/qml/SelectOptionsDialog.qml
    src/qml/AboutDialog.qml
    src/qml/NewRecordPage.qml
    src/qml/DataTablePage.qml
    src/qml/EditRecordPage.qml
    src/qml/RecordForm.qml
    src/qml/FormField.qml
    src/qml/AppButton.qml
    src/qml/AppTextField.qml
    src/qml/AppComboBox.qml
    src/qml/Theme.js
)

set(APP_ASSETS
    assets/espiritu_santo.png
    assets/cabeza_jesus.png
    assets/programa_icon.jpeg
)

qt_add_executable(catholic-formation
    src/main.cpp
)

# Icono del ejecutable en Windows (.ico embebido como recurso).
if(WIN32)
    target_sources(catholic-formation PRIVATE assets/app_icon.rc)
    set_target_properties(catholic-formation PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

target_link_libraries(catholic-formation PRIVATE
    catholic-formation-core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)

if(MSVC)
    target_compile_options(catholic-formation PRIVATE /W4)
else()
    target_compile_options(catholic-formation PRIVATE -Wall -Wextra -Wpedantic)
endif()

qt_add_resources(catholic-formation "app_qml"
    PREFIX "/"
    FILES ${APP_QML_FILES}
)

qt_add_resources(catholic-formation "app_assets"
    PREFIX "/"
    FILES ${APP_ASSETS}
)

set_target_properties(catholic-formation PROPERTIES
    OUTPUT_NAME "catholic-formation"
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
)

install(TARGETS catholic-formation
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# ---------------------------------------------------------------------------
# Paquete Windows (NSIS): instala a Program Files, menú Inicio (Utilidades)
# y crea un acceso directo al escritorio.
# ---------------------------------------------------------------------------
if(WIN32)
    # Despliegue de dependencias Qt (funciona cuando hay qtpaths de target;
    # en cross-compilación MinGW puede hacer falta usar build-win/deploy_win.py).
    if(COMMAND qt_generate_deploy_qml_app_script)
        qt_generate_deploy_qml_app_script(
            TARGET catholic-formation
            OUTPUT_SCRIPT deploy_script
            NO_UNSUPPORTED_PLATFORM_ERROR
        )
        # install(SCRIPT ${deploy_script}) # opcional: activar si el entorno tiene qtpaths de target
    endif()

    set(CPACK_GENERATOR "NSIS")
    set(CPACK_PACKAGE_NAME "catholic-formation")
    set(CPACK_PACKAGE_VENDOR "CatholicFormation")
    set(CPACK_PACKAGE_INSTALL_DIRECTORY "CatholicFormation")
    # Instalación en C:\\Program Files (requiere elevación, gestionada por NSIS).
    set(CPACK_NSIS_INSTALL_ROOT "$PROGRAMFILES64")
    set(CPACK_PACKAGE_EXECUTABLES "catholic-formation;Formación católica")
    # Acceso directo en Menú Inicio > Utilidades y en el Escritorio.
    set(CPACK_NSIS_CREATE_ICONS_EXTRA
        "CreateDirectory '$SMPROGRAMS\\\\Utilidades'\n  CreateShortCut '$SMPROGRAMS\\\\Utilidades\\\\Formación católica.lnk' '$INSTDIR\\\\bin\\\\catholic-formation.exe'\n  CreateShortCut '$DESKTOP\\\\Formación católica.lnk' '$INSTDIR\\\\bin\\\\catholic-formation.exe'")
    set(CPACK_NSIS_DELETE_ICONS_EXTRA
        "Delete '$SMPROGRAMS\\\\Utilidades\\\\Formación católica.lnk'\n  RMDir '$SMPROGRAMS\\\\Utilidades'\n  Delete '$DESKTOP\\\\Formación católica.lnk'")
    set(CPACK_NSIS_MODIFY_PATH OFF)
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")

    include(CPack)
endif()

# ---------------------------------------------------------------------------
# Pruebas de integración (backend + arranque de la interfaz QML)
# ---------------------------------------------------------------------------

include(CTest)

if(BUILD_TESTING)
    add_executable(catholic-formation-smoke-test tests/smoke_test.cpp)
    target_link_libraries(catholic-formation-smoke-test PRIVATE
        catholic-formation-core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
    )
    target_compile_definitions(catholic-formation-smoke-test PRIVATE
        FORMACION_QML_DIR="${CMAKE_CURRENT_SOURCE_DIR}/src/qml"
    )

    if(MSVC)
        target_compile_options(catholic-formation-smoke-test PRIVATE /W4)
    else()
        target_compile_options(catholic-formation-smoke-test PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    qt_add_resources(catholic-formation-smoke-test "test_assets"
        PREFIX "/"
        FILES ${APP_ASSETS}
    )

    add_test(NAME smoke_test COMMAND catholic-formation-smoke-test)
    set_tests_properties(smoke_test PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    )
endif()
