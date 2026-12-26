@echo off
echo Building dss3d.dll  %DATE% %TIME%
cd /d "%~dp0"
if exist dss3d.dll del dss3d.dll
set VCVARS=
set "VSW=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSW%" goto novswhere
"%VSW%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%TEMP%\dss_vs.txt"
set /p VSPATH=<"%TEMP%\dss_vs.txt"
echo vswhere: %VSPATH%
if exist "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%VSPATH%\VC\Auxiliary\Build\vcvars64.bat"
:novswhere
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS goto mingw
echo Using Visual C++: %VCVARS%
call "%VCVARS%"
where cl
if errorlevel 1 goto nocl
cl /nologo /O2 /Ot /MT /EHsc /std:c++17 /LD dss3d.cpp /Fe:dss3d.dll
if exist dss3d.dll goto ok
echo Visual C++ build failed
goto mingw
:nocl
echo cl.exe not found - Visual Studio needs the "Desktop development with C++" workload
:mingw
set GXX=
for %%D in (C:\msys64\ucrt64\bin C:\msys64\mingw64\bin C:\msys64\clang64\bin C:\mingw64\bin C:\TDM-GCC-64\bin C:\w64devkit\bin) do if not defined GXX if exist "%%D\g++.exe" set "GXX=%%D\g++.exe"
if not defined GXX goto fail
echo Using %GXX%
for %%G in ("%GXX%") do set "PATH=%%~dpG;%PATH%"
"%GXX%" -O3 -march=x86-64-v2 -std=c++17 -shared -static -s -o dss3d.dll dss3d.cpp
if exist dss3d.dll goto ok
:fail
echo BUILD FAILED - no working C++ compiler found.
echo Install Visual Studio "Desktop development with C++", or in an MSYS2 UCRT64 shell: pacman -S mingw-w64-ucrt-x86_64-gcc
exit /b 1
:ok
echo BUILD OK
dir dss3d.dll
exit /b 0
