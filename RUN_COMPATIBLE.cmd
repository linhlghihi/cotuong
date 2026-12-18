@echo off
setlocal
cd /d "%~dp0"
set "game_exe=%~dp0build\vs\x64\Release\cotuong.exe"
if not exist "%game_exe%" set "game_exe=%~dp0cotuong.exe"
if not exist "%game_exe%" (
  echo Release executable not found. Open GAME_CT.sln, select Release x64, then Rebuild Solution.
  pause
  exit /b 1
)
"%game_exe%" --no-vsync --no-msaa
