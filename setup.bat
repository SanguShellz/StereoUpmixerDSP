@echo off
rem One-time: download the foobar2000 SDK into .\sdk (needs Windows 10/11 and an internet connection).
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup.ps1"
if errorlevel 1 (
  echo.
  echo Setup did not finish. See the message above.
  pause
  exit /b 1
)
pause
