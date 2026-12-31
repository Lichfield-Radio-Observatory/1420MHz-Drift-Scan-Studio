// ezcon.cpp - ezCon260906aCpp241226V1.4: C++ port of ezCon260906a.py (ezRA data condenser by Ted Cline, https://github.com/tedcline/ezRA)
// Port and speed-up by Andrew Thornett, 011226 (V1.3), 241226 (V1.4: the clock on the charts).  Single translation unit, no C++ standard library.
//   Linux  : g++ -O3 -static -o ezCon ezcon.cpp -lpthread
//   Windows: see build_windows.bat (clang + lld-link against ucrtbase.dll / kernel32.dll only)
#include "ezc_plots.h"

// ---------------------------------------------------------------- 1d plots against the antenna sample number
static VD colOf(i64 c) { VD r(G.antLen); for (i64 n = 0; n < G.antLen; n++) r[n] = G.ezConOut.at(c, n); return r; }
static void p1(i64 num, const char* name, const VD& y, const char* color, const Str& ylab, double y0 = 0, double y1 = 0) {
    if (!gate(num)) return; VD yl; if (y0 != y1) { yl.push(y0); yl.push(y1); } plot1dSamplesAnt(Str(name), y, yl, color, ylab);
}
static void pF(i64 num, const Str& name, const VD& y, const char* color, const Str& ylab, bool raw = false, i64 number = -1) {
    if (!gate(num)) return; plot1dByFreqBin(name, y, color, ylab, raw, number < 0 ? num : number);
}
static void p2(i64 num, const Str& name, const Mat& m, const char* kind, i64 last, const Str& ylab, bool mx, bool raw) {
    if (!gate(num)) return; plot2dSamples(name, m, Str(kind), last, ylab, mx, raw);
}
static Str dop(double fc) { return Str(":  Doppler MHz from ") + fmt("%.3f", fc) + " MHz"; }
static VD colVec(const Mat& m, i64 n) { VD r(m.F); if (!m.N) return r; n = rmax<i64>(0, rmin(n, m.N - 1)); memcpy(r.d, m.col(n), (usize)m.F * 8); return r; }
static VD divideRows(Mat& out, const Mat& a, const VD& bas, bool sub) {   // out = a -/÷ bas (bas per sample)
    out.init(a.F, a.N);
    for (i64 n = 0; n < a.N; n++) { const double* s = a.col(n); double* d = out.col(n); double b = bas[n]; if (sub) for (i64 f = 0; f < a.F; f++) d[f] = s[f] - b; else for (i64 f = 0; f < a.F; f++) d[f] = s[f] / b; }
    return out.meanAxis0();
}
static void appendStudy(const VD& v, const Str& title, const Str& label, const Str& valName, const char* hide, bool flat) {
    Str s = freqStudy(v, title, label, valName, hide, flat); outln(s); G.OutFreqString += Str("\n\n\n\n") + s;
}
static void plot399() {
    if (!gate(399)) return;
    i64& s = G.ezCon399SignalSampleByFreqBinL[1]; s = rmin(s, G.antLen); Str S = fmt("%lld", s);
    i64 m = G.ezCon399SignalSampleByFreqBinL[0]; Str name, yl; const char* c;
    if (m == 10) { name = Str("ezCon399AntByFreq") + S + ".png"; c = "blue"; yl = Str("Ant Spectrum, Sample ") + S; }
    else if (m == 12) { name = Str("ezCon399RefByFreq") + S + ".png"; c = "violet"; yl = Str("Ref Spectrum, Sample ") + S; }
    else if (m == 14) { name = Str("ezCon399AntBByFreq") + S + ".png"; c = "red"; yl = Str("AntB Spectrum, Sample ") + S; }
    else if (m == 16) { name = Str("ezCon399AntRBByFreq") + S + ".png"; c = "orange"; yl = Str("AntRB Spectrum, Sample ") + S; }
    else { name = Str("ezCon399") + G.antXNameL[1] + "TVTByFreq" + S + ".png"; c = "green"; yl = G.antXNameL[1] + "TVT Spectrum, Sample " + S; }
    plot1dByFreqBin(name, G.ezCon399SignalSampleByFreqBin1d, c, yl, false, 399);
    G.ezCon399SignalSampleByFreqBin1d = VD();
}

static int ezConMain(Vec<Str>& args, const Str& progPath) {
    double startTime = wallSeconds();
    outln("\n\n ezCon260906aCpp241226V1.4 - C++ port of ezCon260906a.py  (ezRA - Easy Radio Astronomy, https://github.com/tedcline/ezRA)");
    outln(" Port by Andrew Thornett, 241226, V1.4.   Use  -h  for help.\n");
    ezConArguments(args, progPath);
    if (G.ezConThreads > 0) g_maxThreads = (int)G.ezConThreads;
    readDataDir();
    openFiles();
    rawPlotPrep();
    G.ant1dTicksValid = false;

    p2(0, Str("ezCon000rawRaw.png"), G.raw, "RawRaw", G.rawLen - 1, Str("RawRaw") + dop(G.freqCenterRaw), false, true);
    plotRawAvg(200, "ezCon200rawRawAvg.png", "RawRaw", "RawRaw Spectrum Average");
    pF(300, Str("ezCon300rawRawByFreqAvg.png"), G.raw.meanAxis1(), "green", Str("RawRaw Average Spectrum"), true);
    if (G.ezConRawFreqBinTrimL.n || G.ezConRawFreqTrimL.n) ezConRawFreqBinTrimLDo();
    if (G.ezConRawFreqBinHideL.n) freqBinHide(G.raw, G.ezConRawFreqBinHideL, G.fileFreqBinQty, "Raw", false);
    p2(1, Str("ezCon001raw.png"), G.raw, "Raw", G.rawLen - 1, Str("Raw") + dop(G.freqCenterRaw), false, true);
    plotRawAvg(201, "ezCon201ArawAvg.png", "Raw", "Raw Spectrum Average");
    pF(301, Str("ezCon301ArawByFreqAvg.png"), G.raw.meanAxis1(), "green", Str("Raw Average Spectrum"), true, 301);
    pF(301, Str("ezCon301BrawByFreqAvg.png"), G.raw.meanAxis1(), "green", Str("Raw Average Spectrum (Ant = blue, Ref = violet)"), true, 3012);
    createEzConOutEzbA();
    createRef();
    G.raw.release();
    G.antRawAvg = G.ant.meanAxis0();   // ezCon creates this in plot 202 (needed by plot 191)

    bool antFilters = G.ezConAntSamplesUseL.n || G.ezConAntPluckL.n || G.ezConAntFreqBinSmooth != 0 || G.ezConAntAvgPluckQtyL.n || G.ezConAntAvgPluckFracL.n || G.ezConAntMaxPluckValL.n;
    if (antFilters) {
        p2(2, Str("ezCon002antRaw.png"), G.ant, "Ant", G.antLenM1, Str("AntRaw") + dop(G.freqCenter), false, false);
        p1(202, "ezCon202antRawAvg.png", G.antRawAvg, "blue", Str("AntRaw Antenna Spectrum Average"));
        pF(302, Str("ezCon302antRawByFreqAvg.png"), G.ant.meanAxis1(), "blue", Str("AntRaw Average Spectrum"));
    }
    if (G.ezConAntMaxPluckValL.n) ezConAntMaxPluckValLDo();
    if (G.ezConAntSamplesUseL.n) ezConAntSamplesUseLDo();
    if (G.ezConAntAvgPluckQtyL.n) ezConAntAvgPluckQtyLDo();
    if (G.ezConAntAvgPluckFracL.n) ezConAntAvgPluckFracLDo();
    if (G.ezConAntFreqBinHideL.n) freqBinHide(G.ant, G.ezConAntFreqBinHideL, G.fileFreqBinQty, "Ant", false);
    if (G.ezConAntFreqBinSmooth < 999998.) ezConAntFreqBinSmoothDo();
    if (G.ezConAntPluckL.n) ezConAntPluckLDo();
    { VD idx(G.dataFileIdx.n); for (i64 i = 0; i < idx.n; i++) idx[i] = (double)G.dataFileIdx[i]; p1(201, "ezCon201ZantFileIndex.png", idx, "blue", Str("Ant Antenna Data File Index")); }

    p2(7, Str("ezCon007ant.png"), G.ant, "Ant", G.antLenM1, Str("Ant") + dop(G.freqCenter), false, false);
    G.antAvg = G.ant.meanAxis0(); p1(207, "ezCon207antAvg.png", G.antAvg, "blue", Str("Ant Antenna Spectrum Average"));
    G.antByFreqBinSumAvg = G.ant.meanAxis1();
    { Str s = freqStudy(G.antByFreqBinSumAvg, "======================================== Frequency study of Ant", "Ant", "antByFreqBinSumAvg", "-ezConAntFreqBinHide", false);
      outln(s); G.OutFreqString = Str("\n\n\n\n============================================================================\n============================================================================\n============================================================================\n\n\n\n") + s; }
    pF(307, Str("ezCon307antByFreqAvg.png"), G.antByFreqBinSumAvg, "blue", Str("Ant Average Spectrum"));
    G.antByFreqBinMax = G.ant.maxAxis1();
    appendStudy(G.antByFreqBinMax, "============================ Frequency study of AntByFreqBinMax", "AntByFreqBinMax", "antByFreqBinMax", "-ezConAntFreqBinHide", false);
    pF(317, Str("ezCon317antByFreqMax.png"), G.antByFreqBinMax, "blue", Str("Ant Maximum Spectrum"));
    p2(17, Str("ezCon017antMax.png"), G.ant, "Ant", G.antLenM1, Str("AntMax") + dop(G.freqCenter), true, false);
    G.antMax = G.ant.maxAxis0(); p1(217, "ezCon217antMax.png", G.antMax, "blue", Str("Ant Antenna Spectrum Maximum"));

    G.refRawAvg = G.ref.meanAxis0();
    if (G.ezConRefAvgPluckQtyL.n || G.ezConRefAvgPluckFracL.n) {
        p2(22, Str("ezCon022refRaw.png"), G.ref, "Ref", G.antLenM1, Str("RefRaw") + dop(G.freqCenterRef), false, false);
        p1(222, "ezCon222refRawAvg.png", G.refRawAvg, "violet", Str("RefRaw Antenna Spectrum Average"));
        pF(322, Str("ezCon322refRawByFreqAvg.png"), G.ref.meanAxis1(), "violet", Str("RefRaw Average Spectrum"));
    }
    if (G.ezConRefFreqBinHideL.n) freqBinHide(G.ref, G.ezConRefFreqBinHideL, G.fileFreqBinQty, "Ref", true);
    if (G.ezConRefAvgPluckQtyL.n) ezConRefAvgPluckQtyLDo();
    if (G.ezConRefAvgPluckFracL.n) ezConRefAvgPluckFracLDo();
    p2(27, Str("ezCon027ref.png"), G.ref, "Ref", G.antLenM1, Str("Ref") + dop(G.freqCenterRef), false, false);
    G.refAvg = G.ref.meanAxis0(); p1(227, "ezCon227refAvg.png", G.refAvg, "violet", Str("Ref Antenna Spectrum Average"));
    G.refByFreqBinSumAvg = G.ref.meanAxis1();
    appendStudy(G.refByFreqBinSumAvg, "======================================== Frequency study of Ref", "Ref", "refByFreqBinSumAvg", "-ezConRefFreqBinHide", false);
    pF(327, Str("ezCon327refByFreqAvg.png"), G.refByFreqBinSumAvg, "violet", Str("Ref Average Spectrum"));
    G.refByFreqBinMax = G.ref.maxAxis1();
    appendStudy(G.refByFreqBinMax, "============================ Frequency study of RefByFreqBinMax", "RefByFreqBinMax", "refByFreqBinMax", "-ezConRefFreqBinHide", false);
    pF(337, Str("ezCon337refByFreqMax.png"), G.refByFreqBinMax, "violet", Str("Ref Maximum Spectrum"));
    p2(37, Str("ezCon037refMax.png"), G.ref, "Ref", G.antLenM1, Str("RefMax") + dop(G.freqCenterRef), true, false);
    G.refMax = G.ref.maxAxis0(); p1(237, "ezCon237refMax.png", G.refMax, "violet", Str("Ref Reference Spectrum Maximum"));

    G.antBaseline = baselineOf(G.ant, G.ezConAntBaselineFreqBinsFracL);
    p1(241, "ezCon241antBaseline.png", G.antBaseline, "red", Str("Ant Baseline"));
    if (!G.ezConUseRefSub && !allNonZero(G.antBaseline)) for (i64 i = 0; i < G.antBaseline.n; i++) G.antBaseline[i] += 1e-30;
    G.antBAvg = divideRows(G.antB, G.ant, G.antBaseline, G.ezConUseRefSub != 0);
    p2(47, Str("ezCon047antB.png"), G.antB, "Ant", G.antLenM1, Str("AntB") + dop(G.freqCenter), false, false);
    p1(247, "ezCon247antBAvg.png", G.antBAvg, "red", Str("AntB Antenna Spectrum Average"));
    G.antBByFreqBinSumAvg = G.antB.meanAxis1(); pF(347, Str("ezCon347antBByFreqAvg.png"), G.antBByFreqBinSumAvg, "red", Str("AntB Average Spectrum"));
    G.antBByFreqBinMax = G.antB.maxAxis1(); pF(357, Str("ezCon357antBByFreqMax.png"), G.antBByFreqBinMax, "red", Str("AntB Maximum Spectrum"));
    p2(57, Str("ezCon057antBMax.png"), G.antB, "Ant", G.antLenM1, Str("AntBMax") + dop(G.freqCenter), true, false);
    G.antBMax = G.antB.maxAxis0(); p1(257, "ezCon257antBMax.png", G.antBMax, "red", Str("AntB Spectrum Maximum"));

    if (G.ezConAntXInput == -1) {
        if (1 < G.refQty) { G.ezConAntXInput = 6; prt("\n     refQty = %s  so ezConAntXInput changed to 6 for AntRB\n\n", commas(G.refQty).c()); }
        else { G.ezConAntXInput = 4; prt("\n     refQty = %s  so ezConAntXInput changed to 4 for AntB\n\n", commas(G.refQty).c()); }
    }
    const VI& L399 = G.ezCon399SignalSampleByFreqBinL;
    auto cap = [&](const Mat& m) { if (!G.ezCon399SignalSampleByFreqBin1d.n) G.ezCon399SignalSampleByFreqBin1d = colVec(m, L399[1]); };
    if (L399[0] == 14) cap(G.antB);
    if (L399[0] == 10) cap(G.ant);
    if (L399[0] == 12) cap(G.ref);

    // antRA = ant / ref (or ant - ref)
    if (!G.ezConUseRefSub) { bool z = false; for (i64 i = 0; i < G.ref.d.n; i++) if (G.ref.d[i] == 0) { z = true; break; } if (z) for (i64 i = 0; i < G.ref.d.n; i++) G.ref.d[i] += 1e-30; }
    G.antRA.init(G.ant.F, G.ant.N);
    for (i64 i = 0; i < G.ant.d.n; i++) G.antRA.d[i] = G.ezConUseRefSub ? G.ant.d[i] - G.ref.d[i] : G.ant.d[i] / G.ref.d[i];
    p2(61, Str("ezCon061antRA.png"), G.antRA, "Ant", G.antLenM1, Str("AntRA") + dop(G.freqCenter), false, false);
    G.antRAAvg = G.antRA.meanAxis0(); p1(261, "ezCon261antRAAvg.png", G.antRAAvg, "orange", Str("AntRA Antenna Spectrum Average"));
    pF(361, Str("ezCon361antRAByFreqAvg.png"), G.antRA.meanAxis1(), "orange", Str("AntRA Average Spectrum"));
    G.antRABaseline = baselineOf(G.antRA, G.ezConAntRABaselineFreqBinsFracL);
    p1(262, "ezCon262antRABasAvg.png", G.antRABaseline, "orange", Str("AntRA Baseline"));
    G.antRBAvg = divideRows(G.antRB, G.antRA, G.antRABaseline, G.ezConUseRefSub != 0);
    p2(67, Str("ezCon067antRB.png"), G.antRB, "Ant", G.antLenM1, Str("AntRB") + dop(G.freqCenter), false, false);
    p1(267, "ezCon267antRBAvg.png", G.antRBAvg, "orange", Str("AntRB Antenna Spectrum Average"));
    G.antRBByFreqBinSumAvg = G.antRB.meanAxis1(); pF(367, Str("ezCon367antRBByFreqAvg.png"), G.antRBByFreqBinSumAvg, "orange", Str("AntRB Average Spectrum"));
    G.antRBByFreqBinMax = G.antRB.maxAxis1(); pF(377, Str("ezCon377antRBByFreqMax.png"), G.antRBByFreqBinMax, "orange", Str("AntRB Maximum Spectrum"));
    p2(77, Str("ezCon077antRBMax.png"), G.antRB, "Ant", G.antLenM1, Str("AntRBMax") + dop(G.freqCenter), true, false);
    G.antRBMax = G.antRB.maxAxis0(); p1(277, "ezCon277antRBMax.png", G.antRBMax, "orange", Str("AntRB Spectrum Maximum"));
    if (L399[0] == 16) cap(G.antRB);

    G.antXNameL.clear();
    i64 xi = G.ezConAntXInput;
    if (xi == 0) { G.antX = G.ant; G.antXNameL.push(Str("ant")); G.antXNameL.push(Str("Ant")); }
    else if (xi == 2) { G.antX = G.ref; G.antXNameL.push(Str("ref")); G.antXNameL.push(Str("Ref")); }
    else if (xi == 4) { G.antX = G.antB; G.antXNameL.push(Str("antB")); G.antXNameL.push(Str("AntB")); }
    else if (xi == 5) { G.antX = G.antRA; G.antXNameL.push(Str("antRA")); G.antXNameL.push(Str("AntRA")); }
    else if (xi == 6) { G.antX = G.antRB; G.antXNameL.push(Str("antRB")); G.antXNameL.push(Str("AntRB")); }
    else fatal(fmt("ezConAntXInput = %lld is not supported (use 0, 2, 4, 5 or 6)", xi));
    G.ant.release(); G.ref.release(); G.antB.release(); G.antRA.release(); G.antRB.release();

    const Str& X = G.antXNameL[0]; const Str& XX = G.antXNameL[1];
    createAntXT();
    p2(81, Str("ezCon081") + X + "T.png", G.antXT, "Ant", G.antLenM1, XX + "T" + dop(G.freqCenter), false, false);
    G.antXTAvg = G.antXT.meanAxis0(); p1(281, (Str("ezCon281") + X + "TAvg.png").c(), G.antXTAvg, "green", XX + "T Antenna Spectrum Average");
    G.antXTByFreqBinSumAvg = G.antXT.meanAxis1(); pF(381, Str("ezCon381") + X + "TByFreqAvg.png", G.antXTByFreqBinSumAvg, "green", XX + "T Average Spectrum");
    appendStudy(G.antXTByFreqBinSumAvg, "======================================== Frequency study of AntXT", XX + "T", XX + "TByFreqBinSumAvg", "-ezConAntFreqBinHide", true);
    if (gate(382)) plot382();
    G.antXTByFreqBinMax = G.antXT.maxAxis1(); pF(393, Str("ezCon393") + X + "TByFreqMax.png", G.antXTByFreqBinMax, "green", XX + "T Maximum Spectrum");

    // createEzConOutEzbB
    for (i64 n = 0; n < G.antLen; n++) {
        double* c = G.ezConOut.col(n);
        c[10] = G.antAvg[n]; c[11] = G.antMax[n]; c[12] = G.refAvg[n]; c[13] = G.refMax[n]; c[14] = G.antBAvg[n]; c[15] = G.antBMax[n]; c[16] = G.antRBAvg[n]; c[17] = G.antRBMax[n];
    }
    createAntXTV();
    createAntXTVT();
    G.antXT.release();
    if (G.ezConAntXTVTMaxPluckQtyL.n || G.ezConAntXTVTMaxPluckValL.n) ezConAntXTVTMaxPluckDo();
    if (G.ezConAntXTVTAvgPluckQtyL.n || G.ezConAntXTVTAvgPluckValL.n) ezConAntXTVTAvgPluckDo();
    if (G.ezConAntXTVTPluckL.n) ezConAntXTVTPluckDo();
    p2(82, Str("ezCon082") + X + "TV.png", G.antXTV, "Ant", G.antLenM1, XX + "TV" + dop(G.freqCenter), false, false);
    G.antXTVAvg = G.antXTV.meanAxis0(); p1(282, (Str("ezCon282") + X + "TVAvg.png").c(), G.antXTVAvg, "green", XX + "TV Antenna Spectrum Average");
    pF(383, Str("ezCon383") + X + "TVByFreqAvg.png", G.antXTV.meanAxis1(), "green", XX + "TV Average Spectrum");
    pF(394, Str("ezCon394") + X + "TVByFreqMax.png", G.antXTV.maxAxis1(), "green", XX + "TV Maximum Spectrum");
    if (G.ezConAntXTVTClipL.n) ezConAntXTVTClipDo();
    if (G.ezConAntXTVTSmooth) ezConAntXTVTSmoothDo();
    p2(86, Str("ezCon086") + X + "TVT0.png", G.antXTVT, "Ant", G.antLenM1, XX + "TVT" + dop(G.freqCenter), false, false);
    p2(96, Str("ezCon096") + X + "TVTMax0.png", G.antXTVT, "Ant", G.antLenM1, XX + "TVTMax" + dop(G.freqCenter), true, false);
    G.antXTVTByFreqBinSumAvg = G.antXTVT.meanAxis1(); pF(386, Str("ezCon386") + X + "TVTByFreqAvg0.png", G.antXTVTByFreqBinSumAvg, "green", XX + "TVT Average Spectrum");
    G.antXTVTByFreqBinMax = G.antXTVT.maxAxis1(); pF(396, Str("ezCon396") + X + "TVTByFreqMax0.png", G.antXTVTByFreqBinMax, "green", XX + "TVT Maximum Spectrum");
    if (gate(391)) { const VD* s[6] = {&G.antByFreqBinSumAvg, &G.refByFreqBinSumAvg, &G.antBByFreqBinSumAvg, &G.antRBByFreqBinSumAvg, &G.antXTByFreqBinSumAvg, &G.antXTVTByFreqBinSumAvg};
        plotOverlay(Str("ezCon391ByFreqAvg.png"), s, Str("Autoscaled ByFreqBinSumAvg:   Ant(blue), AntB(red),\nref(violet), AntRB(orange), ") + X + "T(green), " + X + "TVT(grey)"); }
    if (gate(392)) { const VD* s[6] = {&G.antByFreqBinMax, &G.refByFreqBinMax, &G.antBByFreqBinMax, &G.antRBByFreqBinMax, &G.antXTByFreqBinMax, &G.antXTVTByFreqBinMax};
        plotOverlay(Str("ezCon392ByFreqAvg.png"), s, Str("Autoscaled ByFreqBinMax:   Ant(blue), AntB(red),\nref(violet), AntRB(orange), ") + X + "T(green), " + X + "TVT(grey)"); }
    // ezCon plots 399 only from AntXTVT; here a spectrum captured from Ant/Ref/AntB/AntRB is plotted as well
    if (L399[1] < 18) { if (!G.ezCon399SignalSampleByFreqBin1d.n) G.ezCon399SignalSampleByFreqBin1d = colVec(G.antXTVT, L399[1]); plot399(); }
    if (G.ezConAntXTVTFreqBinsClipL.n) ezConAntXTVTFreqBinsClipDo();

    Str n087 = Str("ezCon087") + X + "TVT.png";
    if (gate(87)) { plot2dSamples(n087, G.antXTVT, Str("Ant"), G.antLenM1, XX + "TVT" + dop(G.freqCenter), false, false); if (G.ezCon087Csv) ezCon087CsvDo(n087); }
    if (gate(88)) plotFall(Str("ezCon088") + X + "TVTByFreqAvgFall.png", false);
    { VD av = G.antXTVT.meanAxis0(); const VD& lv = G.ezConAntXTVTLevelL;
      for (i64 n = 0; n < G.antLen; n++) {
          G.ezConOut.at(18, n) = av[n] * lv[0] / lv[2] + lv[1] - lv[3];
          const double* s = G.antXTVT.col(n); double sw = 0, ss = 0; for (i64 f = 0; f < G.antXTVT.F; f++) { sw += s[f] * (double)f; ss += s[f]; }
          G.ezConOut.at(9, n) = (sw / ss) * G.freqStep - G.dopplerSpanD2;
      } }
    p1(287, (Str("ezCon287") + X + "TVTAvg.png").c(), colOf(18), "green", XX + "TVT Antenna Spectrum Average");
    G.antXTVTByFreqBinSumAvg = G.antXTVT.meanAxis1(); pF(387, Str("ezCon387") + X + "TVTByFreqAvg.png", G.antXTVTByFreqBinSumAvg, "green", XX + "TVT Average Spectrum");
    if (gate(388)) plotAll(Str("ezCon388") + X + "TVTByFreqAvgAll.png", false);
    p2(97, Str("ezCon097") + X + "TVTMax.png", G.antXTVT, "Ant", G.antLenM1, XX + "TVTMax" + dop(G.freqCenter), true, false);
    if (gate(98)) plotFall(Str("ezCon098") + X + "TVTByFreqMaxFall.png", true);
    { VD mx = G.antXTVT.maxAxis0(); const VD& lv = G.ezConAntXTVTLevelL; for (i64 n = 0; n < G.antLen; n++) G.ezConOut.at(19, n) = mx[n] * lv[0] / lv[2] + lv[1] - lv[3]; }
    p1(297, (Str("ezCon297") + X + "TVTMax.png").c(), colOf(19), "green", XX + "TVT Spectrum Maximum");
    G.antXTVTByFreqBinMax = G.antXTVT.maxAxis1(); pF(397, Str("ezCon397") + X + "TVTByFreqMax.png", G.antXTVTByFreqBinMax, "green", XX + "TVT Maximum Spectrum");
    if (gate(398)) plotAll(Str("ezCon398") + X + "TVTByFreqMaxAll.png", true);
    if (gate(800)) plot800();
    if (G.ezConAntXTVTIntegrate) ezConAntXTVTIntegrateDo();
    if (18 <= L399[1]) { if (!G.ezCon399SignalSampleByFreqBin1d.n) G.ezCon399SignalSampleByFreqBin1d = colVec(G.antXTVT, L399[1]); plot399(); }

    writeFileEzb();

    if (gate(100)) {
        VD t = colOf(0); double base = (double)(i64)t[0]; for (i64 i = 0; i < t.n; i++) t[i] -= base;
        auto isoS = [](double mjd) { Str s = UtcTime::fromMjd(mjd).iso(); return s.sub(0, 10) + "   " + s.sub(11, s.len()); };
        VD c0 = colOf(0);
        plot1dSamplesAnt(Str("ezCon100timeUtcMjd.png"), t, VD(), "green", Str("Relative UTC Time in Modified Julian Day\n\nMinimum = ") + isoS(vmin(c0)) + "\n\nMaximum = " + isoS(vmax(c0)));
    }
    p1(101, "ezCon101raH.png", colOf(1), "green", Str("Right Ascension (hours)"), 0., 24.);
    p1(102, "ezCon102decDeg.png", colOf(2), "green", Str("Declination (degrees)"), -90., 90.);
    p1(103, "ezCon103gLatDeg.png", colOf(3), "green", Str("Galactic Latitude (degrees)"), -90., 90.);
    p1(104, "ezCon104gLonDeg.png", colOf(4), "green", Str("Galactic Longitude (degrees)"), -180., 180.);
    p1(105, "ezCon105vlsr.png", colOf(5), "green", Str("receding Velocity of Local Standard of Rest (VLSR) (km/s)"));
    p1(107, "ezCon107azimuth.png", colOf(7), "green", Str("Azimuth (Degrees)"));
    p1(108, "ezCon108elevation.png", colOf(8), "green", Str("Elevation (Degrees)"));
    p1(109, "ezCon109antXTVTCmDop.png", colOf(9), "green", Str("AntXTVT Center of Mass of Doppler (MHz)"));
    p1(110, "ezCon110antAvg.png", colOf(10), "blue", Str("Ant Antenna Spectrum Average"));
    p1(111, "ezCon111antMax.png", colOf(11), "blue", Str("Ant Antenna Spectrum Maximum"));
    p1(112, "ezCon112refAvg.png", colOf(12), "violet", Str("Reference Spectrum Average"));
    p1(113, "ezCon113refMax.png", colOf(13), "violet", Str("Reference Spectrum Maximum"));
    p1(114, "ezCon114antBAvg.png", colOf(14), "red", Str("AntB Spectrum Average"));
    p1(115, "ezCon115antBMax.png", colOf(15), "red", Str("AntB Spectrum Maximum"));
    p1(116, "ezCon116antRBAvg.png", colOf(16), "orange", Str("AntRB Spectrum Average"));
    p1(117, "ezCon117antRBMax.png", colOf(17), "orange", Str("AntRB Spectrum Maximum"));
    p1(118, (Str("ezCon118") + X + "TVTAvg.png").c(), colOf(18), "green", XX + "TVT Spectrum Average");
    p1(119, (Str("ezCon119") + X + "TVTMax.png").c(), colOf(19), "green", XX + "TVT Spectrum Maximum");
    if (gate(191)) plot191();

    writeFileGalRaDecNear();
    writeFileGal();
    writeFileGLon();
    G.antXTVT.release(); G.antXTV.release();
    plotGalactic();
    saveJoinAll();

    // ezConStudy file and goodbye
    OutFile st; if (!st.open(G.fileWriteNameStudy.c())) fatal(Str("Can not open ") + G.fileWriteNameStudy);
    st.w(G.studyOutString); st.w(studyText());
    prt("\n\n\n ezConPlotRangeL = %s\n", pyListI(G.ezConPlotRangeL).c());
    st.w(G.OutFreqString + "\n\n\n\n");
    double el = wallSeconds() - startTime;
    Str O = Str("\n rawLen = ") + commas(G.rawLen) + "\n refQty = " + commas(G.refQty) + "\n antLen = " + commas(G.antLen) + "\n";
    O += Str("\n That ezCon260906aCpp241226V1.4 command,\n   ") + G.commandString + "\n";
    O += fmt(" took %lld seconds = %1.1f minutes\n", (i64)el, el / 60.);
    { Str c = ctimeStr(); O += Str(" Now = ") + c.sub(0, c.len() - 5) + "\n"; }
    O += Str("\n programRevision = ") + PROGRAM_REVISION + "\n";
    outln(O); st.w(O + "\n"); st.close();
    outln("\n\n\n\n\n       The Society of Amateur Radio Astronomers (SARA)\n                    radio-astronomy.org\n\n\n\n\n");
    outFlush();
    return 0;
}

#ifdef _WIN32
// Our own entry point replaces the C runtime start-up, so the C++ constructors of global objects
// (the option defaults in G, constant strings ...) must be run here, as the MSVC start-up code does.
typedef void (*InitFn)();
#pragma section(".CRT$XCA", read)
#pragma section(".CRT$XCZ", read)
extern "C" __declspec(allocate(".CRT$XCA")) InitFn __xc_a[] = {nullptr};
extern "C" __declspec(allocate(".CRT$XCZ")) InitFn __xc_z[] = {nullptr};
static void runStaticConstructors() { for (InitFn* f = __xc_a; f < __xc_z; f++) if (*f) (*f)(); }
extern "C" void mainCRTStartup() {
    runStaticConstructors();
    SetConsoleOutputCP(65001);
    wchar_t* cl = GetCommandLineW();
    // CommandLineToArgvW rules (simplified, handles quotes and backslashes before quotes)
    Vec<Str> all; i64 i = 0; Vec<wchar_t> cur;
    while (cl[i]) {
        while (cl[i] == L' ' || cl[i] == L'\t') i++;
        if (!cl[i]) break;
        cur.clear(); bool q = false;
        while (cl[i] && (q || (cl[i] != L' ' && cl[i] != L'\t'))) {
            if (cl[i] == L'\\') { i64 bs = 0; while (cl[i] == L'\\') { bs++; i++; }
                if (cl[i] == L'"') { for (i64 k = 0; k < bs / 2; k++) cur.push(L'\\'); if (bs % 2) { cur.push(L'"'); i++; } }
                else for (i64 k = 0; k < bs; k++) cur.push(L'\\');
                continue; }
            if (cl[i] == L'"') { if (all.n == 0) { q = !q; i++; continue; } if (q && cl[i + 1] == L'"') { cur.push(L'"'); i += 2; continue; } q = !q; i++; continue; }
            cur.push(cl[i]); i++;
        }
        cur.push(0); all.push(narrow(cur.d));
    }
    Vec<Str> args; for (i64 k = 1; k < all.n; k++) args.push(all[k]);
    int r = ezConMain(args, all.n ? all[0] : Str("ezCon260906aCpp241226V1.4.exe"));
    fflush(RT_STDOUT);
    exit(r);
}
#else
int main(int argc, char** argv) {
    Vec<Str> args; for (int k = 1; k < argc; k++) args.push(Str(argv[k]));
    return ezConMain(args, Str(argv[0]));
}
#endif
