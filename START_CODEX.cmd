@echo off
setlocal
pushd "%~dp0"
powershell.exe -NoProfile -File "%~dp0Start-Codex.ps1"
set "rc=%errorlevel%"
popd
if not "%rc%"=="0" (
  echo Launcher failed or Codex exited. See START_HERE.md for safe manual CLI and app start.
  pause
)
exit /b %rc%
