Unicode true
RequestExecutionLevel user
SetCompressor /SOLID lzma
Name "Ursus R0.3.0-beta.1 (build ${BUILD})"
OutFile "Ursus-R0.3.0-beta.1-Setup.exe"
InstallDir "$LOCALAPPDATA\Ursus\R0.3.0-beta.1-build-${BUILD}"
ShowInstDetails show
!include "MUI2.nsh"

!define MUI_WELCOMEPAGE_TEXT "Install the Windows beta in a new, writable folder. Keep your previous version and scores separate.$\r$\n$\r$\nNo administrator access is needed. To remove Ursus, back up your scores and settings, then delete the installed folder."
!insertmacro MUI_PAGE_WELCOME
!define MUI_DIRECTORYPAGE_TEXT_TOP "Choose a new or empty folder. Setup will leave existing installations and settings alone."
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\Ursus.exe"
!define MUI_FINISHPAGE_SHOWREADME "$INSTDIR"
!define MUI_FINISHPAGE_SHOWREADME_TEXT "Open the Ursus folder"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_LANGUAGE "English"

Function CheckFolder
  IfFileExists "$INSTDIR\*.*" 0 done
  FindFirst $0 $1 "$INSTDIR\*.*"
  loop:
    StrCmp $1 "" empty
    StrCmp $1 "." next
    StrCmp $1 ".." next
    FindClose $0
    Abort
  next:
    FindNext $0 $1
    Goto loop
  empty:
    FindClose $0
  done:
FunctionEnd

Function .onVerifyInstDir
  Call CheckFolder
FunctionEnd

Section
  Call CheckFolder
  SetOutPath "$INSTDIR"
  SetOverwrite off
  ClearErrors
  File /r "payload\*.*"
  IfErrors 0 done
  Abort "Could not install all files. Try a new writable folder."
  done:
SectionEnd
