1420MHz Drift Scan Studio  V8.9 BETA  -  GNU Radio small blocks version  (31 December 2026, 311226)
====================================================================================
Author: Andrew Thornett.
Easy Radio Astronomy (ezRA): https://github.com/tedcline/ezRA

SMALL BLOCKS VERSION (V8.9 small blocks, 311226)
  The same program as 1420MHz Drift Scan Studio V8.9 BETA (1420MHz_Drift_Scan_Studio_V8.9.grc, folder
  ..._V8.9_GRC of this download), with its Python divided into 46 small blocks with
  descriptive names, each doing one job, so that they can be reviewed and copied into other flowgraphs:
    sdr_*       the receiver: 9 direct drivers, finder, back-ends, manager (driver fallback, HOT-SWAP), dialog, bar
    ezgui_*     start-up dialog, header, About, Manuals window, licence     hydrocol_*  the HydroCol tab's parts
    ezra_*      the ezRA programs launcher                           graph3d_*   Graph3D Plotter
  plus the reusable "SDR Receiver Source" block (ez_rx / ifa_rx): finds the receiver, opens it with the
  driver that works, and opens it again after it is unplugged and plugged back in.
  1420MHz_Drift_Scan_Studio_V8.9_small_blocks_Block_Guide_311226.docx  - what every block does and needs.
  SDR_Receiver_Source_starter_191126.grc  (GRC folder) - just the SDR receiver blocks and a spectrum:
    a starting point for giving any flowgraph an auto-detecting, hot-swapping receiver.
  The canvas is laid out in numbered regions (notes at their top-left), top to bottom.

A GNU Radio Companion flowgraph for collecting hydrogen-line data in the ezRA
(ezCol) format and processing it with the ezRA programs. Taken from
RadioScope V10.2 (Andrew Thornett): only the Easy Radio Astronomy and IF
Average parts.

TABS
  ezCol capture (ezColGR-AMT)  ezRA's ezColGR: antenna / reference switching,
                           ezCol data files
  HydroCol                 averaged spectrum with reference correction;
                           also writes ezCol data files
  ezRA programs            ezCon, ezFix, ezPlot, ezSky, ezGal, ezGLon,
                           ezWhen, ezPlotly
  Graph3D Plotter          3D plots of the ezRA results (new in V1.7)
  About                    credits, manuals, licences

NEEDS
  GNU Radio 3.10 with GNU Radio Companion (radioconda on Windows and macOS).
  Receivers: one receiver, shared by the two capture tabs, opened with any of
  its receiver drivers that is installed - direct drivers (librtlsdr, libairspy,
  LimeSuite, SDRplay API, libhackrf, libairspyhf, libiio, libbladeRF, UHD; not
  SoapySDR), gr-osmosdr, gr-sdrplay3, gr-uhd, pyrtlsdr, rtl_tcp client, SoapySDR -
  or a built-in test signal. radioconda has most of them; SDRplay RSPs need the
  SDRplay API (gr-sdrplay3 is optional). For the ezRA programs:
    python -m pip install numpy matplotlib astropy scipy pandas seaborn opencv-python plotly

START
  1. Unzip into a folder you can write to.
  2. Open 1420MHz_Drift_Scan_Studio_V8.9_small_blocks.grc in GNU Radio Companion.
  3. Press Execute (F6), choose which tab starts with the receiver, and press
     Choose receiver... to pick the receiver and driver (Automatic tries them in turn).
  The manual is 1420MHz_Drift_Scan_Studio_V8.9_small_blocks_Manual_311226.docx. F1 or the Manuals button
  shows it - with the Block Guide, Standalone and Graph3D Plotter manuals - inside the program (V2.6).
  All the Python and the manuals are embedded in the .grc file.

FILMS (new in V8.2)
  "Make a film..." (top right, beside Manuals) makes a narrated film (.mp4, with subtitles as .srt): a tour of
  the program, the results of the data that is loaded, or both, about 2, 5, 10 or 15 minutes long or with
  everything there is to say.
  The results film shows what the program holds at that moment: the ezCol recordings chosen on the ezRA programs
  tab, the results of ezCon and ezGal in the working folder, the spiral arm tests, the Drift Scan tab, the
  Galaxies tab and the calibration.
  It needs the voices of Windows 10 or 11 (on Linux: espeak-ng) and Pillow, which is installed with matplotlib.
  FFmpeg (ffmpeg.org) is used if it is there. Manual, chapter 26.

OBSERVING TOOLS TAB (new in V3.0)
  Schedule - start and stop ezCol capture at set local, UTC or sidereal (LST) times, daily or once.
  Logbook - one line per session, kept as ezRA_GUI_logbook.csv in the working folder.
  Calibration - Y-factor (hot / cold load): system temperature and gain per channel; spectra in kelvin.
  Rotation curve - from ezGal540edgesUFileOut.txt: fits, Keplerian comparison, enclosed mass.
  Report - one-click observation report as one HTML file or a PDF.
  ezCol -> Drift Scan - ezCol files (ezCol capture or HydroCol) to SDR# IF Average files.
  ezRA programs tab: "Run batch file" runs an ezRA batch file (e.g. the C++ programs' one). Manual 5.5.

DRIFT SCAN TAB - SDR# IF AVERAGE DRIFT SCANS (new in V2.9)
  The tab "Drift Scan (SDR# IF Avg)" holds 1420MHz Drift Scan 3D Viewer V1.2 (Andrew Thornett, GPL-3.0;
  processing methods credited to B. Alex Pettit Jr & Jamison Adcock, HLine3D project). Browse files...
  to a folder of SDR# IF Average .txt files, set the cold-sky regions, RFI Eraser and starting RA,
  press PROCESS: 3-D view, 2-D map, spectrum player, background drift and overview, the four Rinearn
  CSV files, PNGs and an offline archive of the scan. "Plot in Graph3D" and "Save interactive HTML"
  pass the result to the rest of the program. Try it with Drift_Scan_Example_Data (LRO-H2, 11 Mar
  2025). Its manual is in the Manuals window and the Manuals folder. Manual 5.4.

INTERACTIVE 3D PLOTS - ezPlotly261130a (new in V2.8)
  The ezPlotly tab (ezRA programs) runs ezRA's ezPlotly261130a and sets every value set in it
  inside it: CSV file (normally ezGLonAll580.csv) and a second CSV file, the lower and upper
  fraction of the values to keep (0.7 to 1 for LTO16), an x limit, reference points (Sun,
  Galactic Centre, -20/+20 scale points), colour scale, point size and the starting view (ezRA's
  LTO16 view is a preset). Tick "Save as one interactive .html file" for one file with plotly
  built in: it opens in any web browser, works offline, needs no _files folder or ZIP.
  "Open an HTML plot..." opens saved plots (e.g. LTO16a.html). The points kept are
  written to ezPlotlyOut.csv. Graph3D can also save interactive HTML (File > Export interactive
  HTML). ezPlotly and the HTML export need the Python package plotly. Manual 6.7.

MANUALS INSIDE THE PROGRAM (new in V2.6)
  F1, the Manuals button in the header and the About tab open the Manuals window: every manual shown
  inside the program, with no Word or PDF reader needed - this small blocks manual, its Block Guide,
  the GNU Radio manual, the Standalone manual and the Graph3D Plotter manual.
    Contents (left)     click a heading to go to it
    Find                type a word, Enter = next, Shift+Enter or Back = previous (Ctrl+F, F3)
    Ctrl + / Ctrl - / Ctrl 0   text size
    Open in Word...  Save a copy...  Save as PDF...  Show folder
  A newer .docx of the same name next to the .grc file (or in a Manuals folder beside it or one level
  up) is used if it is there; otherwise the copies embedded in the .grc file. The Graph3D Plotter tab's
  Help menu has "Graph3D Plotter manual".

GRAPH3D PLOTTER (new in V1.7)
  Tab "Graph3D Plotter": Andrew Thornett's Graph3D Plotter 1.1 (181126) - 3D points, lines, mesh,
  surfaces, contours, rotate with the mouse, animate, export. On the ezRA programs tab the panel
  "ezRA results -> Graph3D Plotter" plots ezRA's 3D files with a matching quick setting:
    ezCon087...TVTMsh.csv  (ezCon  -ezCon087Csv 1)          ezCon spectra vs time
    ezGLon580...csv        (ezGLon -ezGLon580CsvFrac 0.45)  ezGLon Milky Way arms (all files combined)
    ezGLon582...csv        (ezGLon -ezGLon582Csv 1.3)       ezGLon arms side view
    ezSky400RI_...csv      (ezSky  -ezSky400Csv 1)          ezSky RA-Dec power map
    ezSky500GMI_...csv     (ezSky  -ezSky500Csv 1)          ezSky Galactic power map
    ezSky520GOI_...csv     (ezSky  -ezSky520Csv 1)          ezSky Galactic orthographic map
  "How to make it..." ticks the option that writes the file; with "Plot new results after each run"
  ticked the new file is plotted as soon as the program finishes. Manual chapter 7, and
  Graph3D_Plotter_Manual_v1.4_071226.docx.

COMMAND LINES AND BATCH FILES (new in V2.0)
  On the ezRA programs tab, under "Run several programs in succession":
    Paste command line(s)...  e.g. py ..\ezRA\ezGLon241118a.py . -ezGLonPlotRangeL 580 580 -ezGLon580CsvFrac 0.15
    Open batch file...        reads every ezRA command in a .bat / .cmd / .sh file
    Imported commands...      lists them; "Run ticked in order" runs them as the batch file would
  Each program found is ticked and its tab filled in (options ticked with their values, data as input).
  On each program tab "Save ticked options as..." saves the options under any file name. Manual 6.5, 6.6.

LICENCES (see LICENSING.txt)
  Graphical interface and Graph3D Plotter: Copyright (C) 2026 Andrew Thornett, GNU AGPL-3.0 (LICENSE.txt).
  ezRA programs (https://github.com/tedcline/ezRA) and the ezCol data-file writer (Copyright 2020
  DSPIRA, with changes from ezRA), GNU GPL-3.0-or-later (COPYING-GPL-3.0.txt).

MESSAGES YOU MAY SEE
  "UserWarning: pkg_resources is deprecated as an API ..." from rtlsdr\__init__.py:
  harmless. It comes from inside pyrtlsdr (the RTL-SDR Python package), which still uses
  an old part of setuptools; pyrtlsdr works normally. See the manual, chapter 8.

VERSION HISTORY (the version goes up by 0.1 with every amendment)
  V8.9  31 Dec 2026  ezRA programs tab: a new tick, "Right speeds in ezCon, ezGal and ezGLon", on from the
                     start. These programs of ezRA take the middle of the band as hydrogen at rest; ezCol
                     puts the line half a channel beside it, so all their speeds were about 1.2 km/s too
                     low (2.4 MHz, 256 channels). With the tick ezCon reads copies of the files without
                     the first channel, in rightSpeed_... in the working folder: then the line is in the
                     middle. It works for folders, single files and the working folder, with C++ and
                     Python, both versions of ezGal, batch files and Multiple data sets. The original
                     files and the ezRA programs are not changed, and without the tick the results are
                     those of V8.8. Please make again what earlier versions made with ezCon, ezGal or
                     ezGLon (plots, rotation curves, .ezb and Gal.npz files), and keep old and new Gal.npz
                     and GLon.npz files in different folders: ezGal and ezGLon stop when they get both.
  V8.8  29 Dec 2026  ezRA programs tab, ezGal: a list on this tab now offers two versions of ezGal. The
                     standard one is the one of the earlier versions and stays the default. The new one is
                     ezRA's ezGal261226a: it also draws plot ezGal511, the velocity map with the gaps
                     between the longitudes filled in, and has the option -ezGalFreqBinAdjustL, which cuts
                     off channels at the edges of the band. One line of it was corrected: plot ezGal511
                     took every channel to be 1 km/s wide, which is right only near 512 channels; now it
                     uses the speed of each channel, as ezGal510 does. Both versions run as Python and as
                     C++. The choice is kept, and it goes into settings files and batch files.
  V8.7  29 Dec 2026  Hydrogen speeds from files of the original ezCol are right now. ezCol writes the two
                     edges of its band into its files, shortened to six figures; the program took them for
                     the first and the last channel. So the channels of these files came out about half a
                     channel too high in frequency, and speeds about 1 km/s too low, as a comparison with
                     the LAB survey of hydrogen showed. Corrected on the Drift Scan tab, Observing Tools,
                     Galaxies, Multiple data sets, ezRA results and the Milky Way map. Files that the
                     program records itself were right and stay so. Maps, converted files and tables that
                     an earlier version made from original ezCol files must be made again. ezCon, ezGal
                     and ezGLon are ezRA's own programs and are unchanged: their speeds are still about
                     1.2 km/s too low (2.4 MHz, 256 channels), unless the files are first prepared with
                     the new custom grid of Multiple data sets (manual, 8.2).
  V8.6  26 Dec 2026  The tour film and chapter 26 of the manuals no longer say where the 33 recordings of
                     2024 were made. Nothing that is calculated has changed.
  V8.5  26 Dec 2026  Standalone version: the check for other programs that may be using the receiver, at
                     the start and in Close_Other_SDR_Programs, works again while any program with a
                     special character, such as a degree sign, in its command line is running. That one
                     character made it miss 1420MHz Galaxy Studio, GNU Radio and other Python programs,
                     without a message. Nothing that is calculated has changed.
  V8.4  26 Dec 2026  The button "Make a film..." is now where the manual says: at the top right, between
                     Feedback... and Manuals. In V8.2 and V8.3 it was on the About tab, beside "Open the
                     manuals". The page numbers in the contents and the index of the manuals were measured
                     again. Nothing that is calculated has changed.
  V8.3  26 Dec 2026  The example drift scan (Drift_Scan_Example_Data) is now the right way round in
                     frequency. The recording of 11 March 2025 was reversed (the cause is not known), and
                     so was the example in all versions up to V8.2. Each spectrum has been mirrored about
                     the middle of the band, 1420.502 MHz: the second patch of hydrogen, about eleven
                     hours after the start, now stands near 1420.17 MHz, not 1420.83 MHz. The pictures of
                     the example in the manuals were taken again. The program and everything it calculates
                     are unchanged.
  V8.2  25 Dec 2026  New button "Make a film..." at the top right, beside Manuals. The program makes a
                     narrated film of itself (a tour), of the results of the data that is loaded, or of both,
                     about 2, 5, 10 or 15 minutes long or with everything there is to say, with two
                     synthesised voices, a woman's and a man's. The words of the results film are written
                     from the measurements. Nothing that is calculated has changed.
  V8.1  25 Dec 2026  Every tab, the Sky map included, now opens at Greenwich, UK (51.48 N, 0.0 E), a
                     neutral example: type in your own position. The ezCol capture tab does not remember
                     a position, so type yours in every time you start the program, before you record: it
                     is written into every file. A position that another tab has saved for you is kept.
                     The examples and pictures in the manuals show Greenwich too. Nothing that is
                     calculated has changed.
  V8.0  25 Dec 2026  Manuals: the picture of the Report page (Observing Tools) now shows the contact address
                     contact@astronomy.me.uk, as the program does. Sky map tab: it starts with the rounded
                     position that the other tabs use. Nothing else in the program has changed; all
                     results are the same as in V7.9.
  V7.9  24 Dec 2026  Names and messages corrected. The Standalone version calls itself 1420MHz Drift Scan
                     Studio everywhere (its messages, installer and start-up check still used an earlier
                     name). ezRA is credited by its name and the link to its GitHub repository. The installer
                     and the start-up check no longer say that SDRplay receivers cannot be used: the program
                     opens them with its own direct driver, which needs only the SDRplay API. The check for
                     other SDR programs also knows 1420MHz Galaxy Studio. On Windows the calculations use one
                     processor thread, so the window no longer stands still when other programs keep the
                     processor busy. Small blocks version: GNU Radio Companion finds the block
                     skymap_astronomy, and on the HydroCol tab the mouse wheel changes a box only after it
                     has been clicked (the protection of V3.9 did not reach that tab). The Plotly 3D tab
                     lists files by their names (on Windows it often showed whole paths) and no longer says
                     that there are none when there are some. The C++ ezCol is now
                     ezCol251226aCpp241226V1-2 (two printed texts changed, nothing else). In the ZIP the
                     scripts and C++ programs for Linux are marked as programs again (V7.7 and V7.8 were
                     not, so on Linux the Python programs ran instead of the C++ ones). On ezCon's
                     charts against the antenna samples (and in its study file and -ezCon087Csv 5) the
                     clock is right when the data contain reference samples: it kept the times of the
                     reference samples too and ran slow, at half speed when every second sample was a
                     reference. Corrected in the Python ezCon and in the C++ ezCon, which is now
                     ezCon260906aCpp241226V1.4; the measurements themselves were not affected. All
                     other results are the same as in V7.8.
  V7.8  24 Dec 2026  The contact address is now contact@astronomy.me.uk everywhere: in the program, the
                     manuals, the batch files it writes and the licence texts. Everything else is the same as V7.7.
  V7.7  24 Dec 2026  Observing Tools: Run on the Rotation curve page, storing a calibration, and a report that
                     includes them stopped with an error since the ezRA results tab was added. All three
                     work again (block observing_tools). Everything else is the same as V7.6.
  V7.6  19 Dec 2026  Sky map tab: a built-in planetarium showing the Milky Way, the dish's beam, the
                     drift-scan track, the horizon and the times the galactic plane crosses the beam,
                     with the site and pointing copied from the ezCol capture tab; an optional link
                     to the Stellarium planetarium program (its Remote Control plug-in). New block
                     ezg_skymap (small blocks: skymap_astronomy, skymap_stellarium, skymap_tab).
                     Everything else is the same as V7.5.
  V7.5  17 Dec 2026  The C++ ezSky is now ezSky250808aCpp171226V1-1: its ezSky410 plot (Sinusoidal
                     RA-Dec map) is fixed as in the later Python ezSky - the data dots at the
                     right Declination (they were 90 degrees too high), both curved edges of the sky
                     drawn instead of a stray line at 12 h, and thin contour lines. Every other
                     ezSky plot is unchanged. Its manual and C++ source are in the download. The
                     flowgraph program is the same as V7.4.
  V7.4  09 Dec 2026  The manuals: every page number in the index is a link to the place on that page
                     where the word appears, and the contents lines link to their sections - in Word
                     (Ctrl+click), in a PDF saved from Word and in the Manuals window; Contents and
                     Index links in the footer of every page. The program is the same as V7.3.
  V7.3  09 Dec 2026  The manuals rewritten for new users: a Getting started chapter walks through
                     the program from the first start to the advanced tabs, with pictures; one
                     chapter per tab; a quick reference and a glossary; every earlier section kept,
                     with its cross-references renumbered. The feedback address
                     contact@astronomy.me.uk is built into the program (shown on the feedback form,
                     the start dialog and the disclaimer) and is in the manuals.
  V7.2  09 Dec 2026  Check data... on the Drift Scan tab: before PROCESS it says what is in the
                     loaded files and anything that looks wrong - gaps and repeated times, how the
                     time stamps were read, whether the hydrogen line is in the band, values that
                     are not numbers or not positive, flat spectra, spectra much brighter or fainter
                     than the rest, steady one-channel spikes. A short warning appears after every
                     load; the check goes into axes.json.
  V7.1  09 Dec 2026  Release checks after the audit: the web feedback script V1.1 refuses to run
                     until set up with its data folder outside the web site, checks every field
                     before the rate limit and keeps no copies unless asked (A06); SOURCE_CODE.txt
                     says where the source of every compiled program is (A07); the release test
                     fails on anything missing and checks against independent astropy values and the
                     audit's faults (A09); the manifest lists every file and SHA256SUMS.txt is added
                     (A16).
  V7.0  09 Dec 2026  The C++ ezCol collector is now ezCol251226aCpp091226V1-1 (audit fixes A05, A12,
                     A13): it ends as soon as it has finished even with its input still open; every
                     way out closes the file, switches the bias tee off and closes the receiver;
                     receiver settings, the actual sample rate, relay commands and writing (full
                     disk) are checked; freqMin / freqMax are the first and last channel centres
                     (old way: -ezColLegacyFreqMax 1) and the files say how to read the frequency
                     axis and time stamps; the Studio's ezCol readers use "# freqBinCentres".
  V6.9  09 Dec 2026  Audit fixes for VLF data and folders: empty cells in VLF CSV files stay under
                     their own station (they moved the next value across); headed CSV files and date
                     + time in two columns are found in folders; a folder with VLF and other data
                     asks which to open; channels are joined only when name, unit and frequency
                     agree; .spd header and length checks; overlapping readings, rows left out and
                     the folder limit are reported; archives with a name twice (or twice but for
                     capitals) are refused.
  V6.8  09 Dec 2026  Audit fixes for the science: frequency grids must match to 1 % of a channel (no
                     relative tolerance); regridding never makes up channels outside the measured
                     band; IF Average time stamps - SDR# 12-hour clock or ezRA's ifAvgEzCol
                     24-hour UTC clock decided from all the files, a chosen time zone, exact UTC
                     times kept beside converted files, how they were read written to the log and
                     axes.json; an RFI Eraser check with the settings used.
  V6.7  08 Dec 2026  The ezColS driver for the Airspy: Chett Mitchell's ezColS250524a way of driving the
                     Airspy through SoapySDR (one overall gain 0-45 dB shared LNA -> mixer -> VGA, reads of
                     256 samples) as an extra driver in Choose receiver...; bias tee switched off on closing.
  V6.6  08 Dec 2026  Milky Way map tab: spiral arms in the ezCon Gal.npz spectra (Reid et al. 2019 arms
                     tested in longitude and velocity, sigma and p for each), a publication-style face-on map
                     and the l-v diagram. ezRA results tab: Gal.npz velocities had the wrong sign in V6.5.
  V6.5  08 Dec 2026  ezRA results tab: the ezRA plots viewed in the program with the data behind them -
                     statistics, lines of best fit (Keplerian against flat, ranked by AICc), peaks and what they
                     are (Galactic plane, bright radio sources, the Sun); plots saved under a chosen name.
  V6.4  08 Dec 2026  File types in the data dialogs (ezCol / ezRA, SDR# IF Average, SuperSID, UKRAA VLF
                     receiver, LRO 134 cm loop screenshots, CSV); shared data chooser lists .txt files; Graph3D
                     Open folder...; Plotly 3D Folder...; VLF data plotted day by day in 3-D.
  V6.3  08 Dec 2026  Faster 3-D views. Drift Scan tab: C++ engine dss3d V2.0 - grid reduced to what the screen
                     shows, coarser while moving. Graph3D Plotter: fast C++ view while the plot is dragged, zoomed
                     or turned; matplotlib draws the full picture when it stops. Engine in dss3d_cpp_build_V2.0_081226.
  V6.2  08 Dec 2026  Send feedback: Feedback... (top of the window) and Send feedback... (About tab) open a
                     form - type, three 0-10 sliders that start as Not rated, the feedback, optional name and
                     email, optional start-up log, Preview; Send by email, Copy, Save as file, and Send directly
                     once a web address is set (Feedback_server_script). Address from feedback_address.txt.
                     Offered once after a start that did not end normally.
  V6.1  08 Dec 2026  ezRA programs tab: Standard settings (as V4.9: C++ ezCon, Python for the others; ezCon,
                     ezPlot, ezSky ticked); Save settings... / Load settings... (.ezrasettings); Save as Windows
                     batch file... (asks for the software and data folders when it runs; programs and settings
                     saved beside it); Load Windows batch file...; start-up log and crash recorder.
  V6.0  08 Dec 2026  Manuals inside the program: the contents page and the index are shown - every line of the
                     contents links to its section, every index page number to the place on that page; the
                     Graph3D Plotter and 3D Viewer manuals get a contents list made from their headings.
  V5.9  08 Dec 2026  Virus checkers and the compiled engines: nothing is unpacked when the program starts; C++
                     and assembly are unpacked the first time they are used; Rust only if you choose it, after a
                     warning that some virus checkers (McAfee, for example) block it; no Windows "Bad Image" box - a
                     blocked library is reported, remembered and Python used; the Rust library is no longer in the
                     release as a file.
  V5.8  08 Dec 2026  Fixes from the final complete test of V5.7: HydroCol spectrum-length controls shown;
                     an ezRA program that prints FATAL ERROR counts as failed; ezWhen gets the observatory and no
                     repeated objects; ezGLon gets its Galactic longitudes from the GLon.npz names; ezRA's
                     ezGal251123a (plots 540-560 again); Drift Scan Barycentric/LSRK with newer astropy; the C++
                     ezCol ends at "Stop after spectra"; no false "not keeping up" warning without the receiver.
  V5.7  08 Dec 2026  Multiple data sets: observations with different sites, spectrum (integration) times,
                     receivers, bands or channel counts - each prepared (averaged to equal weights, regridded,
                     scaled), condensed by ezCon on its own and combined by ezSky, ezGal and ezGLon; lists saved.
  V5.6  08 Dec 2026  Processing engines: Python, C++, Rust or x86-64 assembly (machine code) for reading ezCol
                     files, the RFI cleaner's running median and the Drift Scan RFI Eraser - Observing Tools >
                     Processing engines, with a benchmark; the same numbers from all four.
  V5.5  08 Dec 2026  Galaxies tab: hydrogen in other galaxies - beam width against galaxy size, tuning, visibility
                     and detection time; Milky Way removed (OFF spectrum, drift-scan ON/OFF or left out); baseline
                     polynomial of order 1-4 with its equation; heliocentric / LSR velocities; synthetic example data.
  V5.4  08 Dec 2026  Draft paper for the Journal of the Society of Amateur Radio Astronomers (Word): Observing
                     Tools > Report > Save draft paper (Word)...; figures, tables, references, notes for the author.
  V5.3  08 Dec 2026  Spectra of a set time on HydroCol, ezCol capture and the ezCol collector tab (readings from
                     the measured rate); Measure collection rate...; warnings (lost readings, slow spectra, disk).
  V5.2  08 Dec 2026  ezCol collector tab: ezRA's ezCol in C++ (ezCol251226aCpp081226V1-0, every SDR sample
                     used) or the original Python ezCol251226a.py, all settings on the tab; warning when Zoom etc. is running.
  V5.1  07 Dec 2026  PowerPoint presentation: Observing Tools > Report, choose the number of slides (a number
                     is suggested) and Save PowerPoint...; plots with comments and speaker notes.
  V5.0  07 Dec 2026  Automatic RFI removal: ezRA programs tab, "Remove RFI before ezCon" (Gentle / Normal /
                     Strong) cleans the ezCol files into rfiClean_<folder> before ezCon; Preview RFI removal...
  V4.9  07 Dec 2026  Fixes from the live test: large ezSky maps gridded (no freeze); ezGLon 3-D CSV tick runs the
                     Python ezGLon; Plotly camera distance; presentation cut-off keeps enough points.
  V4.8  07 Dec 2026  Manuals: the sentence listing the other RadioScope programs left out of this software removed.
  V4.7  07 Dec 2026  Permanent BETA designation and a disclaimer (no warranty, no liability, security, reporting
                     problems) on the About tab and in every manual.
  V4.6  07 Dec 2026  Brightness, disc thickness and dot size sliders for both 3-D plotters (Graph3D 1.4, Plotly 3D).
  V4.5  07 Dec 2026  Drift Scan page: PROCESS asks first (it may take some time); reads ezCol files too (converted
                     to IF Average files beside them); ezCol -> IF Average -> ezCol round trip fixed.
  V4.4  07 Dec 2026  Presentation tools for both 3-D plotters: brightness cut-off, Fit axes to the bright arms,
                     axis-range sliders, colour-centre slider, one-click presentation plot (Graph3D 1.3, Plotly 3D);
                     Graph3D Open... replaces the plot and starts in the working folder.
  V4.3  07 Dec 2026  New "Plotly 3D" tab: ezRA's ezPlotly on any 3-D CSV file (ezGLonAll580.csv first),
                     with Plot in Graph3D for the same file.
  V4.2  07 Dec 2026  HydroCol tab: ezCol data files group at the top, spectrum averaging controls with this
                     program's own names, and the lower rows no longer hidden behind the plots.
  V4.1  03 Dec 2026  Graph3D 3-D plots from every ezGLon plot: the Python ezGLon also writes a 3-D CSV for
                     plots 510 - 582, joined as ezGLonAll510.csv ... ezGLonAll582.csv, each with a quick setting.
  V4.0  03 Dec 2026  New Observing Tools page "IF Average <-> ezCol": IF Average -> ezCol (ezRA's
                     ezColIFAvg, built in unchanged, or built-in) and ezCol -> IF Average (built-in, or ezRA's
                      experimental ifAvgEzCol250119a).
  V3.9  03 Dec 2026  The mouse wheel changes a spin box or drop-down list only after it has been clicked;
                     otherwise it scrolls the panel (scrolling could change a setting by accident).
  V3.8  03 Dec 2026  Fixes from a full live test: Python ezSky gets its background map (ezSkyBackground1.jpg);
                     each main tab scrolls on its own (Drift Scan plots / ezCol -> Drift Scan controls were off
                     the window); Enter reads the Drift Scan folder; clearer Rotation curve message; invalid
                     schedule times in red; ezCon C++ and 3D Viewer V1.4 manuals in the Manuals window.
  V3.7  03 Dec 2026  ezRA programs tab: "Program versions" - C++ or Python for ezCon, ezPlot, ezSky, ezGal and
                     ezGLon (default ezCon C++, others Python). C++ programs in ezRA_Cpp_programs_031226 inside
                     each program folder.
  V3.6  03 Dec 2026  Drift Scan tab: "3-D engine" choice - C++ (dss3d, fast) or the original Python (matplotlib)
                     3-D view; remembered between sessions.
  V3.5  03 Dec 2026  Drift Scan tab: 3-D view drawn by the fast C++ engine (dss3d) of 1420MHz Drift Scan 3D Viewer
                     V1.4 - full resolution, drag to rotate, wheel to zoom; matplotlib as the fallback.
                     Engine source and builds in dss3d_cpp_build_V2.0_081226 inside each program folder.
  V3.4  03 Dec 2026  NEW NAME: 1420MHz Drift Scan Studio (was Easy Radio Hydrogen Sky 3D, before that Easy Radio
                     Astronomy GUI 3D / ezRA GUI). Otherwise V3.3. The separate program whose engine the Drift
                     Scan tab uses, formerly 1420MHz Drift Scan Studio V1.2, is now 1420MHz Drift Scan 3D Viewer.
  V3.3  03 Dec 2026  Background loading and conversion (progress, Cancel); release test - both editions give
                     identical results on a synthetic observation (RELEASE_TEST_REPORT.txt). Manual 5.6.
  V3.2  03 Dec 2026  Second round of audit changes: velocity convention and frame on the Drift Scan tab;
                     raw data kept beside RFI-filtered data; safe archives; Graph3D formula limits; report
                     provenance manifests; Receiver check and Diagnostics pages; IF Average power averaging;
                     Standalone: bounded receiver queue, data-loss log, warning before other .grc files;
                     installers check the Miniforge SHA-256 and hash-check offline bundles. Manual 5.6.
  V3.1  03 Dec 2026  Corrections after an independent software audit: ezCol freqMax = centre of the last
                     channel; Drift Scan: SDR# times read as local time, frequency-grid check, sorted by time,
                     CSN/power checks; Observing Tools: strict schedule times, schedule controls writing while
                     active (failures retried and logged), calibration grid/gain checks, rotation-curve input
                     checks, ezCol -> Drift Scan averages power and never overwrites; batch runner errors;
                     Graph3D narrow matrices.
  V3.0  02 Dec 2026  NEW NAME: Easy Radio Hydrogen Sky 3D (was Easy Radio Astronomy GUI 3D). New tab
                     "Observing Tools": Schedule (start/stop ezCol capture by local, UTC or sidereal time),
                     Logbook, Calibration (Y-factor: Tsys, gain, spectra in kelvin), Rotation curve (fits,
                     Keplerian comparison, enclosed mass), Report (HTML or PDF), ezCol -> Drift Scan.
                     ezRA programs tab: Run batch file. Manual 5.5.
  V2.9  02 Dec 2026  New tab "Drift Scan (SDR# IF Avg)": 1420MHz Drift Scan Studio V1.2 (Andrew Thornett,
                     GPL-3.0; methods credited to B. Alex Pettit Jr & Jamison Adcock, HLine3D) for SDR#
                     IF Average drift scans - cold-sky normalisation, 1-point and mx+b drift correction,
                     RFI Eraser, Right Ascension, Rinearn CSV files, 3-D view, 2-D map, spectrum player,
                     background drift, overview, PNGs, offline archive; Plot in Graph3D and interactive
                     HTML. Example scan in Drift_Scan_Example_Data. Manual 5.4.
  V2.8  02 Dec 2026  ezPlotly261130a (ezRA, 30 Nov 2026) replaces ezPlotly260914a. ezRA programs tab,
                     ezPlotly page: every value set in the program - CSV file and a second CSV file,
                     lower and upper fraction (0.7 to 1 for LTO16), x limit, reference points - plus colour
                     scale, point size, starting view (the LTO16 camera as a preset), open in the browser
                     and save as ONE self-contained interactive .html file (plotly built in, works offline,
                     no _files folder or ZIP); Open an HTML plot... Graph3D Plotter 1.2: Export interactive
                     HTML. Built on V2.6 (the V2.7 C++ trial is not in this version). Manual 6.7.
  V2.6  28 Nov 2026  One download (Easy_Radio_Astronomy_GUI_3D_V2.6_Complete_281126.zip) with all three
                     versions - GNU Radio (_GRC), GNU Radio small blocks (_small_blocks_GRC; until V2.5 a
                     separate download) and Standalone, which runs either flowgraph
                     (_2_RUN_EASY_RADIO_ASTRONOMY_GUI_SMALL_BLOCKS for the small blocks one) - and a Manuals
                     folder. Manuals window: every manual is shown inside the program (F1, the Manuals
                     button, the About tab, Graph3D's Help menu) with contents, Find, text size, Open in
                     Word, Save a copy and Save as PDF; all the manuals are embedded in the .grc files.
                     Standalone: the offline-bundle maker also makes a self-contained ZIP of the Standalone
                     folder with the bundle inside. No change to capture, processing or data files.
  V2.5  19 Nov 2026  ezCol capture tab: "ezCol: summing" choice - numpy (as before) or, as a trial,
                     precompiled x86-64 SSE2 machine code (from the gr-ezra C++ sink, 181126) carried
                     inside the .grc file for Windows x64 and Linux x86-64. Same data files either way;
                     numpy is used automatically where the machine code cannot run.
  V2.4  19 Nov 2026  The IF Average + ezCol tab is renamed HydroCol (its ezCol data files now say "from
                     ezColGR-AMT-HydroCol" in the header); the manuals have an index.
                     Review: driver texts updated (About, READMEs, licensing, manuals - SDRplay RSPs
                     work in the Standalone version through the direct driver).
                     HydroCol panel scrolls sideways (the window no longer gets wider than the
                     screen); About text: removed programs and the plugin wording updated.
                     Standalone: the Spectrum, waterfall and live plots now draw (they waited for
                     a visible-region test that the scrolling window never passed); the
                     frequency row no longer takes a third of the HydroCol tab's height.
  V2.3  19 Nov 2026  More direct drivers - each receiver's own library, tried first, before SoapySDR and
                     gr-osmosdr: SDRplay RSPs (SDRplay API 3), HackRF (libhackrf), Airspy HF+ (libairspyhf),
                     ADALM-PLUTO (libiio), bladeRF (libbladeRF), Ettus USRP (UHD Python); they work in the
                     Standalone version too. "Reconnect automatically": a receiver unplugged while in use is
                     released, and it - or another receiver plugged in instead - is reopened by itself.
                     "Look again" in the receiver dialog.
                     IF Average + ezCol tab: reference frequency / offset set on the reference row; labels
                     no longer say "IF Average" apart from the tab name.
  V2.2  19 Nov 2026  As the ezRA author asked: the author shown is Andrew Thornett, with ezRA credited by a
                     link to its GitHub repository (https://github.com/tedcline/ezRA); this program's
                     collector is called ezColGR-AMT; receivers are tried with the own drivers first, then
                     SoapySDR (as in ezRA's ezColS), then gr-osmosdr, plus a new "Any SoapySDR receiver";
                     live spectra dark blue on white (were yellow); the files to run are numbered
                     _1_INSTALL... and _2_RUN..., with READ_ME_FIRST.txt. Also: darker option text (was grey
                     on grey); several data folders per program, and folders with spaces handled;
                     ezEzbGrid and ezSerRelay removed from the ezRA programs tab; IF Average tab: choice of
                     reference (IF Average background, or ezCol reference samples with RefDiv / RefSub)
                     and "Redraw every" to set how often the graph is redrawn; text size with Ctrl + / Ctrl - /
                     Ctrl 0; SoapySDR tried in a separate Python first (a crashing module no longer closes
                     the program).
  V2.1  18 Nov 2026  Fixes from testing on Windows: working folders with spaces ("path specified: 'Radio'"),
                     ezGLon options files (TypeError), no empty ezCol files without a receiver, mouse wheel
                     no longer changes option boxes, Graph3D quick settings and file box.
  V2.0  18 Nov 2026  ezRA command lines and batch files: "Paste command line(s)..." and "Open batch file..."
                     on the ezRA programs tab tick each program and fill in its tab (options and data);
                     "Imported commands..." runs them in order, as the batch file would. "Save ticked
                     options as..." saves a program's options under any file name (-ezDefaultsFile offered).
  V1.9  18 Nov 2026  Renamed Easy Radio Astronomy GUI 3D with shorter names (Easy_Radio_Astronomy_GUI_3D_V1.9...),
                     because the V1.8 paths were too long for Windows. No other change.
  V1.8  18 Nov 2026  Renamed with the suffix "+Graph3D_plotter": Easy_Radio_Astronomy_GUI+Graph3D_plotter_V1.8.grc in the
                     folders ..._V1.8_GRC and ..._V1.8_Standalone, manuals to match, title "Easy Radio
                     Astronomy Graphical Interface + Graph3D Plotter". No other change.
  V1.7  18 Nov 2026  Graph3D Plotter 1.1 (181126) by Andrew Thornett combined, on its own tab. The 3D files
                     written by ezCon, ezGLon and ezSky are passed straight to it with a matching quick
                     setting: panel on the ezRA programs tab, automatic plotting after each run, and
                     "Plot selected file in Graph3D" under the list of new output files.
  V1.6  16 Nov 2026  Notes in the manuals and READMEs on the harmless pyrtlsdr "pkg_resources is
                     deprecated" warning and the Standalone runtime folder C:\EzRA_GUI_runtime.
  V1.5  16 Nov 2026  Two versions, as RadioScope: the GNU Radio version (folder ending _GRC) and
                     a Standalone version needing no GNU Radio (folder ending _Standalone), with
                     installer and offline-bundle maker. Two manuals.
  V1.4  16 Nov 2026  Started again from RadioScope V10.2 (ezRA and IF Average parts) with every
                     RadioScope receiver driver: RadioScope direct drivers (librtlsdr, libairspy,
                     LimeSuite - not SoapySDR), gr-osmosdr, gr-sdrplay3, gr-uhd, pyrtlsdr, rtl_tcp,
                     SoapySDR and a test signal; automatic choice with fall-back; one receiver
                     shared by the two capture tabs, moved at once (no restart).
  V1.3  16 Nov 2026  Start-up crash on Windows (radioconda) fixed: the receiver chooser no longer
                     opens the sound card, which SoapySDR lists as a device.
  V1.2  16 Nov 2026  Fix for a start-up crash with an RTL-SDR on the ezCol capture tab
                     (receiver block Sync set to none); progress messages in the console.
  V1.1  16 Nov 2026  Version added to the end of the name (Easy_Radio_Astronomy_GUI_V1.1.grc).
  V1.0  16 Nov 2026  First version, taken from RadioScope V10.2.
