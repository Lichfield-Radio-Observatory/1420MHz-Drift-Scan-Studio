1420MHz Drift Scan Studio  V8.9 BETA  (31 December 2026, 311226)
===================================================================
Author: Andrew Thornett (graphical interface, Graph3D Plotter and launcher).
Easy Radio Astronomy (ezRA): https://github.com/tedcline/ezRA
(1420MHz Drift Scan Studio was called Easy Radio Hydrogen Sky 3D in V3.0 - V3.3, and Easy Radio Astronomy GUI 3D before that.)

V1.7 combined Graph3D Plotter 1.1 (181126): ezRA results (ezCon, ezGLon, ezSky 3D files) are
plotted in 3D on the Graph3D Plotter tab with a matching quick setting.

V2.0 reads ezRA command lines and batch files into the ezRA programs tab and can save
program options under any file name.

V2.6 puts everything in one download, and shows the manuals inside the program.

V2.8 adds ezRA's ezPlotly261130a with all its settings on the ezPlotly tab, and saves
interactive 3D plots as one .html file (ezPlotly and Graph3D).

V8.9 BETA (311226): ezRA programs tab: a new tick, "Right speeds in ezCon, ezGal and ezGLon", on from the start. These programs of ezRA take the middle of the band as hydrogen at rest; ezCol puts the line half a channel beside it, so all their speeds were about 1.2 km/s too low (2.4 MHz, 256 channels). With the tick ezCon reads copies of the files without the first channel, in rightSpeed_... in the working folder: then the line is in the middle. It works for folders, single files and the working folder, with C++ and Python, both versions of ezGal, batch files and Multiple data sets. The original files and the ezRA programs are not changed, and without the tick the results are those of V8.8. Please make again what earlier versions made with ezCon, ezGal or ezGLon (plots, rotation curves, .ezb and Gal.npz files), and keep old and new Gal.npz and GLon.npz files in different folders: ezGal and ezGLon stop when they get both.

V8.8 BETA (291226): ezRA programs tab, ezGal: a list on this tab now offers two versions of ezGal. The standard one is the one of the earlier versions and stays the default. The new one is ezRA's ezGal261226a: it also draws plot ezGal511, the velocity map with the gaps between the longitudes filled in, and has the option -ezGalFreqBinAdjustL, which cuts off channels at the edges of the band. One line of it was corrected: plot ezGal511 took every channel to be 1 km/s wide, which is right only near 512 channels; now it uses the speed of each channel, as ezGal510 does. Both versions run as Python and as C++. The choice is kept, and it goes into settings files and batch files.

V8.7 BETA (291226): Hydrogen speeds from files of the original ezCol are right now. ezCol writes the two edges of its band into its files, shortened to six figures; the program took them for the first and the last channel. So the channels of these files came out about half a channel too high in frequency, and speeds about 1 km/s too low, as a comparison with the LAB survey of hydrogen showed. Corrected on the Drift Scan tab, Observing Tools, Galaxies, Multiple data sets, ezRA results and the Milky Way map. Files that the program records itself were right and stay so. Maps, converted files and tables that an earlier version made from original ezCol files must be made again. ezCon, ezGal and ezGLon are ezRA's own programs and are unchanged: their speeds are still about 1.2 km/s too low (2.4 MHz, 256 channels), unless the files are first prepared with the new custom grid of Multiple data sets (manual, 8.2).

V8.6 BETA (261226): The tour film and chapter 26 of the manuals no longer say where the 33 recordings of 2024 were made. Nothing that is calculated has changed.

V8.5 BETA (261226): Standalone version: the check for other programs that may be using the receiver, at the start and in Close_Other_SDR_Programs, works again while any program with a special character, such as a degree sign, in its command line is running. That one character made it miss 1420MHz Galaxy Studio, GNU Radio and other Python programs, without a message. Nothing that is calculated has changed.

V8.4 BETA (261226): The button "Make a film..." is now where the manual says: at the top right, between Feedback... and Manuals. In V8.2 and V8.3 it was on the About tab, beside "Open the manuals". The page numbers in the contents and the index of the manuals were measured again. Nothing that is calculated has changed.

V8.3 BETA (261226): The example drift scan (Drift_Scan_Example_Data) is now the right way round in frequency. The recording of 11 March 2025 was reversed (the cause is not known), and so was the example in all versions up to V8.2. Each spectrum has been mirrored about the middle of the band, 1420.502 MHz: the second patch of hydrogen, about eleven hours after the start, now stands near 1420.17 MHz, not 1420.83 MHz. The pictures of the example in the manuals were taken again. The program and everything it calculates are unchanged.

V8.2 BETA (251226): New button "Make a film..." at the top right, beside Manuals. The program makes a narrated film of itself (a tour), of the results of the data that is loaded, or of both, about 2, 5, 10 or 15 minutes long or with everything there is to say, with two synthesised voices, a woman's and a man's. The words of the results film are written from the measurements. Nothing that is calculated has changed.

V8.1 BETA (251226): Every tab, the Sky map included, now opens at Greenwich, UK (51.48 N, 0.0 E), a neutral example: type in your own position. The ezCol capture tab does not remember a position, so type yours in every time you start the program, before you record: it is written into every file. A position that another tab has saved for you is kept. The examples and pictures in the manuals show Greenwich too. Nothing that is calculated has changed.

V8.0 BETA (251226): Manuals: the picture of the Report page (Observing Tools) now shows the contact address contact@astronomy.me.uk, as the program does. Sky map tab: it starts with the rounded position that the other tabs use. Nothing else in the program has changed; all results are the same as in V7.9.

V7.9 BETA (241226): Names and messages corrected. The Standalone version calls itself 1420MHz Drift Scan Studio everywhere (its messages, installer and start-up check still used an earlier name). ezRA is credited by its name and the link to its GitHub repository. The installer and the start-up check no longer say that SDRplay receivers cannot be used: the program opens them with its own direct driver, which needs only the SDRplay API. The check for other SDR programs also knows 1420MHz Galaxy Studio. On Windows the calculations use one processor thread, so the window no longer stands still when other programs keep the processor busy. Small blocks version: GNU Radio Companion finds the block skymap_astronomy, and on the HydroCol tab the mouse wheel changes a box only after it has been clicked (the protection of V3.9 did not reach that tab). The Plotly 3D tab lists files by their names (on Windows it often showed whole paths) and no longer says that there are none when there are some. The C++ ezCol is now ezCol251226aCpp241226V1-2 (two printed texts changed, nothing else). In the ZIP the scripts and C++ programs for Linux are marked as programs again (V7.7 and V7.8 were not, so on Linux the Python programs ran instead of the C++ ones). On ezCon's charts against the antenna samples (and in its study file and -ezCon087Csv 5) the clock is right when the data contain reference samples: it kept the times of the reference samples too and ran slow, at half speed when every second sample was a reference. Corrected in the Python ezCon and in the C++ ezCon, which is now ezCon260906aCpp241226V1.4; the measurements themselves were not affected. All other results are the same as in V7.8.

V7.8 BETA (241226): The contact address is now contact@astronomy.me.uk everywhere: in the program, the manuals, the batch files it writes and the licence texts. Everything else is the same as V7.7.

V7.7 BETA (241226): Observing Tools: Run on the Rotation curve page, storing a calibration, and a report that includes them stopped with an error since the ezRA results tab was added. The new tab had taken the name of the store that holds these results. All three work again. Everything else is the same as V7.6.

V7.6 BETA (191226): the Sky map tab - a built-in Milky Way planetarium with the beam and the drift-scan track, and an optional link to Stellarium.

V7.5 BETA (171226): the C++ ezSky is now ezSky250808aCpp171226V1-1. Its ezSky410 plot - the radio sky in Right Ascension and Declination, Sinusoidal projection - is fixed as in the later Python ezSky: the data dots at the right Declination (they were drawn 90 degrees too high), both curved edges of the sky (instead of a stray line up the 12 h line) and thin contour lines. Every other ezSky plot is unchanged. ezSky410 is made when ezSky is set to C++ (fast) on the ezRA programs tab. The ezSky manual is in ezRA_Cpp_programs_031226 and Manuals, its C++ source in ezRA_Cpp_sources. The flowgraph program is the same as V7.4.

V7.4 BETA (091226): in every manual the contents and the index now link to the text - click a line of the contents or a page number in the index to go there (Ctrl+click in Word; click in a PDF saved from Word and in the Manuals window); every page has Contents and Index links in its footer. The program is the same as V7.3.

V7.3 BETA (091226): the manuals rewritten for new users. Chapter 2, Getting started, walks through the program from the first start to the advanced tabs, with pictures; then one chapter per tab, a quick reference and a glossary; nothing from the earlier manuals is left out. Feedback and problem reports: Feedback... at the top of the window, or email contact@astronomy.me.uk - now built into the program and in feedback_address.txt in this folder.

V7.2 BETA (091226): Check data... on the Drift Scan tab. Before PROCESS it lists what is in the loaded files and anything that looks wrong: gaps and repeated time stamps, how the time stamps were read, whether the hydrogen line is in the band, values that are not numbers or not positive, flat spectra, spectra much brighter or fainter than the rest, and steady one-channel spikes (receiver spurs). A warning count appears after every load, and the check is saved in axes.json. Manual 5.8.

V7.1 BETA (091226): release checks after the audit (A06, A07, A09, A16); the program is the same as V7.0. Feedback_server_script\feedback.php V1.1 refuses to run until it is set up with its data folder outside the web site, checks every field before the rate limit and keeps no copies unless asked. SOURCE_CODE.txt says where the source of every compiled program is. release_test.py fails on anything missing and checks against independent astropy values and the audit's faults in both editions. RELEASE_MANIFEST_SHA256.json lists every file; SHA256SUMS.txt added (sha256sum -c SHA256SUMS.txt). Manual 3.8.

V7.0 BETA (091226): the C++ ezCol collector is now ezCol251226aCpp091226V1-1 (audit fixes A05, A12, A13). It ends as soon as it has finished, even with its input still open; Stop, Ctrl+C and errors all close the data file, switch the bias tee off and close the receiver; receiver settings, the actual sample rate, relay commands and writing (full disk) are checked; freqMin / freqMax are now the first and last channel centres (-ezColLegacyFreqMax 1 for the old way), and each file says how to read its frequency axis and time stamps - the Studio's ezCol readers use the "# freqBinCentres" line. Spectra unchanged. Source and tests: ezCol_Cpp_source. Manual 7.6.

V6.9 BETA (091226): audit fixes for VLF data (A04, A08, A11, A15). Blank cells in VLF CSV files stay under their own station (before, the next value moved across); headed time-series CSV files and date + time in two columns are found by Open folder...; a folder with VLF and other data asks which to open; stations are joined only when name, unit and frequency agree; .spd files are checked; rows left out, blank cells, overlapping readings and limits are reported after reading; Drift Scan archives with a name twice are refused. Manual 7.5.

V6.8 BETA (091226): audit fixes for the science (A01, A02, A03, A10). Time stamps: SDR#'s 12-hour clock and ezRA's ifAvgEzCol 24-hour UTC clock are told apart from all the files of a folder (or chosen under Time stamps on the Drift Scan tab), in the time zone chosen under Time zone (Automatic: this computer's for SDR#, UTC for ifAvgEzCol); files converted by this program keep their exact UTC times (ifavg_time_stamps.json); how the times were read goes to the log and axes.json. Frequency grids must match to 1 % of a channel. Regridding (Multiple data sets) never makes up channels outside a set's band. With the RFI Eraser on, the log says how much of a synthetic line its settings keep. Manual 5.7.

V6.7 BETA (081226): the ezColS driver for the Airspy. Chett Mitchell's ezColS250524a (an Airspy version of ezRA's ezColS) drives the Airspy through SoapySDR in its own way: automatic gain off, one overall gain 0-45 dB that SoapySDR shares out LNA first, then mixer, then VGA, the bias tee by writeSetting, samples read 256 at a time. That way is now an extra driver: Choose receiver..., Airspy R2 / Mini, driver "ezColS" (Automatic never picks it). Unlike ezColS250524a it switches the bias tee off when the receiver is closed and offers only the Airspy's own sample rates. Manual 3.7.

V6.6 BETA (081226): the Milky Way map tab (after the ezRA results tab). It finds the spiral arms in the ezCon ...Gal.npz spectra: the S/N of every channel, the arms of Reid et al. (2019) tested one by one in longitude and velocity (how many sigma above the same track moved to other velocities, with a p-value - faint arms included), a publication-style face-on map of the Galaxy (kinematic distances, uncertain ones left off) and the longitude-velocity diagram; save them as PNG, PDF or SVG. Correction: the ezRA results tab showed the velocities of the Gal.npz spectra with the wrong sign in V6.5. Manual 7.23.

V6.5 BETA (081226): the ezRA results tab (just after the ezRA programs tab). It shows the plots of the ezRA programs inside the program and draws them again from the data behind them (.ezb files, spectra, Gal.npz, rotation curve, CSV files) with statistics (mean, spread, normality, correlation, periods, Allan deviation), lines of best fit (straight line to Gaussians; Keplerian against flat, ranked by AICc), peaks and what they may be (Galactic plane, bright radio sources, the Sun). Save plot as... saves the plot with its line of best fit under a name you choose. Manual 7.22.

V6.4 BETA (081226): file types and folders. The data dialogs list the file types the program knows - ezCol / ezRA data (*.txt), SDR# IF Average (*.txt), SuperSID data (*.csv), UKRAA VLF receiver - Radio-SkyPipe (*.spd), LRO 134 cm loop antenna screenshots (*.jpg, *.png), CSV files. ezRA programs tab: Add files... of the shared data selection shows the .txt files again. Graph3D Plotter: Open folder... opens every data file in a folder; SuperSID and UKRAA VLF data is plotted day by day (x = UT hours, y = day, z = signal). Plotly 3D tab: Folder... lists another folder's CSV files and can make VLF data into 3-D CSV files. Manual 7.21.

V6.3 BETA (081226): faster 3-D views. Drift Scan tab - the C++ engine is dss3d V2.0: the grid is reduced to about as many cells as the view can show, a coarser grid is drawn while you drag or zoom (only the newest mouse position), the full grid when you let go. Graph3D Plotter - while the plot is dragged, zoomed or turned continuously the same C++ engine draws it in a few milliseconds; matplotlib draws the full picture (ticks, panes, labels) when the movement stops (View tab: Fast C++ view while rotating or zooming). Engine source and builds in dss3d_cpp_build_V2.0_081226 in each program folder. Manual 7.20.

V6.2 BETA (081226): Send feedback - Feedback... at the top of the window and Send feedback... on the About tab open a feedback form: what it is about, three sliders from 0 to 10 (Overall, Ease of use, Reliability) that start as Not rated, the feedback, an optional name and email address for a reply and, if ticked, the start-up log; Preview shows exactly what is sent. Send by email opens the email program (and copies the text to the clipboard); Copy to clipboard and Save as file... too; Send directly appears once the web address of the feedback script (folder Feedback_server_script) is set. The feedback address is read from feedback_address.txt in this folder (one line - see Feedback_address_READ_ME.txt). After a start that did not end normally the form is offered once. Manual 3.6.

V6.1 BETA (081226): ezRA programs tab - Standard settings (the program versions and ticks as in V4.9: C++ ezCon, Python ezPlot / ezSky / ezGal / ezGLon; ezCon, ezPlot and ezSky ticked); Save settings... and Load settings... (everything on the tab in a .ezrasettings file); Save as Windows batch file... (the ticked programs with their options; when it runs it asks for the software folder and the data folder; the programs and the settings are saved beside it); Open batch file... is now Load Windows batch file.... Also a start-up log and crash recorder, 1420MHz_Drift_Scan_Studio_start_log.txt next to the flowgraph. Manual 6.8 and 9.

V6.0 BETA (081226): the manuals inside the program (Manuals button, F1) now show their contents page and index - until V5.9 both pages looked empty. Every line of the contents is a link to its section; every page number in the index is a link to the place on that page where the word appears. The Graph3D Plotter and 3D Viewer manuals get a contents list made from their headings.

V5.9 BETA (081226): virus checkers and the compiled engines - nothing is unpacked when the program starts (until V5.8 the Processing engines page unpacked the C++, Rust and assembly libraries every time, which made McAfee report the Rust library); C++ and assembly are unpacked the first time they are used; Rust only if you choose it for a routine, after a warning that some virus checkers block it; a library that a virus checker blocks is reported (no Windows "Bad Image" box), remembered, and Python is used; the Rust library is no longer in the release as a file (its source code is). See the manual, section 7.19.

V5.8 BETA (081226): fixes from the final complete test of V5.7 - the HydroCol spectrum-length controls now appear; an ezRA program that prints FATAL ERROR counts as failed; ezWhen gets the observatory and no repeated objects; ezGLon gets its Galactic longitudes from the GLon.npz file names; ezRA's ezGal251123a replaces ezGal241126a (the rotation-curve plots are made again); Drift Scan Barycentric and LSRK velocities work with newer astropy; the C++ ezCol collector ends by itself at "Stop after spectra" and the Studio's receiver is reopened; no false "computer is not keeping up" warning on a tab without the receiver.

V5.7 BETA (081226): multiple data sets - a new tab processes observations made with different settings (different sites, spectrum times, receivers, bands or channel counts): each data set is prepared (averaged to equal weights, regridded onto a common frequency grid, scaled to a common level), condensed by ezCon on its own, and all the sets are combined by ezSky, ezGal and ezGLon.

V5.6 BETA (081226): processing engines - reading ezCol files, the RFI cleaner and the Drift Scan RFI Eraser can each run in Python, C++, Rust or hand-written x86-64 assembly (machine code), chosen on Observing Tools > Processing engines, where a benchmark times them on your computer and checks they give the same numbers as Python. Source code: folder ezRA_native_engines_source_081226.

V5.5 BETA (081226): Galaxies tab - hydrogen in other galaxies: plan with your telescope (beam width against the galaxy's size, tuning, when it is up, how long it will take), then process ezCol files tracking the galaxy (with OFF files) or drift scans through it - the Milky Way removed, the baseline flattened with a polynomial of order 1 to 4 (equation shown), heliocentric or LSR velocities. "Make example data" writes synthetic drift scans to try it.

V5.4 BETA (081226): draft J SARA paper - Observing Tools > Report can save a draft paper for the Journal of the Society of Amateur Radio Astronomers as a Word file, with figures from the ticked plots, a table of the observation, references and highlighted notes for the author to complete.

V5.3 BETA (081226): spectra of a set time - HydroCol, ezCol capture and the ezCol collector tab can record each spectrum for a set time (the readings in it come from the measured collection rate); "Measure collection rate..." measures how many readings per second the SDR and computer deliver; warnings when readings are lost, spectra take too long or the disk is nearly full, and a notice when long ezRA processing starts.

V5.2 BETA (081226): ezCol collector - a new tab records data with the ezRA collector ezCol, either the new C++ version (ezCol251226aCpp081226V1-0, which uses every sample the SDR delivers) or the original Python ezCol251226a.py, with all its settings; the new files go to the ezRA programs tab. A warning when Zoom or another video-call program is running, as these can stop the SDR working.

V5.1 BETA (071226): PowerPoint presentation - Observing Tools > Report can save a .pptx talk of the observation, with the number of slides chosen (a number is suggested), plots with comments and speaker notes, results and a summary.

V5.0 BETA (071226): automatic RFI removal - "Remove RFI before ezCon" on the ezRA programs tab cleans spikes, bad channels and bursts from the ezCol files (into rfiClean_<folder>) before ezCon reads them; Preview RFI removal... shows one file before and after.

V4.9 BETA (071226): fixes from the live test - large ezSky maps gridded before drawing (no freeze), the ezGLon 3-D CSV tick runs the Python ezGLon, Plotly camera distance, presentation cut-off that keeps enough points.

V4.8 BETA (071226): manuals - the sentence listing the other RadioScope programs left out of this software removed.

V4.7 BETA (071226): permanent BETA designation and a disclaimer - beta software, no warranty, no liability, security, how to report problems - on the About tab and in every manual. Please report any problem to contact@astronomy.me.uk.

V4.6 (071226): brightness, disc thickness and dot size sliders for both 3-D plotters (Graph3D 1.4 Presentation tab, Plotly 3D tab).

V4.5 (071226): Drift Scan page - PROCESS asks first, ezCol files read too (converted to IF Average files beside them), ezCol -> IF Average -> ezCol round trip fixed.

V4.4 (071226): presentation tools for both 3-D plotters - brightness cut-off, Fit axes to the bright arms, axis sliders, colour-centre slider, one-click presentation plot (Graph3D 1.3 Presentation tab, Plotly 3D tab).

V4.3 (071226): new "Plotly 3D" tab - ezRA's ezPlotly on any 3-D CSV file, ezGLonAll580.csv (its default) first, with Plot in Graph3D.

V4.2 (071226): HydroCol tab - the ezCol data files group is at the top, the spectrum averaging controls have this program's own names, and the lower rows are no longer hidden behind the plots.

V4.1 (031226): Graph3D 3-D plots from every ezGLon plot - the Python ezGLon also writes ezGLonAll510.csv ... ezGLonAll582.csv, each with its own quick setting.

V4.0 (031226): new Observing Tools page "IF Average <-> ezCol" - SDR# IF Average files to ezCol files and back, with ezRA's ezColIFAvg / ifAvgEzCol (built in, unchanged) or the built-in converters.

V3.9 (031226): the mouse wheel changes a spin box or drop-down list only after it has been clicked; otherwise it scrolls the panel.

V3.8 (031226): fixes from a full live test - the Python ezSky gets its background map (ezSkyBackground1.jpg) in the working folder; each main tab scrolls on its own; Enter reads the Drift Scan folder; clearer Rotation curve message; invalid schedule times in red; ezCon C++ and 3D Viewer V1.4 manuals in the Manuals window.

V3.7 (031226): the ezRA programs tab can run ezCon, ezPlot, ezSky, ezGal and ezGLon as the compiled C++ programs or the original Python programs ("Program versions"; default ezCon C++, others Python). The C++ programs are in the ezRA_Cpp_programs_031226 folder inside each program folder.

V3.6 (031226): the Drift Scan tab has a "3-D engine" choice - C++ (dss3d, fast) or the original Python (matplotlib) 3-D view.

V3.5 (031226): the Drift Scan tab's 3-D view uses the fast C++ engine (dss3d) of 1420MHz Drift Scan 3D Viewer V1.4 - drag to rotate, wheel to zoom; its source and the built engines are in the dss3d_cpp_build_V2.0_081226 folder inside each program folder.

V3.4 (031226): NEW NAME 1420MHz Drift Scan Studio (was Easy Radio Hydrogen Sky 3D). The separate program formerly called 1420MHz Drift Scan Studio V1.2 is now 1420MHz Drift Scan 3D Viewer; its engine is the Drift Scan tab.

V3.3 (031226): background loading and conversion, and a release test of both editions (RELEASE_TEST_REPORT.txt).

V3.2 (031226): science and safety checks from the second half of the software audit - see the version history and manual 5.6.

V3.1 (031226): corrections after an independent software audit - see the version history.

V3.0: new name 1420MHz Drift Scan Studio (was Easy Radio Astronomy GUI 3D),
with the Observing Tools tab and Run batch file.

V2.9 adds the Drift Scan tab: 1420MHz Drift Scan 3D Viewer for SDR# IF Average drift scans.

Three versions of the same program, in one download:

  1420MHz_Drift_Scan_Studio_V8.9_GRC                GNU Radio version: open
                                                      1420MHz_Drift_Scan_Studio_V8.9.grc in GNU Radio
                                                      Companion. Every receiver driver available.
  1420MHz_Drift_Scan_Studio_V8.9_small_blocks_GRC   GNU Radio small blocks version: the same program
                                                      with its Python divided into small blocks with
                                                      descriptive names (to read, review and copy into
                                                      other flowgraphs), with its Block Guide and the
                                                      SDR Receiver Source starter flowgraph.
  1420MHz_Drift_Scan_Studio_V8.9_Standalone         Standalone version: no GNU Radio needed. Run the
                                                      installer, then the start file
                                                      (_2_RUN_1420MHZ_DRIFT_SCAN_STUDIO, or ..._SMALL_BLOCKS
                                                      for the small blocks flowgraph). Includes the maker
                                                      for an offline bundle with every dependency already
                                                      downloaded, which also makes a self-contained ZIP.
  Manuals                                             every manual (each folder has its own too):
    1420MHz_Drift_Scan_Studio_V8.9_Manual_311226.docx                  GNU Radio version
    1420MHz_Drift_Scan_Studio_V8.9_small_blocks_Manual_311226.docx     small blocks version
    1420MHz_Drift_Scan_Studio_V8.9_small_blocks_Block_Guide_311226.docx  every small block
    1420MHz_Drift_Scan_Studio_Standalone_V8.9_Manual_311226.docx       Standalone version
    Graph3D_Plotter_Manual_v1.4_071226.docx                              Graph3D Plotter
  Drift_Scan_Example_Data                             SDR# IF Average drift scan (LRO-H2, 11 Mar 2025);
                                                      frequency order corrected in V8.3: see the note there
  Graph3D_Sample_Data                                 Graph3D Plotter example files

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
  inside the program, with no Word or PDF reader needed - this version's manual, the small blocks
  manual and Block Guide, the Standalone manual and the Graph3D Plotter manual.
    Contents (left)     click a heading to go to it
    Find                type a word, Enter = next, Shift+Enter or Back = previous (Ctrl+F, F3)
    Ctrl + / Ctrl - / Ctrl 0   text size
    Open in Word...  Save a copy...  Save as PDF...  Show folder
  A newer .docx of the same name next to the .grc file (or in a Manuals folder beside it or one level
  up) is used if it is there; otherwise the copies embedded in the .grc file. The Graph3D Plotter tab's
  Help menu has "Graph3D Plotter manual".

See the README.txt in each folder.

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
