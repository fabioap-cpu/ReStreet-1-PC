@echo off
setlocal
cd /d "%~dp0"
if not exist assets\default.xbe (
  echo Put your own USA default.xbe in assets\default.xbe before building.
  exit /b 1
)
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (echo Visual Studio Build Tools were not found. & exit /b 1)
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR (echo Install Desktop development with C++. & exit /b 1)
call "%VSDIR%\Common7\Tools\VsDevCmd.bat" -arch=amd64 -host_arch=amd64 >nul
if errorlevel 1 exit /b 1
set "VSCMAKE=%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake"
set "PATH=%VSCMAKE%\CMake\bin;%VSCMAKE%\Ninja;%VSDIR%\VC\Tools\Llvm\x64\bin;%PATH%"
if exist "%ProgramFiles%\LLVM\bin\clang++.exe" set "PATH=%ProgramFiles%\LLVM\bin;%PATH%"
if not exist third_party\dlss\lib\nvsdk_ngx_d.lib (
  powershell -NoProfile -ExecutionPolicy Bypass -File scripts\download-sdks.ps1
  if errorlevel 1 exit /b 1
)
cmake --preset release -DFS1_DIAGNOSTICS=OFF
if errorlevel 1 exit /b 1
cmake --build out\build\release -j 4
exit /b %errorlevel%
