; Instalator „Gamepad Calibration by Paker” – NSIS 3, kodowanie UTF-8
Unicode true
ManifestDPIAware true
!define APPNAME "Gamepad Calibration by Paker"
!define EXE "Gamepad Calibration by Paker.exe"
!ifndef VERSION
  !define VERSION "0.5.2"
!endif
!ifndef SRCDIR
  !define SRCDIR "dist\win-unpacked"
!endif
!define UNINSTKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\PakerGamepad"

Name "${APPNAME}"
!ifdef LEGACY ; 32 bity, Windows 7 i nowsze
OutFile "GamepadCalibration-Windows7.exe"
InstallDir "$PROGRAMFILES32\Gamepad Calibration by Paker"
!else
OutFile "GamepadCalibration-Setup-${VERSION}.exe"
InstallDir "$PROGRAMFILES64\Gamepad Calibration by Paker"
!endif
InstallDirRegKey HKLM "${UNINSTKEY}" "InstallLocation"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
SetCompressorDictSize 64
BrandingText "${APPNAME} ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "${APPNAME}"
VIAddVersionKey "FileDescription" "Instalator ${APPNAME}"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "Copyright © 2026 PakerSoft (pakersoft.com) – licencja GPL v3"
VIAddVersionKey "CompanyName" "Paker"

!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"
!include "LogicLib.nsh"
!ifdef LEGACY
  !include "WinVer.nsh"
!endif
!include "nsDialogs.nsh"
!include "skroty.nsh"

!define MUI_ICON "icon.ico"
!define MUI_UNICON "icon.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "welcome.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "welcome.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP "header.bmp"
!define MUI_ABORTWARNING
!define MUI_LANGDLL_REGISTRY_ROOT "HKLM"
!define MUI_LANGDLL_REGISTRY_KEY "Software\Paker\Gamepad"
!define MUI_LANGDLL_REGISTRY_VALUENAME "InstallerLanguage"

!define MUI_WELCOMEPAGE_TITLE "$(T_WELCOME)"
!ifdef LEGACY
  !define MUI_WELCOMEPAGE_TEXT "$(T_WELCOME_TEXT)$\r$\n$\r$\n$(T_WIN7)"
!else
  !define MUI_WELCOMEPAGE_TEXT "$(T_WELCOME_TEXT)"
!endif
!define MUI_PAGE_CUSTOMFUNCTION_SHOW WelcomeAnimShow
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE WelcomeAnimLeave
!insertmacro MUI_PAGE_WELCOME
Page custom LangPageShow LangPageLeave

; ───── animowany ekran powitalny (4 klatki, kolejność 1-2-3-4-3-2) ─────
Var AnimIdx
Var AnimImg
Function WelcomeAnimShow
  InitPluginsDir
  File "/oname=$PLUGINSDIR\wa1.bmp" "welcome-1.bmp"
  File "/oname=$PLUGINSDIR\wa2.bmp" "welcome-2.bmp"
  File "/oname=$PLUGINSDIR\wa3.bmp" "welcome-3.bmp"
  File "/oname=$PLUGINSDIR\wa4.bmp" "welcome-4.bmp"
  StrCpy $AnimIdx 0
  StrCpy $AnimImg ""
  ${NSD_CreateTimer} WelcomeAnimTick 250
FunctionEnd
Function WelcomeAnimTick
  Push $0
  IntOp $AnimIdx $AnimIdx + 1
  ${If} $AnimIdx >= 6
    StrCpy $AnimIdx 0
  ${EndIf}
  ${If} $AnimIdx > 3
    IntOp $0 7 - $AnimIdx
  ${Else}
    IntOp $0 $AnimIdx + 1
  ${EndIf}
  ${If} $AnimImg != ""
    ${NSD_FreeImage} $AnimImg
  ${EndIf}
  ${NSD_SetStretchedImage} $mui.WelcomePage.Image "$PLUGINSDIR\wa$0.bmp" $AnimImg
  Pop $0
FunctionEnd
Function WelcomeAnimLeave
  ${NSD_KillTimer} WelcomeAnimTick
FunctionEnd

!insertmacro MUI_PAGE_LICENSE "license.txt"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES

!define MUI_FINISHPAGE_TITLE "$(T_FINISH)"
!define MUI_FINISHPAGE_TEXT "$(T_FINISH_TEXT)"
!define MUI_FINISHPAGE_RUN ""
!define MUI_FINISHPAGE_RUN_TEXT "$(T_RUN)"
!define MUI_FINISHPAGE_RUN_FUNCTION RunApp
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Polish"
!insertmacro MUI_LANGUAGE "German"
!insertmacro MUI_LANGUAGE "French"
!insertmacro MUI_LANGUAGE "Spanish"
!insertmacro MUI_LANGUAGE "Italian"
!insertmacro MUI_LANGUAGE "PortugueseBR"
!insertmacro MUI_LANGUAGE "Dutch"
!insertmacro MUI_LANGUAGE "Czech"
!insertmacro MUI_LANGUAGE "Slovak"
!insertmacro MUI_LANGUAGE "Ukrainian"
!insertmacro MUI_LANGUAGE "Russian"
!insertmacro MUI_LANGUAGE "Turkish"
!insertmacro MUI_LANGUAGE "SimpChinese"
!include "langpage.nsh"
!ifdef LEGACY
  !include "win7.nsh"
!endif
!insertmacro MUI_RESERVEFILE_LANGDLL

LangString T_WELCOME ${LANG_POLISH} "Gamepad Calibration by Paker"
LangString T_WELCOME ${LANG_ENGLISH} "Gamepad Calibration by Paker"
LangString T_WELCOME_TEXT ${LANG_POLISH} "Darmowy program do testu i kalibracji padów z rodziny Paker.$\r$\n$\r$\nXbox, PS3, PS4, PS5, Switch: drift, martwa strefa, zakres drążków, triggery i wibracje.$\r$\n$\r$\nKliknij Dalej, aby kontynuować."
LangString T_WELCOME_TEXT ${LANG_ENGLISH} "A free gamepad test and calibration tool from the Paker family.$\r$\n$\r$\nXbox, PS3, PS4, PS5, Switch: drift, deadzone, stick range, triggers and rumble.$\r$\n$\r$\nClick Next to continue."
LangString T_FINISH ${LANG_POLISH} "Gotowe"
LangString T_FINISH ${LANG_ENGLISH} "Done"
LangString T_FINISH_TEXT ${LANG_POLISH} "Gamepad Calibration by Paker jest zainstalowany.$\r$\n$\r$\nProgram niczego nie wysyła z Twojego komputera."
LangString T_FINISH_TEXT ${LANG_ENGLISH} "Gamepad Calibration by Paker is installed.$\r$\n$\r$\nThe program sends nothing from your computer."
LangString T_RUN ${LANG_POLISH} "Uruchom Gamepad Calibration by Paker"
LangString T_RUN ${LANG_ENGLISH} "Run Gamepad Calibration by Paker"
LangString M_X64 ${LANG_POLISH} "Ten program wymaga 64-bitowego Windows 10 lub 11."
LangString M_X64 ${LANG_ENGLISH} "This program requires 64-bit Windows 10 or 11."
LangString M_SHORTCUT ${LANG_POLISH} "Skalibruje każdy pad"
LangString M_SHORTCUT ${LANG_ENGLISH} "Calibrates any gamepad"
LangString T_WELCOME ${LANG_GERMAN} "Gamepad-Kalibrierung by Paker"
LangString T_WELCOME_TEXT ${LANG_GERMAN} "Browser-Werkzeug: Gamepads von Xbox, PS3, PS4, PS5 und Switch testen und kalibrieren – Drift, Totzone, Stick-Bereich, Trigger, Vibration.$\r$\n$\r$\nKlicken Sie auf Weiter."
LangString T_FINISH ${LANG_GERMAN} "Fertig"
LangString T_FINISH_TEXT ${LANG_GERMAN} "Gamepad-Kalibrierung by Paker wurde installiert.$\r$\n$\r$\nDas Programm sendet nichts von Ihrem Computer."
LangString T_RUN ${LANG_GERMAN} "Gamepad-Kalibrierung by Paker starten"
LangString M_X64 ${LANG_GERMAN} "Dieses Programm benötigt Windows 10 oder 11 (64 Bit)."
LangString M_SHORTCUT ${LANG_GERMAN} "Kalibriert jedes Gamepad"
LangString T_WELCOME ${LANG_FRENCH} "Calibrage de manette by Paker"
LangString T_WELCOME_TEXT ${LANG_FRENCH} "Outil de navigateur : testez et calibrez les manettes Xbox, PS3, PS4, PS5 et Switch – dérive, zone morte, amplitude des sticks, gâchettes, vibration.$\r$\n$\r$\nCliquez sur Suivant pour continuer."
LangString T_FINISH ${LANG_FRENCH} "Terminé"
LangString T_FINISH_TEXT ${LANG_FRENCH} "Calibrage de manette by Paker est installé.$\r$\n$\r$\nLe programme n’envoie rien depuis votre ordinateur."
LangString T_RUN ${LANG_FRENCH} "Lancer Calibrage de manette by Paker"
LangString M_X64 ${LANG_FRENCH} "Ce programme nécessite Windows 10 ou 11 en 64 bits."
LangString M_SHORTCUT ${LANG_FRENCH} "Calibre toutes les manettes"
LangString T_WELCOME ${LANG_SPANISH} "Calibración de mando by Paker"
LangString T_WELCOME_TEXT ${LANG_SPANISH} "Herramienta de navegador: prueba y calibra mandos de Xbox, PS3, PS4, PS5 y Switch: deriva, zona muerta, recorrido de los sticks, gatillos y vibración.$\r$\n$\r$\nHaz clic en Siguiente para continuar."
LangString T_FINISH ${LANG_SPANISH} "Listo"
LangString T_FINISH_TEXT ${LANG_SPANISH} "Calibración de mando by Paker está instalado.$\r$\n$\r$\nEl programa no envía nada desde tu equipo."
LangString T_RUN ${LANG_SPANISH} "Ejecutar Calibración de mando by Paker"
LangString M_X64 ${LANG_SPANISH} "Este programa requiere Windows 10 u 11 de 64 bits."
LangString M_SHORTCUT ${LANG_SPANISH} "Calibra cualquier mando"
LangString T_WELCOME ${LANG_ITALIAN} "Calibrazione gamepad by Paker"
LangString T_WELCOME_TEXT ${LANG_ITALIAN} "Strumento per browser: testa e calibra i gamepad Xbox, PS3, PS4, PS5 e Switch – drift, zona morta, escursione delle levette, grilletti, vibrazione.$\r$\n$\r$\nFai clic su Avanti per continuare."
LangString T_FINISH ${LANG_ITALIAN} "Fine"
LangString T_FINISH_TEXT ${LANG_ITALIAN} "Calibrazione gamepad by Paker è installato.$\r$\n$\r$\nIl programma non invia nulla dal computer."
LangString T_RUN ${LANG_ITALIAN} "Avvia Calibrazione gamepad by Paker"
LangString M_X64 ${LANG_ITALIAN} "Questo programma richiede Windows 10 o 11 a 64 bit."
LangString M_SHORTCUT ${LANG_ITALIAN} "Calibra ogni gamepad"
LangString T_WELCOME ${LANG_PORTUGUESEBR} "Calibração de controle by Paker"
LangString T_WELCOME_TEXT ${LANG_PORTUGUESEBR} "Ferramenta de navegador: teste e calibre controles de Xbox, PS3, PS4, PS5 e Switch – drift, zona morta, alcance dos analógicos, gatilhos, vibração.$\r$\n$\r$\nClique em Avançar para continuar."
LangString T_FINISH ${LANG_PORTUGUESEBR} "Concluído"
LangString T_FINISH_TEXT ${LANG_PORTUGUESEBR} "Calibração de controle by Paker foi instalado.$\r$\n$\r$\nO programa não envia nada do seu computador."
LangString T_RUN ${LANG_PORTUGUESEBR} "Executar Calibração de controle by Paker"
LangString M_X64 ${LANG_PORTUGUESEBR} "Este programa requer Windows 10 ou 11 de 64 bits."
LangString M_SHORTCUT ${LANG_PORTUGUESEBR} "Calibra qualquer controle"
LangString T_WELCOME ${LANG_DUTCH} "Gamepadkalibratie by Paker"
LangString T_WELCOME_TEXT ${LANG_DUTCH} "Browsertool: test en kalibreer gamepads van Xbox, PS3, PS4, PS5 en Switch – drift, dode zone, stickbereik, triggers, trillen.$\r$\n$\r$\nKlik op Volgende om door te gaan."
LangString T_FINISH ${LANG_DUTCH} "Klaar"
LangString T_FINISH_TEXT ${LANG_DUTCH} "Gamepadkalibratie by Paker is geïnstalleerd.$\r$\n$\r$\nHet programma verzendt niets van uw computer."
LangString T_RUN ${LANG_DUTCH} "Gamepadkalibratie by Paker starten"
LangString M_X64 ${LANG_DUTCH} "Dit programma vereist 64-bits Windows 10 of 11."
LangString M_SHORTCUT ${LANG_DUTCH} "Kalibreert elke gamepad"
LangString T_WELCOME ${LANG_CZECH} "Kalibrace gamepadu by Paker"
LangString T_WELCOME_TEXT ${LANG_CZECH} "Nástroj v prohlížeči: test a kalibrace gamepadů Xbox, PS3, PS4, PS5 a Switch – drift, mrtvá zóna, rozsah páček, spouště, vibrace.$\r$\n$\r$\nPokračujte tlačítkem Další."
LangString T_FINISH ${LANG_CZECH} "Hotovo"
LangString T_FINISH_TEXT ${LANG_CZECH} "Kalibrace gamepadu by Paker je nainstalován.$\r$\n$\r$\nProgram z vašeho počítače nic neodesílá."
LangString T_RUN ${LANG_CZECH} "Spustit Kalibrace gamepadu by Paker"
LangString M_X64 ${LANG_CZECH} "Tento program vyžaduje 64bitový Windows 10 nebo 11."
LangString M_SHORTCUT ${LANG_CZECH} "Zkalibruje každý gamepad"
LangString T_WELCOME ${LANG_SLOVAK} "Kalibrácia gamepadu by Paker"
LangString T_WELCOME_TEXT ${LANG_SLOVAK} "Nástroj v prehliadači: test a kalibrácia gamepadov Xbox, PS3, PS4, PS5 a Switch – drift, mŕtva zóna, rozsah páčok, spúšte, vibrácie.$\r$\n$\r$\nPokračujte tlačidlom Ďalej."
LangString T_FINISH ${LANG_SLOVAK} "Hotovo"
LangString T_FINISH_TEXT ${LANG_SLOVAK} "Kalibrácia gamepadu by Paker je nainštalovaný.$\r$\n$\r$\nProgram z vášho počítača nič neodosiela."
LangString T_RUN ${LANG_SLOVAK} "Spustiť Kalibrácia gamepadu by Paker"
LangString M_X64 ${LANG_SLOVAK} "Tento program vyžaduje 64-bitový Windows 10 alebo 11."
LangString M_SHORTCUT ${LANG_SLOVAK} "Nakalibruje každý gamepad"
LangString T_WELCOME ${LANG_UKRAINIAN} "Калібрування геймпада by Paker"
LangString T_WELCOME_TEXT ${LANG_UKRAINIAN} "Інструмент у браузері: перевірка й калібрування геймпадів Xbox, PS3, PS4, PS5 і Switch – дрейф, мертва зона, діапазон стіків, тригери, вібрація.$\r$\n$\r$\nНатисніть «Далі», щоб продовжити."
LangString T_FINISH ${LANG_UKRAINIAN} "Готово"
LangString T_FINISH_TEXT ${LANG_UKRAINIAN} "Калібрування геймпада by Paker встановлено.$\r$\n$\r$\nПрограма нічого не надсилає з вашого комп’ютера."
LangString T_RUN ${LANG_UKRAINIAN} "Запустити Калібрування геймпада by Paker"
LangString M_X64 ${LANG_UKRAINIAN} "Для програми потрібна 64-бітна Windows 10 або 11."
LangString M_SHORTCUT ${LANG_UKRAINIAN} "Відкалібрує будь-який геймпад"
LangString T_WELCOME ${LANG_RUSSIAN} "Калибровка геймпада by Paker"
LangString T_WELCOME_TEXT ${LANG_RUSSIAN} "Инструмент в браузере: проверка и калибровка геймпадов Xbox, PS3, PS4, PS5 и Switch – дрейф, мёртвая зона, диапазон стиков, триггеры, вибрация.$\r$\n$\r$\nНажмите «Далее», чтобы продолжить."
LangString T_FINISH ${LANG_RUSSIAN} "Готово"
LangString T_FINISH_TEXT ${LANG_RUSSIAN} "Калибровка геймпада by Paker установлен.$\r$\n$\r$\nПрограмма ничего не отправляет с вашего компьютера."
LangString T_RUN ${LANG_RUSSIAN} "Запустить Калибровка геймпада by Paker"
LangString M_X64 ${LANG_RUSSIAN} "Для программы нужна 64-разрядная Windows 10 или 11."
LangString M_SHORTCUT ${LANG_RUSSIAN} "Откалибрует любой геймпад"
LangString T_WELCOME ${LANG_TURKISH} "Oyun Kumandası Kalibrasyonu by Paker"
LangString T_WELCOME_TEXT ${LANG_TURKISH} "Tarayıcı aracı: Xbox, PS3, PS4, PS5 ve Switch kumandalarını test edin ve kalibre edin – kayma, ölü bölge, analog aralığı, tetikler, titreşim.$\r$\n$\r$\nDevam etmek için İleri’ye tıklayın."
LangString T_FINISH ${LANG_TURKISH} "Bitti"
LangString T_FINISH_TEXT ${LANG_TURKISH} "Oyun Kumandası Kalibrasyonu by Paker kuruldu.$\r$\n$\r$\nProgram bilgisayarınızdan hiçbir şey göndermez."
LangString T_RUN ${LANG_TURKISH} "Oyun Kumandası Kalibrasyonu by Paker uygulamasını çalıştır"
LangString M_X64 ${LANG_TURKISH} "Bu program 64 bit Windows 10 veya 11 gerektirir."
LangString M_SHORTCUT ${LANG_TURKISH} "Her kumandayı kalibre eder"
LangString T_WELCOME ${LANG_SIMPCHINESE} "手柄校准 by Paker"
LangString T_WELCOME_TEXT ${LANG_SIMPCHINESE} "浏览器工具:测试和校准 Xbox、PS3、PS4、PS5 和 Switch 手柄——漂移、死区、摇杆范围、扳机和震动。$\r$\n$\r$\n点击“下一步”继续。"
LangString T_FINISH ${LANG_SIMPCHINESE} "完成"
LangString T_FINISH_TEXT ${LANG_SIMPCHINESE} "手柄校准 by Paker 已安装。$\r$\n$\r$\n本程序不会从您的电脑发送任何内容。"
LangString T_RUN ${LANG_SIMPCHINESE} "运行 手柄校准 by Paker"
LangString M_X64 ${LANG_SIMPCHINESE} "本程序需要 64 位 Windows 10 或 11。"
LangString M_SHORTCUT ${LANG_SIMPCHINESE} "校准任何手柄"

Function RunApp
  Exec '"$INSTDIR\${EXE}"'
FunctionEnd

Var PadDziala
Section "Program" SecMain
  SectionIn RO
  SetShellVarContext all
  FindWindow $PadDziala "PakerPadDesk" ; pad w tle: po aktualizacji ma wrócić
  nsExec::Exec 'taskkill /im PakerPad.exe /f'
  nsExec::Exec 'taskkill /im "${EXE}" /f'
  Sleep 400
  ; folder instalacji zawsze kończy się na „Gamepad Calibration by Paker” – odinstalowanie nie usunie cudzych plików
  ${GetFileName} "$INSTDIR" $0
  ${If} $0 != "Gamepad Calibration by Paker"
    StrCpy $INSTDIR "$INSTDIR\Gamepad Calibration by Paker"
  ${EndIf}
!ifdef LEGACY
  !insertmacro PakerInnaKopia "${UNINSTKEY}"
!endif
  SetOutPath "$INSTDIR"
  File /r /x "*.pdb" "${SRCDIR}\*.*"
  File "license.txt"
  WriteUninstaller "$INSTDIR\Odinstaluj.exe"

  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\${EXE}" "" "$INSTDIR\${EXE}"
  CreateShortCut "$SMPROGRAMS\Gamepad Calibration by Paker.lnk" "$INSTDIR\${EXE}" "" "$INSTDIR\${EXE}" 0 SW_SHOWNORMAL "" "$(M_SHORTCUT)"

  WriteRegStr HKLM "${UNINSTKEY}" "DisplayName" "${APPNAME}"
  WriteRegStr HKLM "${UNINSTKEY}" "DisplayIcon" "$INSTDIR\${EXE},0"
  WriteRegStr HKLM "${UNINSTKEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${UNINSTKEY}" "Publisher" "pakersoft.com"
  WriteRegStr HKLM "${UNINSTKEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTKEY}" "UninstallString" '"$INSTDIR\Odinstaluj.exe"'
  WriteRegStr HKLM "${UNINSTKEY}" "QuietUninstallString" '"$INSTDIR\Odinstaluj.exe" /S'
  WriteRegDWORD HKLM "${UNINSTKEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINSTKEY}" "NoRepair" 1
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  WriteRegDWORD HKLM "${UNINSTKEY}" "EstimatedSize" "$0"
  System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd

Function .onInstSuccess
  ${If} $PadDziala != 0 ; przez Eksploratora, żeby pad w tle nie dostał uprawnień administratora
    Exec '"$WINDIR\explorer.exe" "$INSTDIR\PakerPad.exe"'
  ${EndIf}
  ${GetParameters} $R0
  ClearErrors
  ${GetOptions} $R0 "/RUN" $R1
  ${IfNot} ${Errors}
    Exec '"$INSTDIR\${EXE}"'
  ${EndIf}
FunctionEnd

Function .onInit
  Call LangParse
!ifdef LEGACY
  ${IfNot} ${AtLeastWin7}
    MessageBox MB_ICONSTOP "$(M_WIN7)"
    Abort
  ${EndIf}
  ${If} ${RunningX64} ; ten sam wpis co wydanie 64-bitowe, żeby widział go Menedżer
    SetRegView 64
  ${EndIf}
!else
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "$(M_X64)"
    Abort
  ${EndIf}
  SetRegView 64
!endif
FunctionEnd

Function un.onInit
  !insertmacro MUI_UNGETLANGUAGE
  ${If} ${RunningX64}
    SetRegView 64
  ${EndIf}
FunctionEnd

Section "Uninstall"
  SetShellVarContext all
  nsExec::Exec 'taskkill /im PakerPad.exe /f'
  nsExec::Exec 'taskkill /im "${EXE}" /f'
  Sleep 300
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\${EXE}"
  DeleteRegKey HKLM "Software\Paker\Gamepad"
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "PakerPad"
  !insertmacro PakerUsunSkroty "$INSTDIR\${EXE}" all
  Delete "$SMPROGRAMS\Gamepad Calibration by Paker.lnk"
  !include "uninstall-files.nsh"
  Delete "$INSTDIR\license.txt"
  Delete "$INSTDIR\Odinstaluj.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKLM "${UNINSTKEY}"
  System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd
