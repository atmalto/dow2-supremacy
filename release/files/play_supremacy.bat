@echo off
rem Starts Retribution with Supremacy on, through Steam: a directly started game cannot log in online.
rem Arguments given to this file are passed on to the game.
setlocal

set "steam="
for /f "tokens=2,*" %%a in ('reg query "HKCU\Software\Valve\Steam" /v SteamExe 2^>nul') do set "steam=%%b"
if not defined steam (
  echo Steam was not found.
  pause
  exit /b 1
)
set "steam=%steam:/=\%"
start "" "%steam%" -applaunch 56400 -dev -supremacy %*
