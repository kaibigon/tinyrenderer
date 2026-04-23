@echo off
setlocal

rem Usage:
rem   run.bat                      -> build Release, run
rem   run.bat Debug                -> build Debug, run
rem   run.bat Release arg1 arg2    -> build Release, run with args

set "CONFIG=%~1"
if /I "%CONFIG%"=="Debug" (
  shift
) else if /I "%CONFIG%"=="Release" (
  shift
) else if /I "%CONFIG%"=="RelWithDebInfo" (
  shift
) else if /I "%CONFIG%"=="MinSizeRel" (
  shift
) else (
  set "CONFIG=Release"
)

call "%~dp0build.bat" %CONFIG%
if errorlevel 1 exit /b 1

set "EXE=%~dp0build-ninja\tinyrenderer.exe"
if not exist "%EXE%" (
  echo Could not find built executable: "%EXE%"
  exit /b 1
)

"%EXE%" %*

