@echo off
rem Avvia il launcher TOTO (scelta del gioco). Log in run_log.txt
cd /d "%~dp0build-release"
if not exist TOTO.exe (echo [TOTO] Prima esegui build_windows.bat & pause & exit /b 1)
start "" TOTO.exe
