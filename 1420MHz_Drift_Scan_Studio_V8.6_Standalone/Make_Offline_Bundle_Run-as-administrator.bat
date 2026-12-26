@echo off
rem SPDX-License-Identifier: AGPL-3.0-only
rem Part of the 1420MHz Drift Scan Studio (from RadioScope) - Copyright (C) 2026 Andrew Thornett. GNU AGPL-3.0: see LICENSE.txt.
rem ======================================================================
rem  RadioScope V8.9 - make the Windows offline bundle
rem  Run ONCE on a Windows PC WITH internet. It downloads everything that
rem  _1_INSTALL_1420MHZ_DRIFT_SCAN_STUDIO_RUN_AS_ADMINISTRATOR.bat would download (Miniforge3,
rem  the conda-forge packages, the SDR driver modules and two Python wheels)
rem  into the folder EzRA_GUI_offline\windows next to this file, with the
rem  licences and the source-code notice. V2.6: it then makes one ZIP of the whole
rem  Standalone folder with the bundle inside (the self-contained bundle); on the
rem  other computer unzip it and run the installer - it needs no internet.
rem  It does not change an existing 1420MHz Drift Scan Studio installation.
rem ======================================================================
setlocal EnableExtensions
set "PYTHONUTF8=1"
rem RadioScope V9.3: only 1420MHz Drift Scan Studio's own Python packages are used, not ones installed for your user
rem account in %APPDATA%\Python (they could be other versions)
set "PYTHONNOUSERSITE=1"
title 1420MHz Drift Scan Studio offline bundle maker
cd /d "%~dp0"

set "B=%~dp0EzRA_GUI_offline\windows"
set "TM=%TEMP%\EzRA_GUI_bundle_mf"
echo "%TM%" | find " " >nul && set "TM=%SystemDrive%\EzRA_GUI_bundle_tmp"
set "MFURL=https://github.com/conda-forge/miniforge/releases/download/25.11.0-0/Miniforge3-Windows-x86_64.exe"

echo.
echo  1420MHz Drift Scan Studio offline bundle maker (Windows)
echo  -----------------------------------------
echo  I will now download everything the Standalone installer needs, so that
echo  1420MHz Drift Scan Studio can later be installed on a computer WITHOUT internet:
echo  Miniforge3, the Python packages, the SoapySDR receiver modules and two
echo  Python wheels, with their licences and a notice saying where their source
echo  code is.
echo.
echo  This needs an internet connection and takes several minutes (often 10-20).
echo  The bundle is about 0.5-1 GB and goes into:
echo    %B%
echo  A temporary copy of Miniforge3 is installed in %TM% and removed at the end.
echo  Your existing 1420MHz Drift Scan Studio installation is not changed.
echo.

if not exist "%B%" goto nooldbundle
echo  An older bundle is in %B% - it is removed first.
rmdir /s /q "%B%"
:nooldbundle
if exist "%TM%" rmdir /s /q "%TM%"
mkdir "%B%\pkgs" "%B%\wheels" >nul 2>&1

echo [1/6] Downloading Miniforge3 (about 90 MB)...
set "MF=%B%\Miniforge3-Windows-x86_64.exe"
powershell -NoProfile -ExecutionPolicy Bypass -Command "[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12; $ProgressPreference='SilentlyContinue'; Invoke-WebRequest -UseBasicParsing -Uri '%MFURL%' -OutFile '%MF%'"
if not exist "%MF%" curl.exe -L -o "%MF%" "%MFURL%"
if not exist "%MF%" goto fail_dl

set "GOT="
for /f "usebackq delims=" %%H in (`powershell -NoProfile -Command "(Get-FileHash -Algorithm SHA256 -LiteralPath '%MF%').Hash.ToLower()"`) do set "GOT=%%H"
if /i not "%GOT%"=="92df4871de8838c5651aa799aff9cdf2c770e1d0695e4654a5419640802b6b4c" (
  echo  The downloaded Miniforge3 is NOT the published 25.11.0-0 file ^(SHA-256 differs^) - stopping.
  del "%MF%" >nul 2>&1
  pause
  exit /b 1
)
echo [2/6] Installing a temporary Miniforge3 into %TM% (a few minutes) ...
start /wait "" "%MF%" /InstallationType=JustMe /RegisterPython=0 /AddToPath=0 /S /D=%TM%
if not exist "%TM%\python.exe" goto fail_mf
call "%TM%\Scripts\activate.bat" "%TM%"
if errorlevel 1 goto fail_mf

echo [3/6] Installing the Python packages there, exactly as the installer does
echo       (the longest step - several minutes, with long pauses).
call conda install -y -c conda-forge "python>=3.10,<3.14" numpy scipy pyqt pyqtgraph pyyaml matplotlib python-sounddevice pyzmq astropy h5py pandas plotly seaborn opencv pyserial soapysdr
if errorlevel 1 goto fail_pkg
echo [4/6] SDR driver modules (a missing one is skipped):
for %%M in (soapysdr-module-rtlsdr soapysdr-module-airspy soapysdr-module-hackrf soapysdr-module-sdrplay3 soapysdr-module-plutosdr soapysdr-module-lms7 soapysdr-module-bladerf soapysdr-module-airspyhf soapysdr-module-uhd rtl-sdr airspy limesuite hackrf airspyhf libiio bladerf uhd) do (
  echo    - %%M
  call conda install -y -c conda-forge %%M >nul 2>&1 || echo      ^(not available - skipped^)
)

echo [5/6] Recording the exact package list and downloading every package into the bundle...
call conda list --explicit --md5 > "%B%\packages_explicit.txt"
set "CONDA_PKGS_DIRS=%B%\pkgs"
call conda create -y -p "%TM%\envs\rs_download" --download-only --file "%B%\packages_explicit.txt"
set "CONDA_PKGS_DIRS="
python -m pip download --no-input -d "%B%\wheels" "pyrtlsdr<0.4" "setuptools<82"
if errorlevel 1 goto fail_pip

echo [6/6] Licences, the source-code notice and tidying up...
python "%~dp0ezra_gui\offline_bundle.py" finish "%B%" "%TM%" "%B%\pkgs" "%TM%\pkgs"
set "RC=%errorlevel%"
copy /y "%~dp0LICENSE.txt" "%B%\EzRA_GUI_LICENSE.txt" >nul
copy /y "%~dp0LICENSING.txt" "%B%\EzRA_GUI_LICENSING.txt" >nul
rem 1420MHz Drift Scan Studio V2.6: the self-contained bundle - one ZIP of this whole folder with the bundle inside
if "%RC%"=="0" (
  echo [6/6] Making the self-contained ZIP of the whole Standalone folder ^(a few minutes^)...
  "%TM%\python.exe" "%~dp0ezra_gui\offline_bundle.py" zip "%~dp0." Windows
)
call conda deactivate >nul 2>&1
rmdir /s /q "%TM%" >nul 2>&1
if not "%RC%"=="0" goto fail_finish

echo.
echo  ===============================================================
echo   Offline bundle finished:
echo     %B%
echo   The self-contained ZIP (named above) holds this whole folder with the
echo   bundle inside. Copy that ZIP to the other computer, unzip it and
echo   run _1_INSTALL_1420MHZ_DRIFT_SCAN_STUDIO_RUN_AS_ADMINISTRATOR.bat - it installs from
echo   the bundle, with no internet. Give SOURCES_AND_LICENCES.txt with
echo   the bundle.
echo  ===============================================================
pause
exit /b 0

:fail_dl
echo.
echo  Could not download Miniforge3. Check the internet connection and try again.
goto failend
:fail_mf
echo.
echo  The temporary Miniforge3 did not install into %TM%.
echo  Run this file again.
goto failend
:fail_pkg
echo.
echo  The Python packages could not be downloaded. See the messages above.
goto failend
:fail_pip
echo.
echo  The Python wheels could not be downloaded. See the messages above.
goto failend
:fail_finish
echo.
echo  The bundle is not complete (see the WARNING above). Run this again.
goto failend
:failend
call conda deactivate >nul 2>&1
if exist "%TM%" rmdir /s /q "%TM%" >nul 2>&1
pause
exit /b 1
