@echo off
setlocal EnableExtensions
cd /d "%~dp0"
chcp 65001 >nul
if not defined OUT_EULER_CMAKE set "OUT_EULER_CMAKE=E:\OUT_BUILD_TOOLS\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not defined OUT_EULER_NINJA set "OUT_EULER_NINJA=E:\OUT_BUILD_TOOLS\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
if not defined OUT_EULER_VCVARS set "OUT_EULER_VCVARS=E:\OUT_BUILD_TOOLS\VC\Auxiliary\Build\vcvars64.bat"
call "%OUT_EULER_VCVARS%"
if errorlevel 1 exit /b %errorlevel%
powershell -NoProfile -ExecutionPolicy Bypass -File tools\gate03_run.ps1 %*
exit /b %errorlevel%
