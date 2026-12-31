@echo off
setlocal
if not defined UE_ROOT set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.6"
set "BUILD=%UE_ROOT%\Engine\Build\BatchFiles\Build.bat"
set "EDITOR=%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe"
set "PROJECT=%~dp0Stillwater.uproject"
if not exist "%BUILD%" goto missing
if not exist "%EDITOR%" goto missing
call "%BUILD%" StillwaterEditor Win64 Development -Project="%PROJECT%" -WaitMutex
if errorlevel 1 (
  echo Editor build failed. Check the build output above.
  pause
  exit /b 1
)
start "" "%EDITOR%" "%PROJECT%"
exit /b 0
:missing
echo Install Unreal Engine 5.6 or set UE_ROOT to its installation folder.
pause
exit /b 1
