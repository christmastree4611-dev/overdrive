@echo off
setlocal
cd /d "%~dp0"
set "GAME=%~dp0Builds\RoomCode\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\Crossworld\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\RaceHUD\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\BayCity\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\Sakura\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\Belvedere\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\Starling\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\Upside\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\GoldenVale\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\Riptide\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\Atlas\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\Lumen\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\Airshow\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\LaunchPad\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\RushHour\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\Gridline\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\Breakers\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\Coastline\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\Festival\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\Tour\Windows\Overdrive.exe"
if not exist "%GAME%" set "GAME=%~dp0Builds\First\Windows\Overdrive.exe"
if exist "%GAME%" (
  start "Overdrive" "%GAME%" -windowed -ResX=2304 -ResY=1296 %*
  exit /b
)
if not defined UE57_ROOT set "UE57_ROOT=C:\Program Files\UE_5.7"
start "Overdrive" "%UE57_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0Overdrive.uproject" -game -windowed -ResX=1920 -ResY=1080 -NoSplash %*
