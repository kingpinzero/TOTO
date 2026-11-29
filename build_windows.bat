@echo off
rem ==========================================================
rem  TOTO - build per Windows
rem  1. Metti i TUOI dump in dumps\ :
rem       dumps\Rally de Africa (Japan).cue + .bin
rem       dumps\Rally de Europe (Japan).cue + .bin
rem  2. Toolchain retcomm (zip da RetroPorting-Toolchains), cercata in:
rem       %%TOTO_TOOLCHAIN%%, .\retcomm-toolchain, ..\retcomm-toolchain,
rem       ..\..\retcomm-toolchain, C:\retcomm-toolchain
rem  Risultato: build-release\TOTO.exe
rem ==========================================================
setlocal
set "HERE=%~dp0"
cd /d "%HERE%"

set "TC="
for %%D in ("%TOTO_TOOLCHAIN%" "%HERE%retcomm-toolchain" "%HERE%..\retcomm-toolchain" "%HERE%..\..\retcomm-toolchain" "C:\retcomm-toolchain") do (
  if not defined TC if exist "%%~D\env.bat" set "TC=%%~fD"
)
rem The zip extracted into its own subfolder of retcomm-toolchain\ works too.
if not defined TC for /d %%D in ("%HERE%retcomm-toolchain\*") do (
  if not defined TC if exist "%%~D\env.bat" set "TC=%%~fD"
)
if not defined TC (
  echo [TOTO] Toolchain retcomm non trovata / retcomm toolchain not found.
  echo        Estraila in retcomm-toolchain\ - vedi retcomm-toolchain\README.txt
  echo        Extract it into retcomm-toolchain\ - see retcomm-toolchain\README.txt
  pause & exit /b 1
)
call "%TC%\env.bat"
set "PSXRECOMP_TOOLCHAIN_DIR=%TC%"

set "AF=dumps\Rally de Africa (Japan).cue"
set "EU=dumps\Rally de Europe (Japan).cue"
if not exist "%AF%" (echo [TOTO] Manca / missing "%AF%" - vedi / see dumps\README.txt & pause & exit /b 1)
if not exist "%EU%" (echo [TOTO] Manca / missing "%EU%" - vedi / see dumps\README.txt & pause & exit /b 1)

echo [TOTO] Il log completo viene scritto in build_log.txt
type nul > build_log.txt

rem Prima volta: traduce i due giochi in C partendo dai tuoi dischi.
if not exist "generated\SLPS_016.01_dispatch.c" (
  echo [TOTO] Generazione codice Rally de Africa dal tuo disco...
  "%RETCOMM_PYTHON%" psxrecomp\psxrecomp_cli.py generate --config game.toml --project-root . --disc "%AF%" --no-toolchain-download >> build_log.txt 2>&1
  if errorlevel 1 goto :fail
)
if not exist "generated_europe\SLPS_026.79_dispatch.c" (
  echo [TOTO] Generazione codice Rally de Europe dal tuo disco...
  "%RETCOMM_PYTHON%" psxrecomp\psxrecomp_cli.py generate --config TOTO-Europe.game.toml --project-root . --disc "%EU%" --no-toolchain-download >> build_log.txt 2>&1
  if errorlevel 1 goto :fail
)

echo [TOTO] Compilazione in corso... (la prima volta richiede parecchi minuti)
"%RETCOMM_PYTHON%" psxrecomp\psxrecomp_cli.py rebuild --config game.toml --project-root . --build-dir build-release --no-pgo --no-toolchain-download >> build_log.txt 2>&1
if errorlevel 1 goto :fail
rem TOTO: build every target (TOTO-Africa, TOTO-Europe and the TOTO.exe picker)
cmake --build build-release >> build_log.txt 2>&1
if errorlevel 1 goto :fail
goto :ok
:fail
(
  powershell -NoProfile -Command "Get-Content build_log.txt -Tail 30"
  echo.
  echo [TOTO] Build FALLITA. Controlla build_log.txt
  pause
  exit /b 1
)
:ok
echo.
echo [TOTO] Fatto! Avvia la collezione con play.bat (oppure build-release\TOTO.exe)
pause
