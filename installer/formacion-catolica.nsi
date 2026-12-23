/*
 * Instalador de Windows 11 para Formación católica.
 *
 * Instala la aplicación en C:\Program Files\Formacion catolica, crea un
 * acceso directo en el escritorio y otro en Inicio -> Utilidades.
 *
 * Compilar desde la raíz del proyecto:
 *   makensis -DAPP_VERSION=1.0.0 installer/formacion-catolica.nsi
 *
 * No usa plugins de NSIS, de modo que puede compilarse tanto en Windows como
 * en Linux (makensis de Fedora). Admite instalación silenciosa con /S y
 * desinstalación silenciosa con /S.
 */

!include "LogicLib.nsh"

; ---------------------------------------------------------------------------
; Datos de la aplicación
; ---------------------------------------------------------------------------

!ifndef APP_VERSION
  !define APP_VERSION "1.0.0"
!endif

; NSIS resuelve las rutas relativas a la carpeta del script.
!define PROJECT_DIR ".."

!ifndef SOURCE_DIR
  !define SOURCE_DIR "${PROJECT_DIR}/dist/Formacion_catolica-${APP_VERSION}-win64"
!endif

!define APP_NAME        "Formación católica"
!define APP_EXE         "bin\\appFormacion_catolica.exe"
!define APP_ICON_FILE  "assets\\programa_icon.ico"
!define APP_PUBLISHER   "Juan Miguel Martin"
!define APP_CONTACT     "diocesis.hispaniarum7@gmail.com"
!define APP_REG_KEY     "Software\Microsoft\Windows\CurrentVersion\Uninstall\FormacionCatolica"
!define APP_SHORTCUT    "Formación católica"
!define APP_MENU_FOLDER "Utilidades"

; ---------------------------------------------------------------------------
; Configuración general
; ---------------------------------------------------------------------------

Name "${APP_NAME}"
Caption "Instalar ${APP_NAME}"
BrandingText "${APP_PUBLISHER}"
OutFile "${PROJECT_DIR}/dist/Formacion_catolica-${APP_VERSION}-win64-setup.exe"
InstallDir "$PROGRAMFILES64\Formacion catolica"
InstallDirRegKey HKLM "${APP_REG_KEY}" "InstallLocation"

; Program Files requiere permisos de administrador.
RequestExecutionLevel admin

Unicode true
SetCompressor /SOLID lzma
SetCompressorDictSize 64
SetDatablockOptimize on
CRCCheck on
XPStyle on

LoadLanguageFile "${NSISDIR}\Contrib\Language files\Spanish.nlf"

VIProductVersion "${APP_VERSION}.0"
VIAddVersionKey /LANG=1034 "ProductName"      "${APP_NAME}"
VIAddVersionKey /LANG=1034 "ProductVersion"   "${APP_VERSION}"
VIAddVersionKey /LANG=1034 "FileVersion"      "${APP_VERSION}"
VIAddVersionKey /LANG=1034 "CompanyName"      "${APP_PUBLISHER}"
VIAddVersionKey /LANG=1034 "FileDescription"  "Instalador de ${APP_NAME}"
VIAddVersionKey /LANG=1034 "LegalCopyright"   "© ${APP_PUBLISHER}"

ComponentText "Selecciona los componentes que quieres instalar.$\r$\n$\r$\nLa aplicación se instalará en Program Files y se añadirá al menú Inicio, en la carpeta «${APP_MENU_FOLDER}»."
DirText "Se instalará en la siguiente carpeta. Para que quede como una aplicación normal de Windows, se recomienda mantener Program Files."
UninstallText "Esto desinstalará ${APP_NAME} de:$\r$\n$INSTDIR"
UninstallCaption "Desinstalar ${APP_NAME}"

; ---------------------------------------------------------------------------
; Páginas del asistente
; ---------------------------------------------------------------------------

Page components
Page directory
Page instfiles

UninstPage uninstConfirm
UninstPage instfiles

; ---------------------------------------------------------------------------
; Comprobaciones previas
; ---------------------------------------------------------------------------

Function .onInit
  ; El instalador es PE32+ (64 bits): Windows de 32 bits no puede ejecutarlo.
  SetRegView 64

  ; Si hay una instalación previa, se recupera la carpeta elegida entonces.
  ReadRegStr $0 HKLM "${APP_REG_KEY}" "InstallLocation"
  ${If} $0 != ""
    StrCpy $INSTDIR $0
  ${EndIf}

  MessageBox MB_OK|MB_ICONINFORMATION "Se instalará ${APP_NAME} en Program Files, con acceso directo en el escritorio y en Inicio → ${APP_MENU_FOLDER}.$\r$\n$\r$\nSi el programa está abierto, ciérralo antes de continuar." /SD IDOK
FunctionEnd

; ---------------------------------------------------------------------------
; Instalación
; ---------------------------------------------------------------------------

Section "Aplicación" SEC_APP
  SectionIn RO

  SetOutPath "$INSTDIR"
  File /r /x "uninstall.exe" /x "LEEME.txt" "${SOURCE_DIR}/*.*"
  File /oname=LEEME.txt "LEEME-instalado.txt"

  WriteUninstaller "$INSTDIR\uninstall.exe"

  ; Accesos directos para todos los usuarios (instalación por máquina).
  ; Menú Inicio -> Utilidades -> Formación católica
  SetShellVarContext all
  CreateDirectory "$SMPROGRAMS\${APP_MENU_FOLDER}"
  CreateShortCut "$SMPROGRAMS\${APP_MENU_FOLDER}\${APP_SHORTCUT}.lnk" \
                 "$INSTDIR\${APP_EXE}" "" "$INSTDIR\${APP_EXE}" 0
  SetShellVarContext current

  ; Entrada en «Aplicaciones instaladas» (Configuración → Aplicaciones).
  WriteRegStr HKLM "${APP_REG_KEY}" "DisplayName"     "${APP_NAME}"
  WriteRegStr HKLM "${APP_REG_KEY}" "DisplayVersion"  "${APP_VERSION}"
  WriteRegStr HKLM "${APP_REG_KEY}" "Publisher"       "${APP_PUBLISHER}"
  WriteRegStr HKLM "${APP_REG_KEY}" "Contact"         "${APP_CONTACT}"
  WriteRegStr HKLM "${APP_REG_KEY}" "DisplayIcon"     "$INSTDIR\${APP_EXE},0"
  WriteRegStr HKLM "${APP_REG_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${APP_REG_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegStr HKLM "${APP_REG_KEY}" "QuietUninstallString" '"$INSTDIR\uninstall.exe" /S'
  WriteRegDWORD HKLM "${APP_REG_KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${APP_REG_KEY}" "NoRepair" 1
SectionEnd

Section "Icono en el escritorio" SEC_DESKTOP
  SetShellVarContext all
  CreateShortCut "$DESKTOP\${APP_SHORTCUT}.lnk" \
                 "$INSTDIR\${APP_EXE}" "" "$INSTDIR\${APP_EXE}" 0
  SetShellVarContext current
SectionEnd

; ---------------------------------------------------------------------------
; Desinstalación
; ---------------------------------------------------------------------------

Function un.onInit
  SetRegView 64
  MessageBox MB_OK|MB_ICONINFORMATION "Cierra ${APP_NAME} antes de desinstalarlo." /SD IDOK
FunctionEnd

Section "Uninstall"
  SetShellVarContext all
  Delete "$DESKTOP\${APP_SHORTCUT}.lnk"
  Delete "$SMPROGRAMS\${APP_MENU_FOLDER}\${APP_SHORTCUT}.lnk"

  ; Solo se borra la carpeta del menú si ha quedado vacía.
  RMDir "$SMPROGRAMS\${APP_MENU_FOLDER}"

  SetShellVarContext current
  DeleteRegKey HKLM "${APP_REG_KEY}"

  ; El desinstalador de NSIS se ejecuta desde una copia temporal, así que
  ; puede borrar su propia carpeta.
  RMDir /r "$INSTDIR"
SectionEnd
