dss3d V2.0 (081226) - the C++ 3-D engine of 1420MHz Drift Scan Studio V6.3 BETA
(c) Andrew Thornett 2026 - GNU GPL v3.0 - BETA software: no warranty, no liability, use at your own risk.

It draws
  * the 3-D view on the Drift Scan tab (dss3d_render): since V2.0 the program first reduces the grid to about as
    many cells as the view can show, draws a coarser grid while the view moves, and the engine fills its triangles
    faster and without gaps;
  * Graph3D Plotter's fast view while a plot is dragged, zoomed or turned (ezr3d_* functions): points, line
    segments and triangles, projected with matplotlib's own matrix so that the fast view and the full matplotlib
    picture line up.

The engine is already built into 1420MHz Drift Scan Studio (inside the .grc file) and is unpacked automatically on
first use into %LOCALAPPDATA%\DriftScan3DViewer (Windows) or ~/.cache/DriftScan3DViewer (Linux) - nothing to install.

This folder holds:
  dss3d.cpp                             the source code (plain C interface, loaded with ctypes)
  dss3d.dll / libdss3d.so               the ready-built Windows / Linux engines (the same as built in)
  Build_dss3d_Windows_V2.0_081226.bat   rebuilds dss3d.dll with Visual Studio C++ or MSYS2 g++
  build_steps.cmd                       used by the build script

The release's engines were built on Linux:
  Linux:    g++ -O3 -std=c++17 -shared -fPIC -pthread -o libdss3d.so dss3d.cpp
  Windows:  python3 -m ziglang c++ -target x86_64-windows-gnu -O2 -std=c++17 -shared -s -o dss3d.dll dss3d.cpp
A dss3d.dll / libdss3d.so placed next to the .grc file (or in the folder the program is started from) is used only
if the built-in copy cannot be unpacked.
