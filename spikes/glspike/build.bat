@echo off
:: Builds the Task 0 device spike (spikes\glspike) for Symbian^3/Anna/Belle
:: (Qt 4.7.4 SDK, GCCE) and produces an unsigned glspike.sis next to this file.
:: Adapted from Symbisend's build_symbian.bat. In-source build only.
:: Usage: build.bat [release|debug]   (default: release)
setlocal
set PROJDIR=%~dp0
set CONF=%1
if "%CONF%"=="" set CONF=release

call C:\QtSDK\Symbian\SDKs\Symbian3Qt474\env.bat
pushd "%PROJDIR%"

qmake.exe glspike.pro -r -spec symbian-sbsv2 "CONFIG+=%CONF%" || goto :fail
make %CONF%-gcce -w || goto :fail
:: -o: create only the unsigned package (no capabilities are needed, but this
:: keeps the spike's packaging identical to Symbisend's).
if exist glspike.sis del glspike.sis
make sis QT_SIS_TARGET=%CONF%-gcce QT_SIS_OPTIONS=-o || goto :fail
:: createpackage names it glspike_unsigned.sis; keep the usual name.
move /y glspike_unsigned.sis glspike.sis >nul || goto :fail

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
