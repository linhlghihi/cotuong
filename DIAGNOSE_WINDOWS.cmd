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
set "game_log=%~dp0performance-windows.txt"
>"%game_log%" echo GAME_CT Windows performance report
>>"%game_log%" echo %date% %time%
>>"%game_log%" echo Executable: %game_exe%
powershell -NoProfile -Command "Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion | Format-Table -AutoSize" >>"%game_log%" 2>&1
for %%S in (menu board) do (
  call :measure %%S default
  if errorlevel 1 goto failed
  call :measure %%S no-vsync
  if errorlevel 1 goto failed
  call :measure %%S compatible
  if errorlevel 1 goto failed
)
findstr /c:"Performance build: 2026-12-05-ui1" "%game_log%" >nul
if errorlevel 1 (
  echo This executable is outdated. Rebuild Release x64 from the updated source.
  goto failed
)
echo Finished. Send performance-windows.txt from this folder.
pause
exit /b 0
:measure
set "game_args=--smoke"
if "%~1"=="board" set "game_args=%game_args% --demo"
if "%~2"=="no-vsync" set "game_args=%game_args% --no-vsync"
if "%~2"=="compatible" set "game_args=%game_args% --no-vsync --no-msaa"
echo Measuring %~1 / %~2 ... Please leave the game window visible.
>>"%game_log%" echo --- %~1 / %~2 ---
"%game_exe%" %game_args% >>"%game_log%" 2>&1
exit /b %errorlevel%
:failed
echo Test failed. See performance-windows.txt for details.
pause
exit /b 1
