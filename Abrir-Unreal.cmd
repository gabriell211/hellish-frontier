@echo off
setlocal
cd /d "%~dp0"
set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
if not "%~1"=="" set "UE_ROOT=%~1"
if not exist "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" (
 echo Unreal 5.9 nao encontrada. Passe a pasta da engine como primeiro argumento.
 echo Exemplo: Abrir-Unreal.cmd "D:\Epic Games\UE_5.9"
 pause
 exit /b 1
)
call "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" HellishFrontierEditor Win64 Development -Project="%CD%\HellishFrontier.uproject" -WaitMutex
if errorlevel 1 (
 echo Nao foi possivel compilar. Confira o log acima e as ferramentas C++ da Unreal.
 pause
 exit /b 1
)
start "" "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%CD%\HellishFrontier.uproject" -log
