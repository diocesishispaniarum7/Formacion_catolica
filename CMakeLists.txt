cmake_minimum_required(VERSION 3.21)

project(Formacion_catolica
    VERSION 1.0.0
    DESCRIPTION "Formación católica (Qt 6 + QML)"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Qml
    Quick
    QuickControls2
    Sql
    QuickDialogs2
    PrintSupport
)

find_package(ZLIB REQUIRED)

qt_standard_project_setup()

# Contingut importat de Figma (opcional).
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/importedcontent)
endif()

# ---------------------------------------------------------------------------
# Nucli de l'aplicació: configuració, idiomes, accés a dades i models
# ---------------------------------------------------------------------------

add_library(formacion_core STATIC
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

target_link_libraries(formacion_core PUBLIC Qt6::Core Qt6::Gui Qt6::Widgets Qt6::PrintSupport Qt6::Sql ZLIB::ZLIB)
target_include_directories(formacion_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# ---------------------------------------------------------------------------
# Executable i recursos QML incrustats
# ---------------------------------------------------------------------------

set(FORMACION_QML_FILES
    qml/Main.qml
    qml/HomePage.qml
    qml/SettingsDialog.qml
    qml/SelectOptionsDialog.qml
    qml/AboutDialog.qml
    qml/NewRecordPage.qml
    qml/DataTablePage.qml
    qml/EditRecordPage.qml
    qml/RecordForm.qml
    qml/FormField.qml
    qml/AppButton.qml
    qml/AppTextField.qml
    qml/AppComboBox.qml
    qml/Theme.js
)

set(FORMACION_ASSETS
    assets/espiritu_santo.png
    assets/cabeza_jesus.png
    assets/programa_icon.jpeg
)

qt_add_executable(appFormacion_catolica
    src/main.cpp
)

# Icono del ejecutable en Windows (.ico embebido como recurso).
if(WIN32)
    target_sources(appFormacion_catolica PRIVATE assets/app_icon.rc)
    set_target_properties(appFormacion_catolica PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

target_link_libraries(appFormacion_catolica PRIVATE
    formacion_core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)

qt_add_resources(appFormacion_catolica "app_qml"
    PREFIX "/"
    FILES ${FORMACION_QML_FILES}
)

qt_add_resources(appFormacion_catolica "app_assets"
    PREFIX "/"
    FILES ${FORMACION_ASSETS}
)

set_target_properties(appFormacion_catolica PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

install(TARGETS appFormacion_catolica
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

# ---------------------------------------------------------------------------
# Paquet Windows (NSIS): instal·la a Program Files, menú Inici (Utilitats)
# i crea un accés directe a l'escriptori.
# ---------------------------------------------------------------------------
if(WIN32)
    # Desplegament de dependències Qt (funciona quan hi ha qtpaths de target;
    # en cross-compilació MinGW pot caldre usar build-win/deploy_win.py).
    if(COMMAND qt_generate_deploy_qml_app_script)
        qt_generate_deploy_qml_app_script(
            TARGET appFormacion_catolica
            OUTPUT_SCRIPT deploy_script
            NO_UNSUPPORTED_PLATFORM_ERROR
        )
        # install(SCRIPT ${deploy_script}) # opcional: activa-ho si el teu entorn té qtpaths de target
    endif()

    set(CPACK_GENERATOR "NSIS")
    set(CPACK_PACKAGE_NAME "FormacionCatolica")
    set(CPACK_PACKAGE_VENDOR "FormacionCatolica")
    set(CPACK_PACKAGE_INSTALL_DIRECTORY "FormacionCatolica")
    # Instal·lació a C:\\Program Files (requereix elevació, gestionada per NSIS).
    set(CPACK_NSIS_INSTALL_ROOT "$PROGRAMFILES64")
    set(CPACK_PACKAGE_EXECUTABLES "appFormacion_catolica;Formación católica")
    # Acceso directo en Menú Inicio > Utilidades y en el Escritorio.
    set(CPACK_NSIS_CREATE_ICONS_EXTRA
        "CreateDirectory '$SMPROGRAMS\\\\Utilidades'\n  CreateShortCut '$SMPROGRAMS\\\\Utilidades\\\\Formación católica.lnk' '$INSTDIR\\\\bin\\\\appFormacion_catolica.exe'\n  CreateShortCut '$DESKTOP\\\\Formación católica.lnk' '$INSTDIR\\\\bin\\\\appFormacion_catolica.exe'")
    set(CPACK_NSIS_DELETE_ICONS_EXTRA
        "Delete '$SMPROGRAMS\\\\Utilidades\\\\Formación católica.lnk'\n  RMDir '$SMPROGRAMS\\\\Utilidades'\n  Delete '$DESKTOP\\\\Formación católica.lnk'")
    set(CPACK_NSIS_MODIFY_PATH OFF)
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE.txt")

    include(CPack)
endif()

# ---------------------------------------------------------------------------
# Proves d'integració (backend + arrencada de la interfície QML)
# ---------------------------------------------------------------------------

include(CTest)

if(BUILD_TESTING)
    add_executable(formacion_smoke_test tests/smoke_test.cpp)
    target_link_libraries(formacion_smoke_test PRIVATE
        formacion_core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
    )
    target_compile_definitions(formacion_smoke_test PRIVATE
        FORMACION_QML_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml"
    )

    qt_add_resources(formacion_smoke_test "test_assets"
        PREFIX "/"
        FILES ${FORMACION_ASSETS}
    )

    add_test(NAME smoke_test COMMAND formacion_smoke_test)
    set_tests_properties(smoke_test PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    )
endif()
