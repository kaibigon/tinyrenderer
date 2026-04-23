@echo off
setlocal enabledelayedexpansion

rem Usage:
rem   build.bat            -> Release build
rem   build.bat Debug      -> Debug build
rem   build.bat Release    -> Release build

set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=Release"

set "BUILD_DIR=build-ninja"

cmake -S . -B "%BUILD_DIR%" -G Ninja -DCMAKE_BUILD_TYPE=%CONFIG% -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
if errorlevel 1 exit /b 1

cmake --build "%BUILD_DIR%"
if errorlevel 1 exit /b 1

echo.
echo Built %CONFIG% in %BUILD_DIR%
exit /b 0

