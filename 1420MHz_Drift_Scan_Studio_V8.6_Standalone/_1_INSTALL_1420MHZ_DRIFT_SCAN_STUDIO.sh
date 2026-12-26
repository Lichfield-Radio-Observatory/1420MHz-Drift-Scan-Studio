#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-only
# Part of the 1420MHz Drift Scan Studio (from RadioScope) - Copyright (C) 2026 Andrew Thornett. GNU AGPL-3.0: see LICENSE.txt.
# ======================================================================
#  1420MHz Drift Scan Studio Standalone - one-time installer for Linux and macOS (new in V5.5)
#  Installs a private Python (Miniforge, conda-forge) with everything 1420MHz Drift Scan Studio needs, including the
#  SoapySDR receiver drivers - the same packages as _1_INSTALL_1420MHZ_DRIFT_SCAN_STUDIO_RUN_AS_ADMINISTRATOR.bat on Windows. GNU Radio is NOT
#  needed. Nothing is added to your PATH or shell start-up files.
#  Run it from a terminal in this folder:   sh _1_INSTALL_1420MHZ_DRIFT_SCAN_STUDIO.sh
# ======================================================================
cd "$(dirname "$0")" || exit 1
export PYTHONUTF8=1      # V6.2: Python UTF-8 mode, so names in any language can be saved
export PYTHONNOUSERSITE=1   # V9.3: only 1420MHz Drift Scan Studio's own packages, not ones in ~/.local (other versions)
HERE="$(pwd)"
RT="${EZRA_GUI_RUNTIME:-$HOME/.ezra_gui/miniforge3}"
[ -x "$RT/bin/python" ] || { [ -x "$HOME/.radioscope/miniforge3/bin/python" ] && RT="$HOME/.radioscope/miniforge3"; }  # V1.5: RadioScope Standalone's Python, if installed
OS="$(uname -s)"
ARCH="$(uname -m)"
case "$OS" in
  Linux)  MFOS=Linux ;;
  Darwin) MFOS=MacOSX ;;
  *) echo " This installer is for Linux and macOS. On Windows use _1_INSTALL_1420MHZ_DRIFT_SCAN_STUDIO_RUN_AS_ADMINISTRATOR.bat."; exit 1 ;;
esac
case "$ARCH" in
  x86_64|amd64) MFARCH=x86_64 ;;
  arm64|aarch64) if [ "$MFOS" = MacOSX ]; then MFARCH=arm64; else MFARCH=aarch64; fi ;;
  *) echo " Unsupported processor: $ARCH"; exit 1 ;;
esac

# RadioScope V8.9: offline bundle (made by Make_Offline_Bundle.sh) next to this file
OFF="$HERE/EzRA_GUI_offline/$MFOS-$MFARCH"
OFFLINE=
if [ -s "$OFF/Miniforge3-$MFOS-$MFARCH.sh" ] && [ -s "$OFF/packages_explicit.txt" ] && [ -d "$OFF/pkgs" ]; then OFFLINE=1; fi

echo
echo " 1420MHz Drift Scan Studio Standalone installer ($OS, $ARCH)"
echo " ------------------------------------------------"
echo " I will now install the software for the Standalone version of 1420MHz Drift Scan Studio:"
echo " a private copy of Python (Miniforge3, from conda-forge), the Python packages"
echo " 1420MHz Drift Scan Studio uses and the SoapySDR receiver drivers. GNU Radio is not needed."
echo
echo " This is quite a lengthy process. The first time it is done on a computer it"
echo " takes several minutes (usually 5-15) and needs an internet connection (not"
echo " with an offline bundle) and about 2 GB of disk space. You only need to do it"
echo " once. Please leave this terminal open until it says \"Installation finished\"."
echo " (On Windows, use _1_INSTALL_1420MHZ_DRIFT_SCAN_STUDIO_RUN_AS_ADMINISTRATOR.bat.)"
echo
echo " Python runtime folder: $RT"
[ -n "$OFFLINE" ] && echo " Offline bundle found in EzRA_GUI_offline/$MFOS-$MFARCH: everything is installed from it, no internet needed."
echo

if [ ! -x "$RT/bin/python" ]; then
  MF="${TMPDIR:-/tmp}/Miniforge3-$MFOS-$MFARCH.sh"
  MFVER=25.11.0-0      # a fixed Miniforge release (Python 3.12), so a newer one with an untested Python is not used
  URL="https://github.com/conda-forge/miniforge/releases/download/$MFVER/Miniforge3-$MFOS-$MFARCH.sh"
  if [ -n "$OFFLINE" ]; then
    MF="$OFF/Miniforge3-$MFOS-$MFARCH.sh"
    echo "[1/4] Using Miniforge3 from the offline bundle."
  else
    echo "[1/4] Downloading Miniforge3 (about 90 MB) - this can take a minute or two..."
    if command -v curl >/dev/null 2>&1; then curl -fsSL -o "$MF" "$URL"; else wget -q -O "$MF" "$URL"; fi
  fi
  # 1420MHz Drift Scan Studio V8.6 BETA (audit F21): the installer must be exactly the published Miniforge 25.11.0-0
  case "$MFOS-$MFARCH" in
    Linux-x86_64) MF_SHA=28bc73d1cc37d6db2c5eb3757bc4c79b31803b7bed505bc67ec8141e7e4e2c4e ;;
    Linux-aarch64) MF_SHA=7abb8d7bffa75e12ead6760d090973a7a49ea26b36717717239464b5657c1455 ;;
    MacOSX-arm64) MF_SHA=e661edc406c2e4894e965e4279fdc295650dceb6e1f3a851e38c8768e6312522 ;;
    MacOSX-x86_64) MF_SHA=9c6a6b0ce89348adcb70ef221a6b289442c20173fff27a2c54a8397de02ce496 ;;
    *) MF_SHA= ;;
  esac
  if [ -s "$MF" ] && [ -n "$MF_SHA" ]; then
    if command -v sha256sum >/dev/null 2>&1; then GOT=$(sha256sum "$MF" | cut -d' ' -f1); else GOT=$(shasum -a 256 "$MF" | cut -d' ' -f1); fi
    if [ "$GOT" != "$MF_SHA" ]; then
      echo " The Miniforge3 installer is NOT the published file (SHA-256 differs):"
      echo "    expected $MF_SHA"
      echo "    found    $GOT"
      echo " It may be damaged or replaced and has not been run."
      [ -z "$OFFLINE" ] && rm -f "$MF"
      exit 1
    fi
    echo "      SHA-256 checked - this is the published Miniforge3 $MFVER."
  fi
  if [ ! -s "$MF" ]; then
    echo " Could not download Miniforge. Check the internet connection, or download"
    echo " Miniforge3-$MFOS-$MFARCH.sh from https://github.com/conda-forge/miniforge/releases/tag/$MFVER,"
    echo " save it as $MF and run this installer again."
    exit 1
  fi
  echo "[2/4] Installing Miniforge3 into $RT (a few minutes) ..."
  mkdir -p "$(dirname "$RT")"
  sh "$MF" -b -p "$RT" >/dev/null || { echo " Miniforge did not install into $RT. Delete that folder and try again."; exit 1; }
  [ -z "$OFFLINE" ] && rm -f "$MF"
fi

CONDA="$RT/bin/conda"
if [ -n "$OFFLINE" ]; then
  # RadioScope V8.9: the exact package list of the bundle, from its own package files, with no internet
  echo "[3/4] Installing the Python packages and SDR driver modules from the offline bundle."
  echo "      This is the longest step - several minutes, with long pauses between messages."
  mkdir -p "$RT/pkgs"
  "$RT/bin/python" "$HERE/ezra_gui/offline_bundle.py" verify "$OFF" || {
    echo " The offline bundle failed its check (see above) - make it again with Make_Offline_Bundle.sh."; exit 1; }
  cp -f "$OFF"/pkgs/* "$RT/pkgs/"
  "$CONDA" install -y -q --offline --file "$OFF/packages_explicit.txt" || {
    echo " The packages could not be installed from the offline bundle (see above)."
    echo " Make the bundle again with Make_Offline_Bundle.sh, or remove the EzRA_GUI_offline"
    echo " folder to install from the internet."; exit 1; }
  echo "[4/4] Installing pyrtlsdr from the offline bundle..."
  "$RT/bin/python" -m pip install -q --no-input --no-index --find-links "$OFF/wheels" "pyrtlsdr<0.4" "setuptools<82" >/dev/null 2>&1
else
echo "[3/4] Installing Python packages (Qt, numpy, scipy, plotting, audio, astronomy)."
echo "      This is the longest step - several minutes, with long pauses between messages."
# Python kept below 3.14 (1420MHz Drift Scan Studio is tested with 3.11 to 3.13)
if ! "$CONDA" install -y -q -c conda-forge "python>=3.10,<3.14" numpy scipy pyqt pyqtgraph pyyaml matplotlib \
     python-sounddevice pyzmq astropy h5py pandas plotly seaborn opencv pyserial soapysdr; then
  echo " Package installation reported an error. Trying the essential packages only..."
  "$CONDA" install -y -q -c conda-forge "python>=3.10,<3.14" numpy scipy pyqt pyqtgraph pyyaml matplotlib soapysdr \
    || { echo " The Python packages could not be installed. See the messages above."; exit 1; }
fi

echo "[4/4] Installing SDR drivers (SoapySDR modules and receiver libraries). A missing one is skipped."
for M in soapysdr-module-rtlsdr soapysdr-module-airspy soapysdr-module-hackrf soapysdr-module-sdrplay3 \
         soapysdr-module-plutosdr soapysdr-module-lms7 soapysdr-module-bladerf soapysdr-module-airspyhf \
         soapysdr-module-uhd rtl-sdr airspy limesuite hackrf airspyhf libiio bladerf uhd; do
  printf '    - %s' "$M"
  if "$CONDA" install -y -q -c conda-forge "$M" >/dev/null 2>&1; then echo; else echo "   (not available - skipped)"; fi
done
# pyrtlsdr 0.4 and later need rtlsdr_set_dithering, which the conda RTL-SDR library lacks (V5.2)
"$RT/bin/python" -m pip install -q --no-input "pyrtlsdr<0.4" "setuptools<82" >/dev/null 2>&1
fi

echo "$RT" > "$HERE/ra_runtime.txt"
# V3.2 (audit F21): the exact packages and builds now installed
"$CONDA" list --explicit --md5 > "$HERE/installed_packages_lock.txt" 2>/dev/null
"$RT/bin/python" -m pip freeze >> "$HERE/installed_packages_lock.txt" 2>/dev/null
chmod +x "$HERE/_2_RUN_1420MHZ_DRIFT_SCAN_STUDIO.sh" "$HERE/Check_1420MHz_Drift_Scan_Studio.sh" 2>/dev/null

if [ "$OS" = Linux ]; then
  echo
  echo " USB receivers on Linux: your user needs permission to open them (udev rules), and for an"
  echo " RTL-SDR the dvb_usb_rtl28xxu TV driver must be blacklisted. The distribution packages"
  echo " rtl-sdr, airspy and hackrf install both. On Debian / Ubuntu:"
  echo "     sudo apt install rtl-sdr airspy hackrf"
  echo " then unplug and replug the receiver (or restart)."
else
  echo
  echo " macOS: receivers need no driver (SDRplay: install the SDRplay API for macOS). For the SID"
  echo " tab, allow microphone access for your terminal when macOS asks."
fi

echo
echo " Checking the installation..."
if "$RT/bin/python" "$HERE/ezra_gui/ezra_gui.py" --selftest; then
  echo
  echo " ==============================================================="
  echo "  Installation finished. Start 1420MHz Drift Scan Studio with:  sh _2_RUN_1420MHZ_DRIFT_SCAN_STUDIO.sh"
  echo " ==============================================================="
else
  echo
  echo " ==============================================================="
  echo "  The installation check found a problem (see the lines marked"
  echo "  MISSING or FAILED above). Run this installer again; if the"
  echo "  problem stays, see \"Troubleshooting\" in the manual."
  echo " ==============================================================="
  exit 1
fi
