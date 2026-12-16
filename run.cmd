@echo off
setlocal
cd /d "%~dp0"
where cl.exe >nul 2>&1 && goto build
set "finder=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%finder%" goto missing
for /f "usebackq tokens=*" %%i in (`"%finder%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "vsroot=%%i"
if not defined vsroot goto missing
call "%vsroot%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
if errorlevel 1 exit /b 1
:build
if not exist build mkdir build
cl.exe /nologo /std:c++17 /EHsc /W4 /O2 /utf-8 main.cpp /Fobuild\main.obj /Fe:build\tiger.exe
if errorlevel 1 exit /b 1
build\tiger.exe
exit /b %errorlevel%
:missing
echo Install Microsoft C++ Build Tools with Desktop development with C++ and Windows SDK.
exit /b 1
