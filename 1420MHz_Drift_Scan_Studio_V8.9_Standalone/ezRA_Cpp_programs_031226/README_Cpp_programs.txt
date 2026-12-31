Compiled C++ ezRA programs for 1420MHz Drift Scan Studio V7.5 (171226)
=====================================================================
C++ ports of the ezRA programs by Andrew Thornett (GPL-3.0-or-later). Same options and
ezDefaults.txt as the Python programs; nothing needs installing.

  ezCon260906aCpp241226V1.4.exe       ezCon   (Windows)      ezCon260906aCpp241226V1.4   ezCon (Linux)
  ezPlot250328aCpp021226V1-0.exe      ezPlot  (Windows)
  ezSky250808aCpp171226V1-1.exe       ezSky   (Windows)   V1-1: ezSky410 fixed (V7.5)
  ezGal250808aCpp021226V1-0.exe       ezGal   (Windows)   the standard version
  ezGal261226aCpp291226V1-0.exe       ezGal   (Windows)      ezGal261226aCpp291226V1-0   ezGal (Linux)   the new version (V8.8)
  ezGLon250708aCpp021226V1-0.exe      ezGLon  (Windows)
  ezCol251226aCpp241226V1-2.exe       ezCol   (Windows)      ezCol251226aCpp241226V1-2   ezCol (Linux)

The ezRA programs tab finds them here. "Program versions" on that tab chooses C++ or Python for each
program (as delivered: ezCon C++, the others Python). A newer C++ program copied into this folder
(same name pattern, later date or version) is used automatically. ezGal has two versions (V8.8): the list on the
ezGal tab chooses between the C++ programs made from an ezGal before 261226 (standard) and from 261226a on (new).
ezCol (data collector, V5.2; V1-1 since V7.0) is run from the "ezCol collector (C++ / Python)" tab; it needs rtlsdr.dll (in
radioconda) or SoapySDR. Manual: ezCol251226aCpp241226V1-2_Manual.docx; source code in the ezCol_Cpp_source
folder of the download.
ezSky V1-1 (V7.5): the ezSky410 Sinusoidal RA-Dec map fixed as in the corrected Python ezSky (data dots at the
right Declination, both edges of the sky, contour lines); every other plot unchanged. Manual: ezSky250808aCpp171226V1-1_Manual.docx;
source code: ezRA_Cpp_sources\ezSky250808aCpp171226V1-1 in the top folder of the download.
They can also be run from a Command Prompt, e.g.  ezCon260906aCpp241226V1.4.exe -h
Manual: ezCon260906aCpp241226V1.4_Manual.docx. Source code: ezRA_Cpp_sources\ezCon260906aCpp241226V1.4
in the top folder of the download. V1.4 (V7.9): the clock on the charts is right when the data contain reference samples.
Source code of the new ezGal: ezRA_Cpp_sources\ezGal261226aCpp291226V1-0. One line of ezGal261226a is corrected in it: the
velocity of each channel in plot ezGal511 (29 December 2026).
The source of ezPlot, the standard ezGal and ezGLon: from Andrew Thornett on request (contact@astronomy.me.uk), see SOURCE_CODE.txt.
