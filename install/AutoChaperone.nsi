Unicode true
!include MUI2.nsh
!define MUI_ICON "..\src\overlay\SpaceCalibrator.ico"
!define MUI_UNICON "..\src\overlay\SpaceCalibrator.ico"
!include LogicLib.nsh
!include x64.nsh
!ifndef BUILD_ROOT
!define BUILD_ROOT "..\bin"
!endif
!ifndef OUT_FILE
!define OUT_FILE "BetterSpaceCalibrator-1.5.1-ac.4-Setup.exe"
!endif
!define A "${BUILD_ROOT}\artifacts\Release"
!define D "${BUILD_ROOT}\driver_01spacecalibrator"
!define ROOT "$PROGRAMFILES64\SpaceCalibrator-AutoChaperone"
!define EXT "$INSTDIR\driver_01spacecalibrator"
!define APP "$INSTDIR\SpaceCalibrator.exe"
!define UN "Software\Microsoft\Windows\CurrentVersion\Uninstall"
!define KEY "${UN}\SpaceCalibrator.AutoChaperone"
!define USERKEY "Software\SpaceCalibrator.AutoChaperone.Setup"
!define TITLE "Better Space Calibrator 1.5.1-ac.4"
!define LINK "$SMPROGRAMS\Better Space Calibrator.lnk"
Name "${TITLE}"
OutFile "${OUT_FILE}"
InstallDir "${ROOT}"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
VIProductVersion 1.5.1.4
VIAddVersionKey ProductName "${TITLE}"
VIAddVersionKey FileDescription "Better Space Calibrator Setup (x64)"
VIAddVersionKey FileVersion "1.5.1.4"
VIAddVersionKey ProductVersion "1.5.1-ac.4"
VIAddVersionKey LegalCopyright "Space Calibrator contributors, MIT"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${A}\LICENSE"
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE English
!insertmacro MUI_LANGUAGE SimpChinese
!macro L id en zh
LangString ${id} ${LANG_ENGLISH} "${en}"
LangString ${id} ${LANG_SIMPCHINESE} "${zh}"
!macroend
!insertmacro L Busy 'Close SteamVR and Space Calibrator first. Windows x64 and PowerShell are required.' '请先退出 SteamVR 和 Space Calibrator。需要 64 位 Windows 和可用的 PowerShell。'
!insertmacro L Conflict 'Existing Space Calibrator or occupied destination. Back up and uninstall the existing edition before retrying.' '检测到已有版本或安装位置被占用。请先备份并自行卸载旧版，再重试。'
!insertmacro L Failed 'Check SteamVR installation, overlay registrations and permissions. Installation stopped.' '请检查 SteamVR 安装、其他版本的面板注册和访问权限。安装已停止。'
!insertmacro L Recover 'Could not verify cleanup. Keep SteamVR closed and retry the uninstaller from the same Windows account.' '无法确认清理结果。请保持 SteamVR 关闭，使用安装时的 Windows 账号重试本版卸载器。'
Var vr
!macro stop msg
MessageBox MB_OK|MB_ICONSTOP "$(${msg})" /SD IDOK
SetErrorLevel 1
Abort
!macroend
!macro guard
${IfNot} ${RunningX64}
!insertmacro stop Busy
${EndIf}
SetRegView 64
nsExec::ExecToLog `"$SYSDIR\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "if(Get-Process vrserver,vrmonitor,vrcompositor,vrstartup,SpaceCalibrator -ErrorAction SilentlyContinue){exit 1}; exit 0"`
Pop $0
${If} $0 != 0
!insertmacro stop Busy
${EndIf}
!macroend
!macro old view
SetRegView ${view}
ReadRegStr $0 HKLM "${UN}\OpenVRSpaceCalibrator" "UninstallString"
StrCmp $0 '' 0 collision
ReadRegStr $0 HKLM "${UN}\Steam App 3368750" "InstallLocation"
StrCmp $0 '' 0 collision
ReadRegStr $0 HKLM 'Software\SpaceCalibrator\Main' ''
StrCmp $0 '' 0 collision
!macroend
!macro probe fail
nsExec::ExecToStack '"${APP}" -openvrpath'
Pop $0
Pop $vr
StrCmp $0 0 0 ${fail}
StrCmp $vr '' ${fail}
IfFileExists '$vr\bin\win64\vrpathreg.exe' 0 ${fail}
!macroend
!macro run arg fail
nsExec::ExecToLog '"${APP}" ${arg}'
Pop $0
StrCmp $0 0 0 ${fail}
!macroend
!macro driver cmd fail
nsExec::ExecToLog '"$vr\bin\win64\vrpathreg.exe" ${cmd} "${EXT}"'
Pop $0
StrCmp $0 0 0 ${fail}
!macroend
!macro cleanup
ClearErrors
Delete '$INSTDIR\LICENSE'
Delete '$INSTDIR\README'
Delete '$INSTDIR\SpaceCalibrator.exe'
Delete '$INSTDIR\openvr_api.dll'
Delete '$INSTDIR\manifest.vrmanifest'
Delete '$INSTDIR\icon.png'
Delete '$INSTDIR\taskbar_icon.png'
Delete '$INSTDIR\Chinese.ttf'
Delete '$INSTDIR\Chinese-LICENSE.txt'
Delete '$INSTDIR\THIRD-PARTY.txt'
Delete '$INSTDIR\QuickStart.txt'
Delete '${EXT}\driver.vrdrivermanifest'
Delete '${EXT}\resources\driver.vrresources'
Delete '${EXT}\resources\settings\default.vrsettings'
Delete '${EXT}\bin\win64\driver_01spacecalibrator.dll'
IfErrors recovery
Delete '$INSTDIR\Uninstall.exe'
Delete '$INSTDIR\ac-owner.txt'
DeleteRegKey HKLM '${KEY}'
DeleteRegKey HKCU '${USERKEY}'
Delete '${LINK}'
SetOutPath '$TEMP'
RMDir '${EXT}\bin\win64'
RMDir '${EXT}\bin'
RMDir '${EXT}\resources\settings'
RMDir '${EXT}\resources'
RMDir '${EXT}'
RMDir '$INSTDIR'
!macroend
Section
!insertmacro guard
StrCpy $INSTDIR '${ROOT}'
!insertmacro old 32
!insertmacro old 64
ReadRegStr $0 HKLM '${KEY}' 'InstallLocation'
StrCmp $0 '' 0 collision
IfFileExists '$INSTDIR\.' collision
IfFileExists '${LINK}' collision
nsExec::ExecToLog `"$SYSDIR\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$$ErrorActionPreference='Stop'; if($$env:VR_OVERRIDE -or $$env:VR_PATHREG_OVERRIDE){exit 1}; $$d=Get-Content -Raw -Encoding UTF8 -LiteralPath (Join-Path $$env:LOCALAPPDATA 'openvr\openvrpaths.vrpath')|ConvertFrom-Json; if(!$$d.runtime){exit 1}; foreach($$p in $$d.external_drivers){if($$p -match 'space[-_ ]?calibrat'){exit 12}; if($$p){$$f=Join-Path $$p 'driver.vrdrivermanifest'; if((Test-Path -LiteralPath $$f) -and ([IO.File]::ReadAllText($$f) -match 'space[-_ ]?calibrat')){exit 12}}}; exit 0"`
Pop $0
StrCmp $0 12 collision
StrCmp $0 0 0 fail
ClearErrors
SetOverwrite off
SetOutPath '$INSTDIR'
IfErrors rollback
File '${A}\LICENSE'
File '${A}\README'
File '${A}\SpaceCalibrator.exe'
File '${A}\openvr_api.dll'
File '${A}\manifest.vrmanifest'
File '${A}\icon.png'
File '${A}\taskbar_icon.png'
File '${A}\Chinese.ttf'
File '${A}\Chinese-LICENSE.txt'
File '${A}\THIRD-PARTY.txt'
File '${A}\QuickStart.txt'
SetOutPath '${EXT}'
IfErrors rollback
File '${D}\driver.vrdrivermanifest'
SetOutPath '${EXT}\resources'
IfErrors rollback
File '${D}\resources\driver.vrresources'
SetOutPath '${EXT}\resources\settings'
IfErrors rollback
File '${D}\resources\settings\default.vrsettings'
SetOutPath '${EXT}\bin\win64'
IfErrors rollback
File '${D}\bin\win64\driver_01spacecalibrator.dll'
SetOutPath '$INSTDIR'
IfErrors rollback
!insertmacro probe rollback
IfFileExists '$vr\drivers\01spacecalibrator\.' olddriver
IfFileExists '$vr\drivers\000spacecalibrator\.' olddriver
IfFileExists '$vr\drivers\spacecalibrator\.' olddriver
ClearErrors
WriteUninstaller '$INSTDIR\Uninstall.exe'
FileOpen $1 '$INSTDIR\ac-owner.txt' w
FileWrite $1 'SCAC-1.5.1-ac.4'
FileClose $1
WriteRegStr HKLM '${KEY}' 'DisplayName' '${TITLE}'
WriteRegStr HKLM '${KEY}' 'DisplayVersion' '1.5.1-ac.4'
WriteRegStr HKLM '${KEY}' 'DisplayIcon' '${APP}'
WriteRegStr HKLM '${KEY}' 'InstallLocation' '$INSTDIR'
WriteRegStr HKLM '${KEY}' 'UninstallString' '$\"$INSTDIR\Uninstall.exe$\"'
WriteRegStr HKCU '${USERKEY}' 'InstallLocation' '$INSTDIR'
CreateShortCut '${LINK}' '${APP}'
IfErrors rollback
!insertmacro driver adddriver rollback
!insertmacro run -installmanifest driverback
!insertmacro run -activatemultipledrivers manifestback
Goto done
manifestback:
!insertmacro run -removemanifest recovery
driverback:
!insertmacro driver removedriver recovery
rollback:
!insertmacro cleanup
fail:
!insertmacro stop Failed
olddriver:
!insertmacro cleanup
collision:
!insertmacro stop Conflict
recovery:
!insertmacro stop Recover
done:
SectionEnd
Section Uninstall
!insertmacro guard
StrCmp $INSTDIR '${ROOT}' 0 recovery
ReadRegStr $0 HKLM '${KEY}' 'InstallLocation'
StrCmp $0 $INSTDIR 0 recovery
ReadRegStr $0 HKCU '${USERKEY}' 'InstallLocation'
StrCmp $0 $INSTDIR 0 recovery
ClearErrors
FileOpen $1 '$INSTDIR\ac-owner.txt' r
FileRead $1 $0
FileClose $1
IfErrors recovery
StrCmp $0 'SCAC-1.5.1-ac.4' 0 recovery
SetOutPath '$INSTDIR'
!insertmacro probe recovery
!insertmacro run -removemanifest recovery
!insertmacro driver removedriver recovery
!insertmacro cleanup
Goto done
recovery:
!insertmacro stop Recover
done:
SectionEnd
