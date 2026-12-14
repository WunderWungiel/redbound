@echo off
:: Builds redbound.pro for Symbian^3/Anna/Belle (Qt 4.7.4 SDK, GCCE) and
:: produces redbound-<version>-symbian.sis (self-signed) or, with "unsigned",
:: redbound-<version>-symbian-unsigned.sis in the repository root.
:: Adapted from Symbisend's build_symbian.bat. In-source build only.
:: Usage: build_symbian.bat [release|debug] [unsigned]   (default: release, self-signed)
:: Run from cmd or PowerShell, not Git Bash.
setlocal
set ROOT=%~dp0
set CONF=release
set UNSIGNED=
:: The version comes from the "VERSION = x.y.z" line of redbound.pro.
set APPVERSION=
for /f "tokens=3" %%v in ('findstr /b /c:"VERSION = " "%ROOT%redbound.pro"') do set APPVERSION=%%v
if not defined APPVERSION (
    echo No "VERSION = " line in redbound.pro.
    goto :fail
)
:args
if "%1"=="" goto :argsdone
if /i "%1"=="release" set CONF=release
if /i "%1"=="debug" set CONF=debug
if /i "%1"=="unsigned" set UNSIGNED=1
shift
goto :args
:argsdone

if not exist "%ROOT%third_party\ka3d\include\config\linux\config.h" (
    echo KA3D is not set up. Run from Git Bash: bash scripts/setup-ka3d.sh
    goto :fail
)

call C:\QtSDK\Symbian\SDKs\Symbian3Qt474\env.bat
pushd "%ROOT%"

qmake.exe redbound.pro -r -spec symbian-sbsv2 "CONFIG+=%CONF%" || goto :fail
:: make only tracks qml.qrc, not the files it lists, so always regenerate the resource.
if exist qrc_qml.cpp del qrc_qml.cpp
make %CONF%-gcce -w || goto :fail

if exist redbound.sis del redbound.sis
if exist redbound_unsigned.sis del redbound_unsigned.sis
if defined UNSIGNED (
    rem -o: unsigned package only (createpackage names it redbound_unsigned.sis).
    make sis QT_SIS_TARGET=%CONF%-gcce QT_SIS_OPTIONS=-o || goto :fail
    set OUT=redbound-%APPVERSION%-symbian-unsigned.sis
    set BUILT=redbound_unsigned.sis
) else (
    rem Self-signed with the SDK's default certificate.
    make sis QT_SIS_TARGET=%CONF%-gcce || goto :fail
    set OUT=redbound-%APPVERSION%-symbian.sis
    set BUILT=redbound.sis
)
move /y %BUILT% %OUT% >nul || goto :fail

echo.
echo === Build OK ===
echo %OUT%
popd
exit /b 0

:fail
echo.
echo === Build FAILED ===
popd
exit /b 1
