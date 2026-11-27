@echo off
:: Desktop test harness: builds tests\tests.pro with Qt 4.8.1 MinGW (g++ 4.4,
:: -std=gnu++98) in build-tests\ and runs every test_*.exe.
:: Fails if the build fails or any test exits non-zero.
setlocal enabledelayedexpansion
set ROOT=%~dp0
set PATH=C:\QtSDK\Desktop\Qt\4.8.1\mingw\bin;C:\QtSDK\mingw\bin;%PATH%

if not exist "%ROOT%build-tests" mkdir "%ROOT%build-tests"
pushd "%ROOT%build-tests"

qmake ..\tests\tests.pro -r || goto :fail
mingw32-make || goto :fail

set FAILED=0
for /d %%d in (test_*) do (
    if exist "%%d\release\%%d.exe" (
        echo.
        echo === %%d ===
        "%%d\release\%%d.exe"
        if errorlevel 1 (
            echo === %%d FAILED ===
            set FAILED=1
        )
    )
)
if not "!FAILED!"=="0" goto :fail

echo.
echo === Tests OK ===
popd
exit /b 0

:fail
echo.
echo === Tests FAILED ===
popd
exit /b 1
