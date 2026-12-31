# 1420MHz Drift Scan Studio

**Version V8.9 BETA - 31 December 2026 (311226)**  
Hydrogen-line (21 cm, 1420.405 MHz) radio astronomy for amateurs: collect data from a software-defined radio, process it with the [ezRA](https://github.com/tedcline/ezRA) programs, process SDR# IF Average drift scans, and look at, measure and present the results - one program with a tab for each job.

Author: **Andrew Thornett**, Lichfield Radio Observatory - [astronomy.me.uk](https://astronomy.me.uk)  
Feedback and problem reports: **contact@astronomy.me.uk** (or **Feedback...** at the top right of the program's window)

> **Permanent BETA - disclaimer.** This is amateur-produced software, given free in the hope that it is useful, and it will always stay BETA: every release is tested before it is published, but no version is ever declared final. There is **no warranty of any kind** and **no liability is accepted** for any damage or loss from its use - to your receiver, computer, data or anything else - and its **security cannot be guaranteed**. Use it at your own risk, keep backups of your data, and please report problems to contact@astronomy.me.uk. The full text is in [DISCLAIMER.txt](DISCLAIMER.txt).

**Licence:** the graphical interface (the flowgraphs and the Python written for them) is free software under the **GNU Affero General Public License version 3** ([LICENSE](LICENSE)); the ezRA programs and the ezCol writer are under the **GNU General Public License version 3 or later** (COPYING-GPL-3.0.txt in each program folder). Who wrote what, and the licence of each part: LICENSING.txt in each program folder.

![The window of 1420MHz Drift Scan Studio](docs/images/the_window_ezCol_capture_tab.jpg)

## Download

**[Download 1420MHz_Drift_Scan_Studio_V8.9_Complete_311226.zip](https://github.com/Lichfield-Radio-Observatory/1420MHz-Drift-Scan-Studio/releases/download/v8.9-beta-311226/1420MHz_Drift_Scan_Studio_V8.9_Complete_311226.zip)** (72 MB) - everything in one file: all three editions, every manual and the example data. It is attached to the release [V8.9 BETA (311226)](https://github.com/Lichfield-Radio-Observatory/1420MHz-Drift-Scan-Studio/releases/tag/v8.9-beta-311226), where the release notes are.

Unzip it somewhere you can write to - for example `D:\` or your Documents folder - and open the folder of your edition below. (The green **Code** button > **Download ZIP** gives the same files, as they are in this repository.)

| Folder | Edition |
|---|---|
| `1420MHz_Drift_Scan_Studio_V8.9_GRC` | **GNU Radio version**: open `1420MHz_Drift_Scan_Studio_V8.9.grc` in GNU Radio Companion (GNU Radio 3.10; on Windows and macOS install [radioconda](https://github.com/ryanvolz/radioconda)) and press Execute (F6). All the Python and every manual are inside the one .grc file. |
| `1420MHz_Drift_Scan_Studio_V8.9_small_blocks_GRC` | **Small blocks version**: the same program, its Python divided into small blocks with descriptive names (see its Block Guide). |
| `1420MHz_Drift_Scan_Studio_V8.9_Standalone` | **Standalone version** - no GNU Radio needed. Windows: right-click `_1_INSTALL_1420MHZ_DRIFT_SCAN_STUDIO_RUN_AS_ADMINISTRATOR.bat` > Run as administrator (once), then `_2_RUN_1420MHZ_DRIFT_SCAN_STUDIO.bat`. Linux / macOS: `./_1_INSTALL_1420MHZ_DRIFT_SCAN_STUDIO.sh`, then `./_2_RUN_1420MHZ_DRIFT_SCAN_STUDIO.sh`. An offline bundle can be made for a computer without internet. |
| `Manuals` | Every manual as a Word file. They also open inside the program (**F1** or **Manuals**). |
| `Drift_Scan_Example_Data`, `Graph3D_Sample_Data` | Example data: a 152-file drift scan recorded at LRO-H2 (11 March 2025; frequency order corrected in V8.3) and files for the Graph3D Plotter. |

**New to the program?** Read chapter 2 of the manual, *Getting started*: it walks through the program step by step - starting it, choosing a receiver (or the built-in test signal), a first result from the example drift scan, live spectra, recording, processing, the results - and then the advanced tabs, with pictures. You can follow it without a receiver.

## What it does

| Tab | What it is for |
|---|---|
| ezCol capture (ezColGR-AMT) | Records ezCol data files with the receiver switching between the antenna and a reference frequency. |
| HydroCol | The spectrum, waterfall and an averaged spectrum (like the SDR# IF Average plug-in) live; can write ezCol files too. |
| ezCol collector (C++ / Python) | The ezCol collector of ezRA - a fast C++ version or the original Python program. |
| ezRA programs | The ezRA analysis programs (ezCon, ezPlot, ezSky, ezGal, ezGLon, ezWhen, ezFix, ezPlotly), each with a form for its options; C++ versions of ezCon, ezPlot, ezSky, ezGal and ezGLon. |
| ezRA results | Every plot the ezRA programs made, with the data behind it: statistics, lines of best fit, peaks. |
| Milky Way map | The spiral arms of the Milky Way from your data: a face-on map and a test of each arm. |
| Multiple data sets | Observations from several nights, sites or receivers processed together. |
| Graph3D Plotter | 3-D points, surfaces, contours and animation; ezRA and drift-scan results go straight to it. |
| Plotly 3D | Interactive 3-D plots in a web page with ezPlotly from ezRA. |
| Drift Scan (SDR# IF Avg) | Drift scans recorded as SDR# IF Average files: cold-sky normalisation, RFI Eraser, radial velocities (LSRK), 3-D and 2-D views, data checks. |
| Observing Tools | Schedule, logbook, calibration (Tsys), rotation curve, reports (HTML, PDF, PowerPoint, Word, a draft J SARA paper), converters, receiver check, diagnostics, processing engines. |
| Galaxies | Hydrogen in other galaxies: planning, the expected signal, ON / OFF drift scans. |
| Sky map | The Milky Way over your site: beam, drift-scan track, horizon and the times of the next crossings; optional link to Stellarium. |
| About | Credits, the receiver in use, the disclaimer, the manuals, the licences and Send feedback. |

Receivers: RTL-SDR, Airspy (also the ezColS way), SDRplay RSPs, HackRF, LimeSDR, ADALM-PLUTO, bladeRF, Ettus USRPs, rtl_tcp and any SoapySDR receiver - through direct drivers, SoapySDR, gr-osmosdr, gr-sdrplay3 or gr-uhd - and a built-in test signal.

| | |
|---|---|
| ![The example drift scan in 3-D](docs/images/Drift_Scan_3D_view.jpg) | ![The drift scan with radial velocity](docs/images/Drift_Scan_2D_map_velocity.jpg) |
| *Drift Scan tab: the example drift scan in 3-D* | *The same drift scan, radial velocity (LSRK) across* |
| ![The Milky Way map](docs/images/Milky_Way_map_face_on.jpg) | ![ezRA results](docs/images/ezRA_results_data_and_analysis.jpg) |
| *Milky Way map: hydrogen at its kinematic distance, with the spiral arms* | *ezRA results: the numbers behind a plot, with a fit* |
| ![Graph3D Plotter](docs/images/Graph3D_ezGLon_Milky_Way_arms.jpg) | ![Galaxies tab](docs/images/Galaxies_M33_example.jpg) |
| *Graph3D Plotter: the Milky Way's hydrogen from ezGLon* | *Galaxies tab: a drift scan of M33 (synthetic example)* |

## Checking the download

- The SHA-256 checksum of 1420MHz_Drift_Scan_Studio_V8.9_Complete_311226.zip is `30aa413ac7092112dcb693d555a6950c383eb1adaf57b87bc5c9d6d240f6f523` (Windows: `certutil -hashfile 1420MHz_Drift_Scan_Studio_V8.9_Complete_311226.zip SHA256`; Linux: `sha256sum`; macOS: `shasum -a 256`).
- Inside it, `SHA256SUMS.txt` lists the SHA-256 checksum of every file (`sha256sum -c SHA256SUMS.txt`), and `RELEASE_MANIFEST_SHA256.json` the same as JSON.
- `RELEASE_TEST_REPORT.txt` is the release test of this version, and `release_test.py` runs it again.
- `SOURCE_CODE.txt` says where the source of every compiled program is (folders `ezCol_Cpp_source`, `ezRA_Cpp_sources` (the C++ ezCon and ezSky), `ezRA_native_engines_source_081226` and the `dss3d_cpp_build_V2.0_081226` folder in the Standalone version).

This version was tested in GNU Radio 3.10.12 and in the Standalone version on Windows 10, without a receiver. Not yet tested, please report: a real receiver with this version, the link to a real Stellarium, the installer on a clean computer, and the Standalone version on Linux and macOS.

## Credits

- **ezRA - Easy Radio Astronomy**: https://github.com/tedcline/ezRA - the ezRA programs are included, unchanged except where a dated note in the code says otherwise.
- **B. Alex Pettit Jr and Jamison Adcock** - the drift-scan processing methods of the HLine3D project, used by the Drift Scan tab (1420MHz Drift Scan 3D Viewer).
- **Chett Mitchell** - ezColS250524a, the Airspy way of ezColS.
- **Dr Daniel M. Kaminski** - the SDR# IF Average plug-in, whose display HydroCol re-creates (its code is not used).
- **DSPIRA (WVURAIL)** - the ezCol data-file writer (with changes from ezRA).
- The receiver drivers come from Andrew Thornett's RadioScope. Developed with the assistance of Claude AI (Anthropic).

## Version history

The version goes up by 0.1 with every amendment, and only the latest version is kept here. The latest changes:

- **V8.9** (31 Dec 2026) - ezRA programs tab: a new tick, "Right speeds in ezCon, ezGal and ezGLon", on from the start. These programs of ezRA take the middle of the band as hydrogen at rest; ezCol puts the line half a channel beside it, so all their speeds were about 1.2 km/s too low (2.4 MHz, 256 channels). With the tick ezCon reads copies of the files without the first channel, in rightSpeed_... in the working folder: then the line is in the middle. It works for folders, single files and the working folder, with C++ and Python, both versions of ezGal, batch files and Multiple data sets. The original files and the ezRA programs are not changed, and without the tick the results are those of V8.8. Please make again what earlier versions made with ezCon, ezGal or ezGLon (plots, rotation curves, .ezb and Gal.npz files), and keep old and new Gal.npz and GLon.npz files in different folders: ezGal and ezGLon stop when they get both.
- **V8.8** (29 Dec 2026) - ezRA programs tab, ezGal: a list on this tab now offers two versions of ezGal. The standard one is the one of the earlier versions and stays the default. The new one is ezRA's ezGal261226a: it also draws plot ezGal511, the velocity map with the gaps between the longitudes filled in, and has the option -ezGalFreqBinAdjustL, which cuts off channels at the edges of the band. One line of it was corrected: plot ezGal511 took every channel to be 1 km/s wide, which is right only near 512 channels; now it uses the speed of each channel, as ezGal510 does. Both versions run as Python and as C++. The choice is kept, and it goes into settings files and batch files.
- **V8.7** (29 Dec 2026) - hydrogen speeds from files of the original ezCol are right now. ezCol writes the two edges of its band into its files, shortened to six figures; the program took them for the first and the last channel. So the channels of these files came out about half a channel too high in frequency, and speeds about 1 km/s too low, as a comparison with the LAB survey of hydrogen showed. Corrected on the Drift Scan tab, Observing Tools, Galaxies, Multiple data sets, ezRA results and the Milky Way map. Files that the program records itself were right and stay so. Maps, converted files and tables that an earlier version made from original ezCol files must be made again. ezCon, ezGal and ezGLon are ezRA's own programs and are unchanged: their speeds are still about 1.2 km/s too low (2.4 MHz, 256 channels), unless the files are first prepared with the new custom grid of Multiple data sets (manual, 8.2).
- **V8.6** (26 Dec 2026) - the tour film and chapter 26 of the manuals no longer say where the 33 recordings of 2024 were made. Nothing that is calculated has changed.
- **V8.5** (26 Dec 2026) - Standalone version: the check for other programs that may be using the receiver, at the start and in *Close_Other_SDR_Programs*, works again while any program with a special character, such as a degree sign, in its command line is running. That one character made it miss 1420MHz Galaxy Studio, GNU Radio and other Python programs, without a message. Nothing that is calculated has changed.
- **V8.4** (26 Dec 2026) - the button *Make a film...* is now where the manual says: at the top right, between *Feedback...* and *Manuals*. In V8.2 and V8.3 it was on the *About* tab, beside *Open the manuals*. The page numbers in the contents and the index of the manuals were measured again. Nothing that is calculated has changed.
- **V8.3** (26 Dec 2026) - the example drift scan (`Drift_Scan_Example_Data`) is now the right way round in frequency. The recording of 11 March 2025 was reversed (the cause is not known), and so was the example in all versions up to V8.2. Each spectrum has been mirrored about the middle of the band, 1420.502 MHz: the second patch of hydrogen, about eleven hours after the start, now stands near 1420.17 MHz, not 1420.83 MHz. The pictures of the example in the manuals were taken again. The program and everything it calculates are unchanged. If you kept results made from the example of an earlier version, make them again.
- **V8.2** (25 Dec 2026) - the program makes its own films, with two synthesised voices, a woman and a man. The button *Make a film...* offers a tour of the program, a film about the results that are open in it, or both, in a length of your choice. The words of the results film are written from measurements of your own data. Needs Windows 10 or 11. Nothing that is calculated has changed.
- **V8.1** (25 Dec 2026) - every tab, the *Sky map* included, opens at Greenwich, UK (51.48 N, 0.0 E), a neutral example: type in your own position. The ezCol capture tab does not remember a position, so type yours in every time you start the program, before you record: it is written into every file. A position that another tab has saved for you is kept. The examples and pictures in the manuals show Greenwich too. Nothing that is calculated has changed.
- **V8.0** (25 Dec 2026) - the manuals: the picture of the *Report* page (Observing Tools) now shows the contact address contact@astronomy.me.uk, as the program does. The *Sky map* tab starts with the rounded position that the other tabs use. Nothing else in the program has changed; all results are the same as in V7.9.
- **V7.9** (24 Dec 2026) - corrections. ezCon: with reference samples in the data, the clock on its charts, in its study file and in the files of *-ezCon087Csv 5* ran slow; it is right now, in the Python and in the C++ ezCon (V1.4); the measurements themselves (.ezb files, spectra) were not affected. SDRplay receivers: the installer and the start-up check no longer say that they cannot be used. Calculations on Windows no longer stand still while other programs keep the processor busy. Plotly 3D lists files by their names. Linux scripts and programs are marked as programs in the download.
- **V7.8** (24 Dec 2026) - the contact address is contact@astronomy.me.uk everywhere in the texts.
- **V7.7** (24 Dec 2026) - three pages of Observing Tools that stopped with an error (Rotation curve, storing a calibration, reports that include them) work again.
- **V7.6** (19 Dec 2026) - the new *Sky map* tab: the Milky Way over your site with your beam, the drift-scan track and the times of the next crossings, with an optional link to Stellarium.

The full history is in `README.txt` and in the last chapter of each manual.

---
Lichfield Radio Observatory - Andrew Thornett - [astronomy.me.uk](https://astronomy.me.uk) - contact@astronomy.me.uk
