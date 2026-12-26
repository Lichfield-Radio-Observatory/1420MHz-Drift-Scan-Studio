1420MHz Drift Scan Studio V5.9 BETA (8 December 2026, 081226) - processing engines: source code
=================================================================================================
(This folder is unchanged since V5.9 and is part of 1420MHz Drift Scan Studio V7.1, 091226: the folders listed below are
the ones in this folder of the download. Where every compiled program's source is: SOURCE_CODE.txt.)
(c) Andrew Thornett 2026 - astronomy.me.uk - contact@astronomy.me.uk - GNU AGPL-3.0 (see LICENSE.txt in the release).
Permanent BETA: amateur software, no guarantees, use at your own risk - see DISCLAIMER.txt.

The heaviest routines of the program exist in four versions - Python (the original, inside the flowgraph), C++, Rust
and hand-written x86-64 assembly (machine code). Choose which one each routine uses on Observing Tools > Processing
engines, where a benchmark times them on your computer and checks they give the same numbers as Python.

  Reading ezCol files      the numbers in ezCol data files (Observing Tools pages, Galaxies tab, the RFI cleaner,
                           the Drift Scan tab's ezCol loader)
  RFI cleaner              the running median of the automatic RFI removal before ezCon (V5.0)
  Drift Scan RFI Eraser    running median, 2nd lowest, maximum and mean along each spectrum (Drift Scan tab)

The compiled libraries are ALREADY INSIDE the flowgraphs (embedded, checked by SHA-256, written to
.ezra_native_engines in your home folder the first time one is used, tried first in a separate Python process). You do
not need anything in this folder to use them; it is here so you can see, check and rebuild them.

  cpp\ezra_engines.cpp          C++17 version
  rust\Cargo.toml, src\lib.rs   Rust version (no external crates)
  asm\ezra_engines.asm          x86-64 assembly (NASM syntax), Windows and Linux in one file
  asm\pow5_128.inc              table of 128-bit powers of five for the assembly number conversion
  asm\make_pow5_table.py        makes pow5_128.inc
  binaries\                     the built C++ and assembly libraries (the same files as embedded): Windows
                                .dll and Linux .so - from V5.9 NOT the Rust library (see below)
  engines_selftest.py           checks the libraries in binaries\ against Python and times them:
                                    python engines_selftest.py
                                (writes engines_selftest_result.txt)

V5.9 (081226) - VIRUS CHECKERS
------------------------------
Some virus checkers block the Rust library: on a test PC McAfee stopped ezra_engines_rust.dll ("malicious app",
mentioning rundll32) - a behaviour-based guess about a new, unsigned library rather than a known virus; McAfee's
own note says these summaries are AI-generated and may not be accurate. The Rust library only does number-crunching
(reading ezCol files and running medians) and its source code is here. Still, it is your computer, so from V5.9:
  - nothing is unpacked when the program starts (until V5.8 all three libraries were unpacked at every start);
  - C++ and assembly are unpacked the first time they are used (chosen for a routine, or the benchmark);
  - Rust is unpacked only if you choose it on Observing Tools > Processing engines and accept a warning;
  - a library that a virus checker blocks is reported (no Windows "Bad Image" box), remembered and not unpacked
    again until it is chosen again; Python is used meanwhile - it gives the same numbers;
  - the release no longer holds the Rust library as a file (binaries\ has the C++ and assembly libraries only).
    Build it from rust\ if you want it (see "Building" below); engines_selftest.py tests the libraries it finds
    in binaries\ and skips the others. Please do not turn your virus checker off for this program.

Every exported function takes ONE pointer to a plain C structure and returns a 64-bit integer:
  ezr_version()               interface version (10000 = 1.0)
  ezr_name()                  "C++", "Rust" or "Assembly (x86-64)"
  ezr_parse_rows(ParseArgs*)  ezCol data lines -> rows of doubles (correctly rounded, as Python's float())
  ezr_runorder2d(OrderArgs*)  running k-th smallest in a window of w along each row (interior points)
  ezr_runmean2d(MeanArgs*)    running mean along each row (interior points)
See the comments at the top of ezra_engines.cpp for the structures.

Building (the release was built on Linux; Windows libraries cross-compiled):
  C++, Windows:   python3 -m ziglang c++ -target x86_64-windows-gnu -O2 -std=c++17 -shared -s -fno-exceptions
                      -o ezra_engines_cpp.dll cpp/ezra_engines.cpp
  C++, Linux:     g++ -O2 -std=c++17 -shared -fPIC -s -o libezra_engines_cpp.so cpp/ezra_engines.cpp
  Rust, Windows:  cd rust && cargo zigbuild --release --target x86_64-pc-windows-gnu
                  (or on Windows itself: cargo build --release)
  Rust, Linux:    cd rust && cargo build --release
  Assembly:       cd asm && python3 make_pow5_table.py
     Windows:     nasm -f win64 -DWIN64 ezra_engines.asm -o ezra_engines_asm.obj
                  python3 -m ziglang cc -target x86_64-windows-gnu -shared -nostdlib -o ezra_engines_asm.dll
                      ezra_engines_asm.obj
     Linux:       nasm -f elf64 ezra_engines.asm -o ezra_engines_asm.o
                  ld -shared -o libezra_engines_asm.so ezra_engines_asm.o
