@echo off
:: Builds the port menu spike (spikes\menuspike) for Symbian^3/Anna/Belle
:: (Qt 4.7.4 SDK, GCCE) and produces an unsigned menuspike.sis, or with
:: "raster" menuspike-raster.sis (QApplication::setGraphicsSystem("raster")),
:: next to this file. Adapted from build_symbian.bat. In-source build only.
:: Usage: build.bat [raster]
:: Run from cmd or PowerShell, not Git Bash.
setlocal
set PROJDIR=%~dp0
set CONF=release
set RASTER=
if /i "%1"=="raster" set RASTER=1

call C:\QtSDK\Symbian\SDKs\Symbian3Qt474\env.bat
pushd "%PROJDIR%"

if defined RASTER (
    qmake.exe menuspike.pro -r -spec symbian-sbsv2 "CONFIG+=%CONF%" "DEFINES+=SPIKE_RASTER" || goto :fail
    set OUT=menuspike-raster.sis
) else (
    qmake.exe menuspike.pro -r -spec symbian-sbsv2 "CONFIG+=%CONF%" || goto :fail
    set OUT=menuspike.sis
)
:: The define only changes main.cpp: touch it so the other build's object is not reused.
copy /b main.cpp +,, >nul
make %CONF%-gcce -w || goto :fail

if exist menuspike_unsigned.sis del menuspike_unsigned.sis
:: -o: unsigned package only (createpackage names it menuspike_unsigned.sis).
make sis QT_SIS_TARGET=%CONF%-gcce QT_SIS_OPTIONS=-o || goto :fail
move /y menuspike_unsigned.sis %OUT% >nul || goto :fail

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
