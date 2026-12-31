#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-only
# Part of the 1420MHz Drift Scan Studio (from RadioScope) - Copyright (C) 2026 Andrew Thornett. GNU AGPL-3.0: see LICENSE.txt.
# ======================================================================
#  RadioScope V8.9 - make the Linux / macOS offline bundle
#  Run ONCE, with internet, on a computer of the same kind (Linux or macOS, same processor) as the
#  ones you will install on:   sh Make_Offline_Bundle.sh
#  It downloads everything _1_INSTALL_1420MHZ_DRIFT_SCAN_STUDIO.sh would download into EzRA_GUI_offline/<system>
#  next to this file, with the licences and the source-code notice. Then copy or zip the whole
#  folder: _1_INSTALL_1420MHZ_DRIFT_SCAN_STUDIO.sh finds the bundle and needs no internet.
# ======================================================================
cd "$(dirname "$0")" || exit 1
export PYTHONUTF8=1
export PYTHONNOUSERSITE=1   # V9.3: only 1420MHz Drift Scan Studio's own packages, not ones in ~/.local (other versions)
HERE="$(pwd)"
OS="$(uname -s)"; ARCH="$(uname -m)"
case "$OS" in
  Linux)  MFOS=Linux ;;
  Darwin) MFOS=MacOSX ;;
  *) echo " This is for Linux and macOS. On Windows use Make_Offline_Bundle_Run-as-administrator.bat."; exit 1 ;;
esac
case "$ARCH" in
  x86_64|amd64) MFARCH=x86_64 ;;
  arm64|aarch64) if [ "$MFOS" = MacOSX ]; then MFARCH=arm64; else MFARCH=aarch64; fi ;;
  *) echo " Unsupported processor: $ARCH"; exit 1 ;;
esac
B="$HERE/EzRA_GUI_offline/$MFOS-$MFARCH"
TM="${TMPDIR:-/tmp}/EzRA_GUI_bundle_mf"
URL="https://github.com/conda-forge/miniforge/releases/download/25.11.0-0/Miniforge3-$MFOS-$MFARCH.sh"

echo
echo " 1420MHz Drift Scan Studio offline bundle maker ($OS, $ARCH)"
echo " ------------------------------------------------"
echo " I will now download everything the Standalone installer needs, so that 1420MHz Drift Scan Studio can"
echo " later be installed on a computer WITHOUT internet: Miniforge3, the Python packages, the"
echo " SoapySDR receiver modules and two Python wheels, with their licences and a notice saying"
echo " where their source code is. This needs internet and takes several minutes (often 10-20)."
echo " The bundle is about 0.5-1 GB and goes into:"
echo "   $B"
echo " A temporary Miniforge3 is installed in $TM and removed at the end."
echo
rm -rf "$B" "$TM"
mkdir -p "$B/pkgs" "$B/wheels"
fail() { echo; echo " $1"; rm -rf "$TM"; exit 1; }

echo "[1/6] Downloading Miniforge3 (about 90 MB)..."
MF="$B/Miniforge3-$MFOS-$MFARCH.sh"
if command -v curl >/dev/null 2>&1; then curl -fsSL -o "$MF" "$URL"; else wget -q -O "$MF" "$URL"; fi
[ -s "$MF" ] || fail "Could not download Miniforge3. Check the internet connection and try again."
echo "[2/6] Installing a temporary Miniforge3 into $TM (a few minutes) ..."
sh "$MF" -b -p "$TM" >/dev/null || fail "The temporary Miniforge3 did not install into $TM."
CONDA="$TM/bin/conda"
echo "[3/6] Installing the Python packages there, exactly as the installer does (several minutes)..."
"$CONDA" install -y -q -c conda-forge "python>=3.10,<3.14" numpy scipy pyqt pyqtgraph pyyaml matplotlib \
   python-sounddevice pyzmq astropy h5py pandas plotly seaborn opencv pyserial soapysdr \
   || fail "The Python packages could not be downloaded. See the messages above."
echo "[4/6] SDR driver modules (a missing one is skipped):"
for M in soapysdr-module-rtlsdr soapysdr-module-airspy soapysdr-module-hackrf soapysdr-module-sdrplay3 \
         soapysdr-module-plutosdr soapysdr-module-lms7 soapysdr-module-bladerf soapysdr-module-airspyhf \
         soapysdr-module-uhd rtl-sdr airspy limesuite hackrf airspyhf libiio bladerf uhd; do
  printf '    - %s' "$M"
  if "$CONDA" install -y -q -c conda-forge "$M" >/dev/null 2>&1; then echo; else echo "   (not available - skipped)"; fi
done
echo "[5/6] Recording the exact package list and downloading every package into the bundle..."
"$CONDA" list --explicit --md5 > "$B/packages_explicit.txt"
CONDA_PKGS_DIRS="$B/pkgs" "$CONDA" create -y -q -p "$TM/envs/rs_download" --download-only --file "$B/packages_explicit.txt"
"$TM/bin/python" -m pip download -q --no-input -d "$B/wheels" "pyrtlsdr<0.4" "setuptools<82" \
   || fail "The Python wheels could not be downloaded. See the messages above."
echo "[6/6] Licences, the source-code notice and tidying up..."
"$TM/bin/python" "$HERE/ezra_gui/offline_bundle.py" finish "$B" "$TM" "$B/pkgs" "$TM/pkgs"
RC=$?
cp -f "$HERE/LICENSE.txt" "$B/EzRA_GUI_LICENSE.txt"; cp -f "$HERE/LICENSING.txt" "$B/EzRA_GUI_LICENSING.txt"
# 1420MHz Drift Scan Studio V2.6: the self-contained bundle - one ZIP of this whole folder with the bundle inside
if [ "$RC" = 0 ]; then
  echo "[6/6] Making the self-contained ZIP of the whole Standalone folder (a few minutes)..."
  case "$MFOS" in MacOSX) PL=macOS ;; *) PL=Linux ;; esac
  "$TM/bin/python" "$HERE/ezra_gui/offline_bundle.py" zip "$HERE" "$PL"
fi
rm -rf "$TM"
[ "$RC" = 0 ] || { echo " The bundle is not complete (see the WARNING above). Run this again."; exit 1; }
echo
echo " ==============================================================="
echo "  Offline bundle finished: $B"
echo "  The self-contained ZIP (named above) holds this whole folder with EzRA_GUI_offline. Copy it to the"
echo "  other computer, unzip it and run  sh _1_INSTALL_1420MHZ_DRIFT_SCAN_STUDIO.sh  - it installs from the bundle, with no"
echo "  internet. Give SOURCES_AND_LICENCES.txt with the bundle."
echo " ==============================================================="
