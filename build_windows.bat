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

rem Dumps first: no point downloading the toolchain without them.
set "AF=dumps\Rally de Africa (Japan).cue"
set "EU=dumps\Rally de Europe (Japan).cue"
if not exist "%AF%" (echo [TOTO] Manca / missing "%AF%" - vedi / see dumps\README.txt & pause & exit /b 1)
if not exist "%EU%" (echo [TOTO] Manca / missing "%EU%" - vedi / see dumps\README.txt & pause & exit /b 1)

call :find_toolchain
if defined TC goto :have_toolchain

echo.
echo [TOTO] Toolchain retcomm non trovata / retcomm toolchain not found.
echo        Posso scaricarla io in retcomm-toolchain\ (circa 200 MB).
echo        I can download it into retcomm-toolchain\ (about 200 MB).
choice /C SYN /N /M "Scaricare ora? / Download now? [S/Y = si/yes, N = no] "
if errorlevel 3 goto :no_toolchain
set "TC_URL=https://github.com/RetroPortingToolKit/RetroPorting-Toolchains/releases/latest/download/cmake-clang-v1-windows-x64.zip"
set "TC_ZIP=%HERE%retcomm-toolchain\toolchain-download.zip"
if not exist "%HERE%retcomm-toolchain" mkdir "%HERE%retcomm-toolchain"
echo [TOTO] Download in corso / downloading...
powershell -NoProfile -ExecutionPolicy Bypass -Command "$ProgressPreference='SilentlyContinue'; [Net.ServicePointManager]::SecurityProtocol='Tls12'; Invoke-WebRequest -UseBasicParsing -Uri $env:TC_URL -OutFile $env:TC_ZIP"
if errorlevel 1 goto :download_failed
if not exist "%TC_ZIP%" goto :download_failed
echo [TOTO] Estrazione / extracting...
tar -xf "%TC_ZIP%" -C "%HERE%retcomm-toolchain"
if errorlevel 1 powershell -NoProfile -ExecutionPolicy Bypass -Command "Expand-Archive -Force -Path $env:TC_ZIP -DestinationPath '%HERE%retcomm-toolchain'"
del "%TC_ZIP%" >nul 2>&1
call :find_toolchain
if defined TC goto :have_toolchain

:download_failed
echo [TOTO] Download o estrazione non riusciti / download or extraction failed.
:no_toolchain
echo        Scaricala a mano - vedi retcomm-toolchain\README.txt
echo        Download it by hand - see retcomm-toolchain\README.txt
pause & exit /b 1

:have_toolchain
echo [TOTO] Toolchain: %TC%
call "%TC%\env.bat"
set "PSXRECOMP_TOOLCHAIN_DIR=%TC%"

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

exit /b 0

rem ---- subroutines ----
:find_toolchain
set "TC="
for %%D in ("%TOTO_TOOLCHAIN%" "%HERE%retcomm-toolchain" "%HERE%..\retcomm-toolchain" "%HERE%..\..\retcomm-toolchain" "C:\retcomm-toolchain") do (
  if not defined TC if exist "%%~D\env.bat" set "TC=%%~fD"
)
rem The zip extracted into its own subfolder of retcomm-toolchain\ works too.
if not defined TC for /d %%D in ("%HERE%retcomm-toolchain\*") do (
  if not defined TC if exist "%%~D\env.bat" set "TC=%%~fD"
)
exit /b 0
