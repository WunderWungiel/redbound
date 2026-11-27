@echo off
:: Builds redbound.pro for Symbian^3/Anna/Belle (Qt 4.7.4 SDK, GCCE) and
:: produces redbound.sis (self-signed) in the repository root.
:: Adapted from Symbisend's build_symbian.bat. In-source build only.
:: Usage: build_symbian.bat [release|debug] [unsigned]   (default: release)
:: Run from cmd or PowerShell, not Git Bash.
setlocal
set ROOT=%~dp0
set CONF=release
set UNSIGNED=
:args
if "%1"=="" goto :argsdone
if /i "%1"=="release" set CONF=release
if /i "%1"=="debug" set CONF=debug
if /i "%1"=="unsigned" set UNSIGNED=1
shift
goto :args
:argsdone

if not exist "%ROOT%third_party\ka3d\include\config\linux\config.h" (
    echo KA3D is not set up. Run: bash scripts/setup-ka3d.sh
    goto :fail
)

call C:\QtSDK\Symbian\SDKs\Symbian3Qt474\env.bat
pushd "%ROOT%"

qmake.exe redbound.pro -r -spec symbian-sbsv2 "CONFIG+=%CONF%" || goto :fail
make %CONF%-gcce -w || goto :fail

if exist redbound.sis del redbound.sis
if defined UNSIGNED (
    make sis QT_SIS_TARGET=%CONF%-gcce QT_SIS_OPTIONS=-o || goto :fail
    move /y redbound_unsigned.sis redbound.sis >nul || goto :fail
) else (
    make sis QT_SIS_TARGET=%CONF%-gcce || goto :fail
)

echo.
echo === Build OK ===
dir /b *.sis
popd
exit /b 0

:fail
echo.
echo === Build FAILED ===
popd
exit /b 1
