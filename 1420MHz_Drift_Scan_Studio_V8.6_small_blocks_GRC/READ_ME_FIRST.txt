1420MHZ DRIFT SCAN STUDIO  V8.6 BETA  (26 December 2026, 261226)  -  READ ME FIRST
==============================================================================
Author: Andrew Thornett.  Easy Radio Astronomy (ezRA): https://github.com/tedcline/ezRA

1. UNZIP
   Unzip the whole download into a folder you can write to, with a short path and
   no spaces if possible, for example  D:\ezRA_GUI\
   You get three versions of the same program - use ONE of them:

     1420MHz_Drift_Scan_Studio_V8.6_GRC                if you have GNU Radio (radioconda)
     1420MHz_Drift_Scan_Studio_V8.6_small_blocks_GRC   the same, divided into small blocks
                                                         (to read, review or copy blocks)
     1420MHz_Drift_Scan_Studio_V8.6_Standalone         if you do NOT have GNU Radio
                                                         (runs either of the two flowgraphs)

   Manuals               all the manuals (also inside each folder, and inside the program: F1)
   Graph3D_Sample_Data   example files for the Graph3D Plotter

2a. GNU RADIO VERSION (folder ..._GRC or ..._small_blocks_GRC)
   - Start GNU Radio Companion (radioconda).
   - File > Open:  1420MHz_Drift_Scan_Studio_V8.6.grc
                   (or 1420MHz_Drift_Scan_Studio_V8.6_small_blocks.grc)
   - Press Execute (F6).
   For the ezRA programs, once, in the radioconda prompt:
     python -m pip install numpy matplotlib astropy scipy pandas seaborn opencv-python plotly

2b. STANDALONE VERSION (folder ..._Standalone) - no GNU Radio needed
   Windows:
   - FIRST TIME ONLY: right-click  _1_INSTALL_1420MHZ_DRIFT_SCAN_STUDIO_RUN_AS_ADMINISTRATOR.bat
     and choose "Run as administrator". It takes 5-15 minutes and needs the internet.
   - EVERY TIME: double-click  _2_RUN_1420MHZ_DRIFT_SCAN_STUDIO.bat
     (the small blocks version: _2_RUN_1420MHZ_DRIFT_SCAN_STUDIO_SMALL_BLOCKS.bat)
   Linux / macOS (in a terminal in that folder):
   - first time:  sh _1_INSTALL_1420MHZ_DRIFT_SCAN_STUDIO.sh
   - every time:  sh _2_RUN_1420MHZ_DRIFT_SCAN_STUDIO.sh   (or ..._SMALL_BLOCKS.sh)
   For a computer WITHOUT internet: on one with internet run
   Make_Offline_Bundle_Run-as-administrator.bat (Make_Offline_Bundle.sh). It makes a
   self-contained ZIP with everything inside; copy that ZIP across, unzip it, install.

3. FIRST STEPS IN THE PROGRAM
   - Choose receiver... picks the receiver (Automatic tries each driver in turn), or
     choose "No receiver" to process data you already have.
   - ezRA programs tab: set the Working folder, add your data folder(s), tick a program
     and press Run - or "Open batch file..." to use your existing ezRA batch files.
   - Manuals: press F1 (or the Manuals button) - the manuals open inside the program,
     with contents and Find.
   - Text too small? Ctrl and + makes it larger, Ctrl and - smaller, Ctrl and 0 normal.

More: README.txt in each folder, and the manuals (F1 in the program).
