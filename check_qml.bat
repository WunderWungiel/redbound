@echo off
:: QML load check (plan 2026-12-14, Task 2): builds tests\qml_check with the
:: Qt Simulator's Qt 4.7.4 MinGW (it ships com.nokia.symbian 1.1) in
:: build-qml\ and runs it. Prints "=== QML OK ===" or "=== QML FAILED ===".
:: Run from cmd or PowerShell, not Git Bash.
setlocal
set ROOT=%~dp0
set PATH=C:\QtSDK\Simulator\Qt\mingw\bin;C:\QtSDK\mingw\bin;%PATH%

if not exist "%ROOT%build-qml" mkdir "%ROOT%build-qml"
pushd "%ROOT%build-qml"

qmake ..\tests\qml_check\qml_check.pro || goto :fail
:: The QML is compiled into the binary through qml.qrc; make only tracks
:: qml.qrc, not the files it lists, so always regenerate the resource.
if exist release\qrc_qml.cpp del release\qrc_qml.cpp
if exist release\qrc_qml.o del release\qrc_qml.o
mingw32-make || goto :fail
release\qml_check.exe || goto :fail

echo.
echo === QML OK ===
popd
exit /b 0

:fail
echo.
echo === QML FAILED ===
popd
exit /b 1
