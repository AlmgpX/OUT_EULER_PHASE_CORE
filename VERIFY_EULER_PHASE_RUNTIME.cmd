@echo off
setlocal EnableExtensions
cd /d "%~dp0"
chcp 65001 >nul
if not defined OUT_EULER_CMAKE for /f "delims=" %%C in ('where cmake 2^>nul') do if not defined OUT_EULER_CMAKE set "OUT_EULER_CMAKE=%%C"
if not defined OUT_EULER_CMAKE if exist "E:\OUT_BUILD_TOOLS\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" set "OUT_EULER_CMAKE=E:\OUT_BUILD_TOOLS\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not defined OUT_EULER_VCVARS if exist "E:\OUT_BUILD_TOOLS\VC\Auxiliary\Build\vcvars64.bat" set "OUT_EULER_VCVARS=E:\OUT_BUILD_TOOLS\VC\Auxiliary\Build\vcvars64.bat"
if not defined OUT_EULER_VCVARS if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" for /f "usebackq delims=" %%I in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "OUT_EULER_VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat"
if defined OUT_EULER_VCVARS call "%OUT_EULER_VCVARS%"
if not defined OUT_EULER_NINJA if exist "E:\OUT_BUILD_TOOLS\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe" set "OUT_EULER_NINJA=E:\OUT_BUILD_TOOLS\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
powershell -NoProfile -ExecutionPolicy Bypass -File tools\scale_profile.ps1 %*
exit /b %errorlevel%
