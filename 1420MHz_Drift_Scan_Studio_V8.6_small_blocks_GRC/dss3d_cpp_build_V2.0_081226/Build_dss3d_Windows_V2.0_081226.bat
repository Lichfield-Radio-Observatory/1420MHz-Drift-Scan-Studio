@echo off
REM Builds dss3d.dll (C++ 3-D engine for 1420MHz Drift Scan 3D Viewer) - (c) Andrew Thornett 2026 GPL-3.0
REM Uses Microsoft Visual C++ (Visual Studio 2022 / 18 / Build Tools) or MSYS2 / MinGW g++.
cd /d "%~dp0"
cmd /c "%~dp0build_steps.cmd" > "%~dp0build_log.txt" 2>&1
type "%~dp0build_log.txt"
timeout /t 8 >nul
