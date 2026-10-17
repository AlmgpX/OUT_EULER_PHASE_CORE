@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "VSLANG=1033"
powershell -NoProfile -ExecutionPolicy Bypass -File tools\begin_run.ps1
if errorlevel 1 goto failed
if not defined OUT_EULER_CMAKE for /f "delims=" %%C in ('where cmake 2^>nul') do if not defined OUT_EULER_CMAKE set "OUT_EULER_CMAKE=%%C"
if not defined OUT_EULER_CMAKE if exist "E:\OUT_BUILD_TOOLS\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" set "OUT_EULER_CMAKE=E:\OUT_BUILD_TOOLS\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not defined OUT_EULER_CMAKE (
  echo CMake NOT RUN: install CMake or set OUT_EULER_CMAKE.
  goto failed
)
where cl >nul 2>nul
if errorlevel 1 (
  if not defined OUT_EULER_VCVARS if exist "E:\OUT_BUILD_TOOLS\VC\Auxiliary\Build\vcvars64.bat" set "OUT_EULER_VCVARS=E:\OUT_BUILD_TOOLS\VC\Auxiliary\Build\vcvars64.bat"
  if not defined OUT_EULER_VCVARS if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" for /f "usebackq delims=" %%I in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "OUT_EULER_VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat"
)
if defined OUT_EULER_VCVARS call "%OUT_EULER_VCVARS%"
if errorlevel 1 goto failed
where cl >nul 2>nul
if errorlevel 1 (
  echo MSVC x64 tools NOT RUN: set OUT_EULER_VCVARS or use an x64 Developer Prompt.
  exit /b 2
)
if not defined OUT_EULER_NINJA if exist "E:\OUT_BUILD_TOOLS\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe" set "OUT_EULER_NINJA=E:\OUT_BUILD_TOOLS\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
if defined OUT_EULER_NINJA (
  "%OUT_EULER_CMAKE%" -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_MAKE_PROGRAM=%OUT_EULER_NINJA%"
) else (
  "%OUT_EULER_CMAKE%" -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
)
if errorlevel 1 goto failed
"%OUT_EULER_CMAKE%" --build build --config Release
if errorlevel 1 goto failed
if not exist results mkdir results
powershell -NoProfile -ExecutionPolicy Bypass -File tools\machine_info.ps1
if errorlevel 1 goto failed
build\out_euler_phase_tests.exe --out results
if errorlevel 1 goto failed
for %%I in ("%OUT_EULER_CMAKE%") do set "OUT_EULER_CTEST=%%~dpIctest.exe"
"%OUT_EULER_CMAKE%" -E chdir build "%OUT_EULER_CTEST%" --output-on-failure -C Release
if errorlevel 1 goto failed
build\out_euler_phase_bench.exe results
if errorlevel 1 goto failed
build\out_euler_phase_compare.exe results
if errorlevel 1 goto failed
echo Verification complete. See results\euler_phase_report.txt
exit /b 0
:failed
powershell -NoProfile -ExecutionPolicy Bypass -File tools\partial_report.ps1
echo Verification FAILED. Uncompleted report stages remain NOT RUN; previous results are archived.
exit /b 1
