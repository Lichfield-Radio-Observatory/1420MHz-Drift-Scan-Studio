@echo off
rem SPDX-License-Identifier: AGPL-3.0-only
rem Part of the 1420MHz Drift Scan Studio (from RadioScope) - Copyright (C) 2026 Andrew Thornett. GNU AGPL-3.0: see LICENSE.txt.
rem ======================================================================
rem  1420MHz Drift Scan Studio - one-time installer (Windows 10/11, 64-bit)
rem  Installs a private Python (Miniforge, conda-forge) with everything the
rem  program needs, including SoapySDR receiver drivers. GNU Radio is NOT
rem  needed and is not installed. Nothing is added to your PATH.
rem ======================================================================
setlocal EnableExtensions
rem RadioScope V6.2: Python UTF-8 mode, so names in any language can be saved in data files
set "PYTHONUTF8=1"
rem RadioScope V9.3: only 1420MHz Drift Scan Studio's own Python packages are used, not ones installed for your user
rem account in %APPDATA%\Python (they could be other versions)
set "PYTHONNOUSERSITE=1"
title 1420MHz Drift Scan Studio installer
cd /d "%~dp0"

set "RT=%LOCALAPPDATA%\EzRA_GUI\miniforge3"
echo "%RT%" | find " " >nul && set "RT=%SystemDrive%\EzRA_GUI_runtime\miniforge3"
rem Reuse the Python already installed for RA Suite (version 1.x), if present
if not exist "%RT%\python.exe" if exist "%LOCALAPPDATA%\RadioScope\miniforge3\python.exe" set "RT=%LOCALAPPDATA%\RadioScope\miniforge3"
if not exist "%RT%\python.exe" if exist "%LOCALAPPDATA%\RA_Suite\miniforge3\python.exe" set "RT=%LOCALAPPDATA%\RA_Suite\miniforge3"
if not exist "%RT%\python.exe" if exist "%SystemDrive%\RA_Suite_runtime\miniforge3\python.exe" set "RT=%SystemDrive%\RA_Suite_runtime\miniforge3"

rem RadioScope V8.9: offline bundle (made by Make_Offline_Bundle_Run-as-administrator.bat) next to this file
set "OFF=%~dp0EzRA_GUI_offline\windows"
set "OFFLINE="
if exist "%OFF%\Miniforge3-Windows-x86_64.exe" if exist "%OFF%\packages_explicit.txt" if exist "%OFF%\pkgs" set "OFFLINE=1"

echo.
echo  1420MHz Drift Scan Studio Standalone installer
echo  -------------------------------
echo  I will now install the software for the Standalone version of 1420MHz Drift Scan Studio:
echo  a private copy of Python (Miniforge3, from conda-forge), the Python packages
echo  1420MHz Drift Scan Studio uses and the SoapySDR receiver drivers. GNU Radio is not needed.
echo.
echo  This is quite a lengthy process. The first time it is done on a computer it
echo  takes several minutes (usually 5-15) and needs an internet connection (not
echo  with an offline bundle) and about 2 GB of disk space. You only need to do it
echo  once. Please leave this window open until it says "Installation finished".
echo.
echo  Python runtime folder: %RT%
if defined OFFLINE (
  echo  Offline bundle found in EzRA_GUI_offline\windows: everything is installed
  echo  from it and no internet connection is needed.
)
echo.

if exist "%RT%\python.exe" goto havepy

rem RadioScope V5.5: a fixed Miniforge release (25.11.0, Python 3.12), so a newer Miniforge with an
rem untested Python is not picked up
set "MF=%TEMP%\Miniforge3-Windows-x86_64.exe"
if not defined OFFLINE goto mfdownload
set "MF=%OFF%\Miniforge3-Windows-x86_64.exe"
echo [1/4] Using Miniforge3 from the offline bundle.
goto mfready
:mfdownload
echo [1/4] Downloading Miniforge3 (about 90 MB) - this can take a minute or two...
powershell -NoProfile -ExecutionPolicy Bypass -Command "[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12; $ProgressPreference='SilentlyContinue'; Invoke-WebRequest -UseBasicParsing -Uri 'https://github.com/conda-forge/miniforge/releases/download/25.11.0-0/Miniforge3-Windows-x86_64.exe' -OutFile '%MF%'"
if not exist "%MF%" curl.exe -L -o "%MF%" "https://github.com/conda-forge/miniforge/releases/download/25.11.0-0/Miniforge3-Windows-x86_64.exe"
if not exist "%MF%" goto dlfail

:mfready
rem 1420MHz Drift Scan Studio V8.6 BETA (audit F21): the installer must be exactly the published Miniforge 25.11.0-0
set "MF_SHA=92df4871de8838c5651aa799aff9cdf2c770e1d0695e4654a5419640802b6b4c"
set "GOT="
for /f "usebackq delims=" %%H in (`powershell -NoProfile -Command "(Get-FileHash -Algorithm SHA256 -LiteralPath '%MF%').Hash.ToLower()"`) do set "GOT=%%H"
if /i not "%GOT%"=="%MF_SHA%" goto hashfail
echo       SHA-256 checked (%GOT:~0,16%...) - this is the published Miniforge3 25.11.0-0.
echo [2/4] Installing Miniforge3 into %RT% (a few minutes; the window may look idle) ...
start /wait "" "%MF%" /InstallationType=JustMe /RegisterPython=0 /AddToPath=0 /S /D=%RT%
if not exist "%RT%\python.exe" goto instfail
if not defined OFFLINE del "%MF%" >nul 2>&1

:havepy
call "%RT%\Scripts\activate.bat" "%RT%"
if errorlevel 1 goto instfail

if defined OFFLINE goto offinst
echo [3/4] Installing Python packages (Qt, numpy, scipy, plotting, audio, astronomy).
echo       This is the longest step - several minutes, with long pauses between messages.
rem RadioScope V5.5: Python kept below 3.14 (tested with 3.11 to 3.13); an existing 3.10-3.13 is left as it is
call conda install -y -c conda-forge "python>=3.10,<3.14" numpy scipy pyqt pyqtgraph pyyaml matplotlib python-sounddevice pyzmq astropy h5py pandas plotly seaborn opencv pyserial soapysdr
if errorlevel 1 (
  echo.
  echo  Package installation reported an error. Trying the essential packages only...
  call conda install -y -c conda-forge "python>=3.10,<3.14" numpy scipy pyqt pyqtgraph pyyaml matplotlib soapysdr
  if errorlevel 1 goto pkgfail
)

echo [4/4] Installing SDR drivers (SoapySDR modules and receiver libraries). A missing one is skipped.
for %%M in (soapysdr-module-rtlsdr soapysdr-module-airspy soapysdr-module-hackrf soapysdr-module-sdrplay3 soapysdr-module-plutosdr soapysdr-module-lms7 soapysdr-module-bladerf soapysdr-module-airspyhf soapysdr-module-uhd rtl-sdr airspy limesuite hackrf airspyhf libiio bladerf uhd) do (
  echo    - %%M
  call conda install -y -c conda-forge %%M >nul 2>&1 || echo      ^(not available - skipped^)
)
rem RadioScope V9.4: conda-forge has no Windows build of the SDRplay module, so say what that means
if not exist "%RT%\Library\lib\SoapySDR\modules0.8\sdrPlaySupport.dll" (
  echo.
  echo    Note: the SDRplay module ^(soapysdr-module-sdrplay3^) is not made for Windows by
  echo    conda-forge, because it needs SDRplay's own, non-free API. This is expected and
  echo    nothing is wrong with this PC. SDRplay receivers ^(RSPduo, RSP1A, RSP2, RSPdx^) are
  echo    opened by the program's own direct driver: install the SDRplay API from
  echo    www.sdrplay.com/api and check that its service is running.
  echo.
)
rem RadioScope V5.2: pyrtlsdr 0.4 and later need rtlsdr_set_dithering, which the conda RTL-SDR library lacks
python -m pip install --no-input "pyrtlsdr<0.4" "setuptools<82" >nul 2>&1
if errorlevel 1 echo    (pyrtlsdr could not be installed - RTL-SDRs still work through SoapySDR)
goto pkgsdone

:offinst
rem RadioScope V8.9: the exact package list of the bundle, from its own package files, with no internet
echo [3/4] Installing the Python packages and SDR driver modules from the offline bundle.
echo       This is the longest step - several minutes, with long pauses between messages.
if not exist "%RT%\pkgs" mkdir "%RT%\pkgs"
python "%~dp0ezra_gui\offline_bundle.py" verify "%OFF%"
if errorlevel 1 goto offfail
xcopy /y /q "%OFF%\pkgs\*" "%RT%\pkgs\" >nul
call conda install -y --offline --file "%OFF%\packages_explicit.txt"
if errorlevel 1 goto offfail
echo [4/4] Installing pyrtlsdr from the offline bundle...
python -m pip install --no-input --no-index --find-links "%OFF%\wheels" "pyrtlsdr<0.4" "setuptools<82" >nul 2>&1

:pkgsdone
> "%~dp0ra_runtime.txt" echo %RT%
rem V3.2 (audit F21): the exact packages and builds now installed, so this installation can be reproduced
call conda list --explicit --md5 > "%~dp0installed_packages_lock.txt" 2>nul
python -m pip freeze >> "%~dp0installed_packages_lock.txt" 2>nul

echo.
echo  Checking the installation...
python "%~dp0ezra_gui\ezra_gui.py" --selftest
rem RadioScope V5.4: the result of the check decides what is reported
if errorlevel 1 goto testfail
echo.
echo  ===============================================================
echo   Installation finished. Start 1420MHz Drift Scan Studio with
echo   _2_RUN_1420MHZ_DRIFT_SCAN_STUDIO.bat
echo   (you can make a desktop shortcut to it).
echo  ===============================================================
pause
exit /b 0

:hashfail
echo.
echo  The Miniforge3 installer is NOT the published file (its SHA-256 differs):
echo     expected %MF_SHA%
echo     found    %GOT%
echo  It may be damaged or replaced. It has not been run.
if not defined OFFLINE del "%MF%" >nul 2>&1
echo  Run this installer again; if this keeps happening, download Miniforge3-Windows-x86_64.exe
echo  (release 25.11.0-0) yourself from https://github.com/conda-forge/miniforge/releases
pause
exit /b 1

:dlfail
echo.
echo  Could not download Miniforge. Check the internet connection, or download
echo  Miniforge3-Windows-x86_64.exe yourself from
echo  https://github.com/conda-forge/miniforge/releases and save it as
echo  %MF%
echo  then run this installer again.
pause
exit /b 1

:instfail
echo.
echo  Miniforge did not install into %RT%.
echo  Delete that folder if it exists, then run
echo  _1_INSTALL_1420MHZ_DRIFT_SCAN_STUDIO_RUN_AS_ADMINISTRATOR.bat again.
pause
exit /b 1

:testfail
echo.
echo  ===============================================================
echo   The installation check found a problem (see the lines marked
echo   MISSING or FAILED above). 1420MHz Drift Scan Studio may not start, or some tabs
echo   may not work. Run _1_INSTALL_1420MHZ_DRIFT_SCAN_STUDIO_RUN_AS_ADMINISTRATOR.bat again; if the problem
echo   stays, see "Troubleshooting" in the manual.
echo  ===============================================================
pause
exit /b 1

:offfail
echo.
echo  The packages could not be installed from the offline bundle (see above).
echo  Make the bundle again with Make_Offline_Bundle_Run-as-administrator.bat,
echo  or remove the EzRA_GUI_offline folder to install from the internet.
pause
exit /b 1

:pkgfail
echo.
echo  The Python packages could not be installed. See the messages above.
pause
exit /b 1
