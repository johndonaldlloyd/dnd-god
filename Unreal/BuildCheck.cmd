@echo off
setlocal
if not defined UE_ROOT set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.6"
set "BUILD=%UE_ROOT%\Engine\Build\BatchFiles\Build.bat"
set "PROJECT=%~dp0Stillwater.uproject"
set "LOG=%~dp0Saved\BuildCheck.log"
if not exist "%~dp0Saved" mkdir "%~dp0Saved"
if not exist "%~dp0Saved" exit /b 1
echo Building StillwaterEditor. Output goes to "%LOG%"
call :compile >"%LOG%" 2>&1
set "RESULT=%ERRORLEVEL%"
type "%LOG%"
if "%RESULT%"=="0" (echo PASS: StillwaterEditor built.) else (echo FAIL: Check "%LOG%")
if /i not "%~1"=="--no-pause" pause
exit /b %RESULT%

:compile
if not exist "%PROJECT%" (
  echo Missing "%PROJECT%"
  exit /b 1
)
if not exist "%BUILD%" (
  echo Missing "%BUILD%". Install UE 5.6 or set UE_ROOT.
  exit /b 1
)
call "%BUILD%" StillwaterEditor Win64 Development -Project="%PROJECT%" -WaitMutex
if errorlevel 1 exit /b 1
if not exist "%~dp0Binaries\Win64\UnrealEditor-Stillwater.dll" (
  echo Expected Stillwater editor module missing.
  exit /b 1
)
exit /b 0
