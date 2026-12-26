// ezc_proc.h - data reading and signal processing for ezCon260906aCpp241226V1.4 (follows ezCon260906a.py step by step)
#pragma once
#include "ezc_state.h"

// ------------------------------------------------------------------ fast line tokenizer
struct Tok { const char* p; i64 n; };
static inline void tokenize(const char* a, const char* e, Vec<Tok>& t) {
    t.clear();
    while (a < e) {
        while (a < e && (*a == ' ' || *a == '\t' || *a == '\r' || *a == '\f' || *a == '\v')) a++;
        if (a >= e) break;
        const char* b = a; while (b < e && !(*b == ' ' || *b == '\t' || *b == '\r' || *b == '\f' || *b == '\v')) b++;
        t.push(Tok{a, b - a}); a = b;
    }
}
static inline double tokF(const Tok& t) {
    char buf[64]; i64 n = t.n < 63 ? t.n : 63; memcpy(buf, t.p, (usize)n); buf[n] = 0; return strtod(buf, nullptr);
}
static inline Str tokS(const Tok& t) { return Str(t.p, t.n); }

static AstroPrecise g_ap;
static void pointingFromRaDec(double raH, double decDeg, double mjd, double& az, double& el) {
    g_ap.latR = G.ezRAObsLatFile * D2R; g_ap.lonR = G.ezRAObsLonFile * D2R; g_ap.hKm = G.ezRAObsAmslFile / 1000.0;
    g_ap.icrsToAltaz(sph(raH * 15.0 * D2R, decDeg * D2R), mjd, az, el);
}
static void pointingFromGal(double gLat, double gLon, double mjd, double& az, double& el) {
    g_ap.latR = G.ezRAObsLatFile * D2R; g_ap.lonR = G.ezRAObsLonFile * D2R; g_ap.hKm = G.ezRAObsAmslFile / 1000.0;
    V3 icrs = mulT(ICRS2GAL, sph(gLon * D2R, gLat * D2R));
    g_ap.icrsToAltaz(icrs, mjd, az, el);
}

// ------------------------------------------------------------------ readDataDir
static void readDataDir() {
    outln("\n   readDataDir ===============");
    G.rawLen = 0; G.refQty = 0;
    bool feedRefOnThis = false; i64 dataFileIdxThis = -1; bool pointingNew = false; Vec<Str> pointingSplit; Str pointing0;
    i64 useLast, useStart, useStop, useIdx = 2;
    if (G.ezConRawSamplesUseL.n) { useLast = G.ezConRawSamplesUseL.back(); useStart = G.ezConRawSamplesUseL[0]; useStop = G.ezConRawSamplesUseL[1]; }
    else { useLast = 99999999999LL; useStart = 0; useStop = useLast; }
    i64 sampleCount = 0;
    Vec<Str> dirList = splitWs(G.cmdDirectoryS.c());
    G.studyOutString = "\n";
    G.studyOutString += Str("now = UTC time ") + utcNowIso() + "\n";
    G.studyOutString += Str("programRevision = ") + PROGRAM_REVISION + "\n";
    G.studyOutString += "Python sys.version = (not used - compiled C++ ezCon260906aCpp241226V1.4)\n";
    G.studyOutString += "matplotlib.__version__ = (not used - built-in plotting)\n\n";
    G.studyOutString += Str("Python commandString = ") + G.commandString + "\n\n";
    const double REF_EL = 999.9;
    double dataAz = 0, dataEl = 0; i64 F = 0;
    G.raw.F = 0; G.raw.d.reserve(1 << 20);
    Vec<Tok> tk;
    for (i64 dc = 0; dc < dirList.n; dc++) {
        Str directory = dirList[dc]; Vec<Str> fileList;
        bool single = directory.lower().endsWith(".txt");
        if (single) fileList.push(directory);
        else if (!listDir(directory.c(), fileList)) { outln(Str(" ========== Can not read directory ") + directory); continue; }
        for (i64 fc = 0; fc < fileList.n; fc++) {
            Str name = fileList[fc];
            if (!name.lower().endsWith(".txt")) continue;
            Str full = single ? name : (directory + Str(PATHSEP == '\\' ? "\\" : "/") + name);
            outln(Str(" inspecting ") + full);
            Vec<char> buf; if (!readWholeFile(full.c(), buf)) { outln(Str(" ========== Can not open ") + full); continue; }
            const char* p = buf.d; const char* end = buf.d + buf.n;
            auto nextLine = [&](const char*& a, const char*& b) -> bool { if (p >= end) return false; a = p; const char* q = p; while (q < end && *q != '\n') q++; b = q; p = q < end ? q + 1 : q; return true; };
            auto nextContent = [&](const char*& a, const char*& b) -> bool {   // skip blank and comment lines
                while (nextLine(a, b)) { tokenize(a, b, tk); if (tk.n && tk[0].p[0] != '#') return true; } return false; };
            const char *la, *lb;
            if (!nextContent(la, lb)) continue;
            if (lb - la < 10 || memcmp(la, "from ezCol", 10) != 0) continue;
            dataFileIdxThis++;
            Str st = fmt("data file = %s = ", commas(dataFileIdxThis).c()) + (single ? Str(".") + Str(PATHSEP == '\\' ? "\\" : "/") + name : full);
            outln(Str(" ") + st); G.studyOutString += st + "\n";
            if (!nextContent(la, lb)) continue;
            if (tk.n < 6) fatal(Str("bad location line in ") + full);
            G.ezRAObsLatFile = tokF(tk[1]); G.ezRAObsLonFile = tokF(tk[3]); G.ezRAObsAmslFile = tokF(tk[5]);
            if (tk.n > 7) { Str nm; for (i64 k = 7; k < tk.n; k++) { if (k > 7) nm += " "; nm += tokS(tk[k]); } G.ezRAObsNameFile = nm; }
            outln(Str("   ezRAObsLatFile  =  ") + pyFloat(G.ezRAObsLatFile)); outln(Str("   ezRAObsLonFile  =  ") + pyFloat(G.ezRAObsLonFile));
            outln(Str("   ezRAObsAmslFile =  ") + pyFloat(G.ezRAObsAmslFile)); outln(Str("   ezRAObsNameFile =  ") + G.ezRAObsNameFile);
            if (!nextContent(la, lb)) continue;
            if (tk.n < 6) fatal(Str("bad frequency line in ") + full);
            G.fileFreqMin = tokF(tk[1]) + G.ezConAddMHz; G.fileFreqMax = tokF(tk[3]) + G.ezConAddMHz; G.fileFreqBinQty = (i64)tokF(tk[5]);
            if (G.raw.F && G.raw.F != G.fileFreqBinQty) fatal(Str("data files have different freqBinQty: ") + full);
            F = G.fileFreqBinQty; G.raw.F = F;
            dataAz = G.ezConAzDeg + G.ezConAddAzDeg; dataEl = G.ezConElDeg + G.ezConAddElDeg;
            i64 fileRawLen = 0;
            while (sampleCount <= useLast && nextLine(la, lb)) {
                tokenize(la, lb, tk); if (!tk.n) continue;
                if (tk[0].p[0] == '#') continue;
                Str w0 = Str(tk[0].p, rmin<i64>(tk[0].n, 8)).lower();
                if (tk[0].n <= 7 && (w0 == "azdeg" || w0 == "az" || w0 == "rah" || w0 == "glatdeg")) {
                    pointingSplit.clear(); for (i64 k = 0; k < tk.n; k++) pointingSplit.push(tokS(tk[k])); pointing0 = w0; pointingNew = true; continue;
                }
                if (useStop < sampleCount) { useStart = G.ezConRawSamplesUseL[useIdx]; useStop = G.ezConRawSamplesUseL[useIdx + 1]; useIdx += 2; }
                if (useStart <= sampleCount && sampleCount <= useStop) {
                    UtcTime t; if (!parseFitsTime(tk[0].p, tk[0].n, t)) fatal(Str("can not read time '") + tokS(tk[0]) + "' in " + full);
                    if (tk.n < F + 1) fatal(fmt("data line has %lld values, expected %lld, in ", tk.n - 1, F) + full);
                    i64 o = G.raw.d.n; G.raw.d.resize(o + F);
                    double* dst = G.raw.d.d + o;
                    if (G.ezConInputdB) for (i64 f = 0; f < F; f++) dst[f] = 0.001 * pow(10., 0.1 * tokF(tk[f + 1]));
                    else for (i64 f = 0; f < F; f++) dst[f] = tokF(tk[f + 1]);
                    if (G.ezConRefMode == 10) { const Tok& lt = tk.back(); feedRefOnThis = false; for (i64 k = 0; k < lt.n; k++) if (lt.p[k] == 'r' || lt.p[k] == 'R') feedRefOnThis = true; }
                    if (pointingNew) {
                        if (pointing0 == "azdeg" || pointing0 == "az") { dataAz = strtod(pointingSplit[1].c(), nullptr); dataEl = strtod(pointingSplit[3].c(), nullptr); }
                        else if (pointing0 == "rah") { pointingFromRaDec(strtod(pointingSplit[1].c(), nullptr), strtod(pointingSplit[3].c(), nullptr), t.mjd(), dataAz, dataEl);
                            outln(Str("   \"raH\" line input to dataAzimuthDeg   = ") + pyFloat(dataAz)); outln(Str("                       dataElevationDeg = ") + pyFloat(dataEl)); }
                        else { pointingFromGal(strtod(pointingSplit[1].c(), nullptr), strtod(pointingSplit[3].c(), nullptr), t.mjd(), dataAz, dataEl);
                            outln(Str("   \"gLatDeg\" line input to dataAzimuthDeg   = ") + pyFloat(dataAz)); outln(Str("                           dataElevationDeg = ") + pyFloat(dataEl)); }
                        dataAz += G.ezConAddAzDeg; dataEl += G.ezConAddElDeg;
                        if (90. < dataEl) { dataEl = 180. - dataEl; dataAz -= 180.; }
                        if (dataAz < 0.) dataAz += 360.;
                        if (360. <= dataAz) dataAz -= 360.;
                        outln(Str("   dataAzimuthDeg   = ") + pyFloat(dataAz)); outln(Str("   dataElevationDeg = ") + pyFloat(dataEl));
                        pointingNew = false;
                    }
                    G.dataFileIdx.push(dataFileIdxThis); G.dataTimeUtc.push(t); G.azimuthDeg.push(dataAz);
                    if (feedRefOnThis) { G.elevationDeg.push(REF_EL); G.refQty++; } else G.elevationDeg.push(dataEl);
                    fileRawLen++; G.rawLen++;
                }
                sampleCount++;
            }
            prt("\r samplesRead= %s   fileRawLen= %s   rawLen= %s   antLen ?= %s             \n", commas(sampleCount).c(), commas(fileRawLen).c(), commas(G.rawLen).c(), commas(G.rawLen - G.refQty).c());
            G.studyOutString += Str("                                         ") + fmt("Total raw samples = %s, fileRawLen = %s\n", commas(G.rawLen).c(), commas(fileRawLen).c());
            G.fileNameLast = name;
        }
    }
    if (!G.rawLen) fatal("no data file loaded");
    G.raw.N = G.rawLen;
    prt("                         Total           samples read   = %s\n", commas(G.rawLen).c());
    prt("                         Total Reference samples read   = %s\n", commas(G.refQty).c());
    prt("                         Total Antenna   samples read   = %s\n", commas(G.rawLen - G.refQty).c());
    G.studyOutString += fmt("\n Total           samples read   = %s", commas(G.rawLen).c());
    G.studyOutString += fmt("\n Total Reference samples read   = %s", commas(G.refQty).c());
    G.studyOutString += fmt("\n Total Antenna   samples read   = %s\n", commas(G.rawLen - G.refQty).c());
    if (G.ezRAObsLat == -999) G.ezRAObsLat = G.ezRAObsLatFile;
    if (G.ezRAObsLon == -999) G.ezRAObsLon = G.ezRAObsLonFile;
    if (G.ezRAObsAmsl == -999) G.ezRAObsAmsl = G.ezRAObsAmslFile;
    if (!G.ezRAObsName.len()) G.ezRAObsName = G.ezRAObsNameFile;
    outln(Str("   ezRAObsLat  =  ") + pyFloat(G.ezRAObsLat)); outln(Str("   ezRAObsLon  =  ") + pyFloat(G.ezRAObsLon));
    outln(Str("   ezRAObsAmsl =  ") + pyFloat(G.ezRAObsAmsl)); outln(Str("   ezRAObsName =  ") + G.ezRAObsName);
    if (G.ezRAObsLat < -90 || 90 < G.ezRAObsLat) fatal(Str("ezRAObsLat = ") + pyFloat(G.ezRAObsLat) + " is silly\n                            Required: -90 <= ezRAObsLat <= +90");
    if (G.ezRAObsLon < -180 || 180 < G.ezRAObsLon) fatal(Str("ezRAObsLon = ") + pyFloat(G.ezRAObsLon) + " is silly\n                            Required: -180 <= ezRAObsLon <= +180");
    if (G.ezConAzDeg != -999) G.azimuthDeg.fill(G.ezConAzDeg + G.ezConAddAzDeg);
    if (G.ezConElDeg != -999) { double e = G.ezConElDeg + G.ezConAddElDeg; for (i64 n = 0; n < G.rawLen; n++) if (G.elevationDeg[n] != REF_EL) G.elevationDeg[n] = e; }
}

static void openFiles() {
    Str base = baseName(G.fileNameLast); base = base.sub(0, base.len() - 4);
    G.fileWriteNameEzb = base + ".ezb"; G.fileWriteNameStudy = base + "_ezConStudy.txt";
    outln(Str("   opening ") + G.fileWriteNameEzb); outln(Str("   opening ") + G.fileWriteNameStudy);
    OutFile t; if (!t.open(G.fileWriteNameEzb.c())) fatal(Str("Can not open \n ") + G.fileWriteNameEzb + "\n file to write data out"); t.close();
    if (!t.open(G.fileWriteNameStudy.c())) fatal(Str("Can not open \n ") + G.fileWriteNameStudy + "\n file to write data out"); t.close();
}

// ------------------------------------------------------------------ rawPlotPrep
static void rawPlotPrep() {
    outln("\n   rawPlotPrep ===============");
    G.rawLenM1 = G.rawLen - 1;
    G.freqStep = (G.fileFreqMax - G.fileFreqMin) / (double)(G.fileFreqBinQty - 1);
    G.freqCenterRaw = (G.fileFreqMin + G.fileFreqMax) / 2.;
    G.dopplerSpanRawD2 = (G.fileFreqMax - G.fileFreqMin) / 2.;
    if (!G.ezConAntXTVTFreqBinsClipUpdate) {
        if (G.ezConRefMode == 30) {
            G.freqCenter = G.ezConRefMode30L[0]; G.freqCenterRef = G.ezConRefMode30L[1]; G.dopplerSpanD2 = G.ezConRefMode30L[2] / 2.;
            G.freqBinQty = (i64)(G.ezConRefMode30L[2] / G.freqStep + 0.5);
        } else { G.freqCenter = G.freqCenterRaw; G.freqCenterRef = G.freqCenterRaw; G.dopplerSpanD2 = G.dopplerSpanRawD2; G.freqBinQty = G.fileFreqBinQty; }
    }
    outln(Str("                         freqStep = ") + pyFloat(G.freqStep));
    outln(Str("                         freqCenter    = ") + pyFloat(G.freqCenter));
    outln(Str("                         dopplerSpanD2 = ") + pyFloat(G.dopplerSpanD2));
    prt("                         fileFreqBinQty = %lld\n                         freqBinQty     = %lld\n", G.fileFreqBinQty, G.freqBinQty);
    G.titleS = Str("  ") + baseName(G.fileNameLast) + "           " + G.ezRAObsName + "          (" + PROGRAM_NAME + ")";
    auto ticks = [](double s, const char* f) { Vec<Str> L;
        for (int k = -12; k <= 12; k++) { if (k == 0) L.push(Str("0.")); else L.push(fmt(f, s * k / 12.)); } L.push(Str("")); return L; };
    G.yTickHeatRawL = ticks(G.dopplerSpanRawD2, "%0.1f");
    if (fmt("%0.1f", G.dopplerSpanD2) == "1.2") {
        const char* t[] = {"-1.2", "", "-1.", "", "", "", "", "-0.5", "", "", "", "", "0.", "", "", "", "", "0.5", "", "", "", "", "1.", "", "1.2", ""};
        G.yTickHeatL.clear(); for (int k = 0; k < 26; k++) G.yTickHeatL.push(Str(t[k]));
    } else G.yTickHeatL = ticks(G.dopplerSpanD2, G.dopplerSpanD2 < 1.2 ? "%0.2f" : "%0.1f");
    G.byFreqBinRawX.resize(G.fileFreqBinQty); for (i64 i = 0; i < G.fileFreqBinQty; i++) G.byFreqBinRawX[i] = (double)i * G.freqStep - G.dopplerSpanRawD2;
    G.byFreqBinX.resize(G.freqBinQty); for (i64 i = 0; i < G.freqBinQty; i++) G.byFreqBinX[i] = (double)i * G.freqStep - G.dopplerSpanD2;
}

// ------------------------------------------------------------------ raw filters
static void ezConRawFreqBinTrimLDo() {
    if (G.ezConRawFreqBinTrimL.n) {
        outln("   ezConRawFreqBinTrimLDo ===============");
        for (i64 i = 0; i + 2 < G.ezConRawFreqBinTrimL.n; i += 3) {
            i64 a = (i64)G.ezConRawFreqBinTrimL[i], b = (i64)G.ezConRawFreqBinTrimL[i + 1]; double v = G.ezConRawFreqBinTrimL[i + 2];
            for (i64 f = rmax<i64>(0, a); f <= b && f < G.fileFreqBinQty; f++) { outln(fmt("                         FreqBin %lld set to ", f) + pyFloat(v)); for (i64 n = 0; n < G.rawLen; n++) G.raw.at(f, n) = v; }
        }
    }
    if (G.ezConRawFreqTrimL.n) {
        outln("   ezConRawFreqTrimLDo ===============");
        for (i64 i = 0; i + 2 < G.ezConRawFreqTrimL.n; i += 3) {
            double v = G.ezConRawFreqTrimL[i + 2];
            for (i64 f = 0; f < G.fileFreqBinQty; f++) {
                double fr = G.freqCenterRaw + G.byFreqBinRawX[f];
                if (G.ezConRawFreqTrimL[i] <= fr && fr <= G.ezConRawFreqTrimL[i + 1]) {
                    outln(fmt("                         FreqBin %lld = ", f) + pyFloat(fr) + " MHz set to " + pyFloat(v));
                    for (i64 n = 0; n < G.rawLen; n++) G.raw.at(f, n) = v;
                }
            }
        }
    }
}
static double rowMean(const Mat& m, i64 f) { double s = 0; for (i64 n = 0; n < m.N; n++) s += m.at(f, n); return s / (double)m.N; }
static void copyRow(Mat& m, i64 dst, i64 src) { for (i64 n = 0; n < m.N; n++) m.at(dst, n) = m.at(src, n); }
// hide = replace a frequency bin with its lower or higher neighbour.  ref uses the opposite choice (as ezCon).
static void freqBinHide(Mat& m, const VI& L, i64 limitQty, const char* name, bool refStyle) {
    prt("   %sFreqBinHideLDo ===============\n", name);
    for (i64 i = 0; i < L.n; i++) {
        i64 h = L[i]; if (h < 0 || h >= m.F) { prt("   %s FreqBinHide %lld out of range, ignored\n", name, h); continue; }
        double lo = h <= 0 ? (refStyle ? -999999. : 999999.) : rowMean(m, h - 1);
        double hi = h >= limitQty - 1 ? (refStyle ? -999999. : 999999.) : rowMean(m, h + 1);
        bool useLower = refStyle ? (hi < lo) : (lo < hi);
        if (useLower && h - 1 >= 0) { prt("   ezCon%sFreqBinHideL[%lld] = %lld, using lower  freqBin neighbor\n", name, i, h); copyRow(m, h, h - 1); }
        else if (h + 1 < m.F) { prt("   ezCon%sFreqBinHideL[%lld] = %lld, using higher freqBin neighbor\n", name, i, h); copyRow(m, h, h + 1); }
        else if (h - 1 >= 0) copyRow(m, h, h - 1);
    }
}

// ------------------------------------------------------------------ ezConOut columns 0-8 (createEzConOutEzbA)
static void createEzConOutEzbA() {
    outln("\n   createEzConOutEzbA ===============");
    prt("                         ezConAstroMath = %lld\n", G.ezConAstroMath);
    G.ezConOut.init(20, G.rawLen);
    AstroPrecise ap; ap.latR = G.ezRAObsLat * D2R; ap.lonR = G.ezRAObsLon * D2R; ap.hKm = G.ezRAObsAmsl / 1000.0;
    for (i64 n = 0; n < G.rawLen; n++) {
        double mjd = G.dataTimeUtc[n].mjd(); AstroOut o{0, 0, 0, 0, 0};
        if (G.ezConAstroMath == 1) o = astroMath1(G.azimuthDeg[n], G.elevationDeg[n], G.ezRAObsLat, G.ezRAObsLon, G.dataTimeUtc[n].iso(), mjd, G.ezConUseVlsr != 0);
        else if (G.ezConAstroMath == 2) o = ap.fromAltaz(G.azimuthDeg[n], G.elevationDeg[n], mjd, G.ezConUseVlsr != 0);
        double* c = G.ezConOut.col(n);
        c[0] = mjd; c[1] = o.raH; c[2] = o.decDeg; c[3] = o.gLatDeg; c[4] = o.gLonDeg; c[5] = o.vlsr; c[6] = 1.; c[7] = G.azimuthDeg[n]; c[8] = G.elevationDeg[n];
    }
    prt("   %s   Total samples processed for signals     = %s of %s\n", G.fileNameLast.c(), commas(G.rawLen).c(), commas(G.rawLen).c());
}
static void keepEzConOutRows(const Vec<char>& keep) { G.ezConOut = G.ezConOut.keepCols(keep); VI d; for (i64 n = 0; n < keep.n; n++) if (keep[n]) d.push(G.dataFileIdx[n]); G.dataFileIdx = d;
    // V1.4 (241226): the times and raw sample numbers too. V1.3 kept those of the reference samples, so the clock on the charts
    // against the antenna samples ran slow (at half speed when every second sample is a reference).
    if (G.dataTimeUtc.n == keep.n) { Vec<UtcTime> u; for (i64 n = 0; n < keep.n; n++) if (keep[n]) u.push(G.dataTimeUtc[n]); G.dataTimeUtc = u; }
    if (G.rawIndex.n == keep.n) { VI r; for (i64 n = 0; n < keep.n; n++) if (keep[n]) r.push(G.rawIndex[n]); G.rawIndex = r; }
}

// baseline average of each sample over two frequency bands
static VD baselineOf(const Mat& m, const VD& frac) {
    i64 b[4]; for (int i = 0; i < 4; i++) b[i] = (i64)(frac[i] * (double)(G.freqBinQty - 1));
    VD r(m.N); double div = (double)((b[1] - b[0]) + (b[3] - b[2]));
    for (i64 n = 0; n < m.N; n++) { const double* c = m.col(n); double s = 0; for (i64 f = rmax<i64>(0, b[0]); f < b[1] && f < m.F; f++) s += c[f]; double s2 = 0; for (i64 f = rmax<i64>(0, b[2]); f < b[3] && f < m.F; f++) s2 += c[f]; r[n] = (s + s2) / div; }
    return r;
}
static bool allNonZero(const VD& v) { for (i64 i = 0; i < v.n; i++) if (v[i] == 0) return false; return true; }

void plotEzCon201GrawAntRef(); void plotEzCon201HtimeUtcMjdDBetweenRaw(); void plotEzCon201ItimeUtcMjdDBetweenAntRaw(); void plotEzCon201JtimeUtcMjdDBetweenRefRaw();

// ------------------------------------------------------------------ createRef
static void createRefOneRef() {
    G.maskRawRef.resize(G.rawLen); G.maskRawAnt.resize(G.rawLen);
    for (i64 n = 0; n < G.rawLen; n++) { G.maskRawRef[n] = 400. < G.ezConOut.at(8, n); G.maskRawAnt[n] = !G.maskRawRef[n]; }
    G.ant = G.raw.keepCols(G.maskRawAnt); G.antLen = G.ant.N; G.antLenM1 = G.antLen - 1;
    if (!G.antLen) fatal("no antenna samples");
    VD oneRef(G.ant.F);
    i64 m = G.ezConRefMode;
    if (m <= 0) { i64 k = rmin(-m, rmin(G.rawLen - 1, G.antLen - 1)); memcpy(oneRef.d, G.ant.col(k), (usize)G.ant.F * 8); }
    else if (m == 1) oneRef.fill(1.0);
    else if (m == 2) { VD r = G.raw.meanAxis1(); for (i64 f = 0; f < oneRef.n && f < r.n; f++) oneRef[f] = r[f]; }
    else if (m == 5) { VD a = G.ant.meanAxis0(); memcpy(oneRef.d, G.ant.col(argminV(a)), (usize)G.ant.F * 8); }
    else if (m == 40) oneRef = G.ant.meanAxis1();
    else if (m == 41) oneRef = G.ant.maxAxis1();
    else {   // 7, 31, 44, 45 use antB
        VD bas = baselineOf(G.ant, G.ezConAntBaselineFreqBinsFracL); if (!allNonZero(bas)) for (i64 i = 0; i < bas.n; i++) bas[i] += 1e-30;
        Mat aB = G.ant; for (i64 n = 0; n < aB.N; n++) for (i64 f = 0; f < aB.F; f++) aB.at(f, n) /= bas[n];
        if (m == 7) { VD a = aB.meanAxis0(); memcpy(oneRef.d, G.ant.col(argminV(a)), (usize)G.ant.F * 8); }  // ezCon used an undefined index here; antBAvg minimum intended
        else if (m == 31) {
            // ezCon indexes antB with the raw-sample index of the closest RaH (as the Python does)
            i64 best = 0; double bd = 1e300; for (i64 n = 0; n < G.rawLen; n++) { double d = fabs(G.ezConOut.at(1, n) - G.ezConRefMode31); if (d < bd) { bd = d; best = n; } }
            if (best >= aB.N) best = aB.N - 1;
            memcpy(oneRef.d, aB.col(best), (usize)G.ant.F * 8);
        } else if (m == 44) oneRef = aB.meanAxis1();
        else oneRef = aB.maxAxis1();
    }
    G.ref.init(G.ant.F, G.antLen); for (i64 n = 0; n < G.antLen; n++) memcpy(G.ref.col(n), oneRef.d, (usize)G.ant.F * 8);
    plotEzCon201GrawAntRef(); plotEzCon201HtimeUtcMjdDBetweenRaw(); plotEzCon201ItimeUtcMjdDBetweenAntRaw();
    keepEzConOutRows(G.maskRawAnt);
}
static void createRef10() {
    G.maskRawRef.resize(G.rawLen); G.maskRawAnt.resize(G.rawLen); G.antLen = 0;
    for (i64 n = 0; n < G.rawLen; n++) { G.maskRawRef[n] = 400. < G.ezConOut.at(8, n); G.maskRawAnt[n] = !G.maskRawRef[n]; G.antLen += G.maskRawAnt[n]; }
    G.antLenM1 = G.antLen - 1;
    if (!G.antLen) fatal("no antenna samples (every sample is marked as REF)");
    plotEzCon201GrawAntRef(); plotEzCon201HtimeUtcMjdDBetweenRaw(); plotEzCon201ItimeUtcMjdDBetweenAntRaw(); plotEzCon201JtimeUtcMjdDBetweenRefRaw();
    i64 F = G.raw.F; G.ant.init(F, G.antLen); G.ref.init(F, G.antLen);
    const double* refLast = G.raw.col(0); i64 refIndexFirst = -1; const double* refFirst = refLast;
    i64 j = 0;
    for (i64 n = 0; n < G.rawLen; n++) {
        if (G.maskRawAnt[n]) { memcpy(G.ant.col(j), G.raw.col(n), (usize)F * 8); memcpy(G.ref.col(j), refLast, (usize)F * 8); j++; }
        else { refLast = G.raw.col(n); if (refIndexFirst < 0) { refIndexFirst = n; refFirst = refLast; } }
    }
    j = 0;
    for (i64 n = 0; n < refIndexFirst; n++) if (G.maskRawAnt[n]) { memcpy(G.ref.col(j), refFirst, (usize)F * 8); j++; }
    keepEzConOutRows(G.maskRawAnt);
}
static void createRef30() {
    double bw2 = G.ezConRefMode30L[2] / 2.;
    G.freqAntMin = G.ezConRefMode30L[0] - bw2; G.freqAntMax = G.ezConRefMode30L[0] + bw2;
    double fRefMin = G.ezConRefMode30L[1] - bw2, fRefMax = G.ezConRefMode30L[1] + bw2;
    double fileBw = G.fileFreqMax - G.fileFreqMin;
    if (G.freqAntMin < G.fileFreqMin || fRefMin < G.fileFreqMin || G.fileFreqMax < G.freqAntMax || G.fileFreqMax < fRefMax)
        fatal("ezConRefMode30L frequencies must be inside the data file frequencies");
    double step = fileBw / (double)(G.fileFreqBinQty - 1); double Q = (double)G.fileFreqBinQty;
    i64 aMin = (i64)rmax(0.0, Q * (G.freqAntMin - G.fileFreqMin) / fileBw), aMax = (i64)rmin(Q, Q * (G.freqAntMax - G.fileFreqMin) / fileBw);
    i64 rMin = (i64)rmax(0.0, Q * (fRefMin - G.fileFreqMin) / fileBw), rMax = (i64)rmin(Q, Q * (fRefMax - G.fileFreqMin) / fileBw);
    G.freqBinQty = rmin(aMax - aMin, rMax - rMin); aMax = aMin + G.freqBinQty; rMax = rMin + G.freqBinQty;
    G.ant = G.raw.rows(aMin, aMax); G.ref = G.raw.rows(rMin, rMax);
    G.byFreqBinX.resize(G.freqBinQty); for (i64 i = 0; i < G.freqBinQty; i++) G.byFreqBinX[i] = (double)i * step - G.ezConRefMode30L[2] / 2.;
    G.maskRawAnt.resize(G.rawLen, 1); G.maskRawRef.resize(G.rawLen, 1); G.maskRawAnt.fill(1); G.maskRawRef.fill(1);
    G.antLen = G.rawLen; G.antLenM1 = G.antLen - 1;
    plotEzCon201ItimeUtcMjdDBetweenAntRaw(); plotEzCon201JtimeUtcMjdDBetweenRefRaw();
}
static void createRef() {
    outln("\n   createRef ===============");
    G.freqAntMin = G.fileFreqMin; G.freqAntMax = G.fileFreqMax;
    G.rawIndex.resize(G.rawLen); for (i64 n = 0; n < G.rawLen; n++) G.rawIndex[n] = n + (G.ezConRawSamplesUseL.n ? G.ezConRawSamplesUseL[0] : 0);
    i64 m = G.ezConRefMode;
    if (m <= 2 || m == 5 || m == 7 || m == 31 || m == 40 || m == 41 || m == 44 || m == 45) createRefOneRef();
    else if (m == 10) createRef10();
    else if (m == 30) createRef30();
    else fatal(fmt("ezConRefMode = %lld is not supported", m));
    prt("   antLen = %s\n", commas(G.antLen).c());
}

// ------------------------------------------------------------------ ant and ref sample thinning
static void thinAntRef(const Vec<char>& keep) {
    keepEzConOutRows(keep); G.ant = G.ant.keepCols(keep); G.ref = G.ref.keepCols(keep);
    G.antLen = G.ant.N; G.antLenM1 = G.antLen - 1; G.ant1dTicksValid = false;
    if (!G.antLen) fatal("all antenna samples have been removed");
}
static void ezConAntMaxPluckValLDo() {
    outln("\n   ezConAntMaxPluckValLDo ===============");
    VD mx = G.ant.maxAxis0(); Vec<char> keep(G.antLen, 1);
    for (i64 n = 0; n < G.antLen; n++) if (mx[n] <= G.ezConAntMaxPluckValL[0] || G.ezConAntMaxPluckValL[1] <= mx[n]) keep[n] = 0;
    thinAntRef(keep);
}
static void pluckQty(Vec<char>& keep, const VD& v, i64 lo, i64 hi) { VI idx = argsort(v); for (i64 i = 0; i < lo && i < idx.n; i++) keep[idx[i]] = 0; for (i64 i = 0; i < hi && i < idx.n; i++) keep[idx[idx.n - 1 - i]] = 0; }
static void ezConAntAvgPluckQtyLDo() { outln("\n   ezConAntAvgPluckQtyLDo ==============="); Vec<char> keep(G.antLen, 1); pluckQty(keep, G.ant.meanAxis0(), G.ezConAntAvgPluckQtyL[0], G.ezConAntAvgPluckQtyL[1]); thinAntRef(keep); }
static void ezConAntAvgPluckFracLDo() {
    outln("\n   ezConAntAvgPluckFracLDo ==============="); Vec<char> keep(G.antLen, 1);
    pluckQty(keep, G.ant.meanAxis0(), (i64)((double)G.antLenM1 * G.ezConAntAvgPluckFracL[0]), (i64)((double)G.antLenM1 * G.ezConAntAvgPluckFracL[1])); thinAntRef(keep);
}
static void ezConAntSamplesUseLDo() {
    outln("\n   ezConAntSamplesUseLDo ===============");
    const VI& U = G.ezConAntSamplesUseL; i64 st = U[0], sp = U[1], idx = 2; Vec<char> keep(G.antLen, 0);
    for (i64 n = 0; n < rmin(U.back() + 1, G.antLen); n++) {
        if (sp < n && idx + 1 < U.n) { st = U[idx]; sp = U[idx + 1]; idx += 2; }
        if (st <= n && n <= sp) keep[n] = 1;
    }
    thinAntRef(keep);
}
static void ezConAntPluckLDo() {
    outln("\n   ezConAntPluckLDo ==============="); Vec<char> keep(G.antLen, 1);
    for (i64 i = 0; i < G.ezConAntPluckL.n; i++) { i64 k = G.ezConAntPluckL[i]; if (k < 0 || k >= G.antLen) prt(" ========== Warning: ezConAntPluck %lld ignored, antLen = %lld\n", k, G.antLen); else keep[k] = 0; }
    thinAntRef(keep);
}
static void ezConAntFreqBinSmoothDo() {
    if (!(G.ezConAntFreqBinSmooth < 98.)) return;
    outln("\n   ezConAntFreqBinSmoothDo ===============");
    Mat& a = G.ant; Mat z = a; double s = G.ezConAntFreqBinSmooth; i64 F = a.F;
    if (F < 5) return;
    for (i64 n = 0; n < a.N; n++) for (i64 f = 2; f < rmin(G.fileFreqBinQty, F) - 2; f++) {
        double fm = s * (z.at(f - 2, n) + z.at(f - 1, n) + z.at(f + 1, n) + z.at(f + 2, n)) / 4.;
        if (fm < z.at(f, n)) a.at(f, n) = rmin(z.at(f - 1, n), a.at(f - 1, n));
    }
    for (i64 n = 0; n < a.N; n++) { double fm = s * (z.at(1, n) + z.at(2, n)) / 2.; if (fm < z.at(0, n)) a.at(0, n) = rmin(z.at(1, n), a.at(1, n)); }
    for (i64 n = 0; n < a.N; n++) { double fm = s * (z.at(0, n) + z.at(2, n) + z.at(3, n) / 3.); if (fm < z.at(1, n)) a.at(1, n) = rmin(z.at(0, n), a.at(0, n)); }
    for (i64 n = 0; n < a.N; n++) { double fm = s * (z.at(F - 4, n) + z.at(F - 3, n) + z.at(F - 1, n) / 3.); if (fm < z.at(F - 2, n)) a.at(F - 2, n) = rmin(z.at(F - 3, n), a.at(F - 3, n)); }
    for (i64 n = 0; n < a.N; n++) { double fm = s * (z.at(F - 3, n) + z.at(F - 2, n) / 2.); if (fm < z.at(F - 1, n)) a.at(F - 1, n) = rmin(z.at(F - 2, n), a.at(F - 2, n)); }
}
// ref plucks replace plucked ref spectra with the previous kept one
static void refPluckFill(const Vec<char>& keep) {
    if (!keep[0]) { i64 k = 0; while (k < keep.n && !keep[k]) k++; if (k < keep.n) memcpy(G.ref.col(0), G.ref.col(k), (usize)G.ref.F * 8); }
    for (i64 i = 1; i < keep.n; i++) if (!keep[i]) memcpy(G.ref.col(i), G.ref.col(i - 1), (usize)G.ref.F * 8);
}
static void ezConRefAvgPluckQtyLDo() { outln("\n   ezConRefAvgPluckQtyLDo ==============="); Vec<char> keep(G.antLen, 1); pluckQty(keep, G.ref.meanAxis0(), G.ezConRefAvgPluckQtyL[0], G.ezConRefAvgPluckQtyL[1]); refPluckFill(keep); }
static void ezConRefAvgPluckFracLDo() {
    outln("\n   ezConRefAvgPluckFracLDo ==============="); Vec<char> keep(G.antLen, 1); i64 m1 = G.ref.N - 1;
    pluckQty(keep, G.ref.meanAxis0(), (i64)((double)m1 * G.ezConRefAvgPluckFracL[0]), (i64)((double)m1 * G.ezConRefAvgPluckFracL[1])); refPluckFill(keep);
}

// ------------------------------------------------------------------ antXT, antXTV, antXTVT
static void createAntXT() {
    Mat& X = G.antX; i64 F = G.freqBinQty;
    i64 b0 = (i64)(G.ezConAntXTFreqBinsFracL[0] * (double)(F - 1)), b1 = (i64)(G.ezConAntXTFreqBinsFracL[1] * (double)(F - 1)), b1p1 = b1 + 1;
    double usedMin = __builtin_inf(); for (i64 n = 0; n < X.N; n++) for (i64 f = b0; f < b1p1 && f < X.F; f++) usedMin = rmin(usedMin, X.at(f, n));
    if (usedMin < 1.) for (i64 i = 0; i < X.d.n; i++) X.d[i] -= usedMin;
    i64 qty = b1p1 - b0; VD avg = X.meanAxis1();
    double slope = (avg[b1] - avg[b0]) / (double)qty; VD div(qty); bool zero = false;
    for (i64 i = 0; i < qty; i++) { div[i] = (double)i * slope + avg[b0]; if (div[i] == 0) zero = true; }
    if (zero) for (i64 i = 0; i < qty; i++) div[i] += 1e-30;
    G.antXT.init(X.F, X.N, 1.0);
    for (i64 n = 0; n < X.N; n++) { double* o = G.antXT.col(n); const double* x = X.col(n); for (i64 i = 0; i < qty; i++) o[b0 + i] = x[b0 + i] / div[i]; }
    G.antX.release();
}
static void createAntXTV() {
    outln("\n   createAntXTV ===============");
    i64 F = G.antXT.F; G.antXTV.init(F, G.antLen);
    i64 half = (i64)((double)G.freqBinQty / 2.); double fcdc = G.freqCenter / (299792458. / 1000.);
    for (i64 n = 0; n < G.antLen; n++) {
        double fv = -G.ezConOut.at(5, n) * fcdc; const double* s = G.antXT.col(n); double* d = G.antXTV.col(n);
        i64 k = fv >= 0. ? (i64)((fv / G.freqStep) + 0.5) : (i64)((fv / G.freqStep) - 0.5);
        if (k == 0) { memcpy(d, s, (usize)F * 8); continue; }
        if (k > 0) { for (i64 f = 0; f < F; f++) d[f] = (f + k < F) ? s[f + k] : 1.0; if (k > half) prt(" ========== Warning: VLSR shift %lld bins is larger than half the spectrum\n", k); }
        else { i64 m = -k; for (i64 f = 0; f < F; f++) d[f] = (f - m >= 0) ? s[f - m] : 1.0; if (m > half) prt(" ========== Warning: VLSR shift %lld bins is larger than half the spectrum\n", m); }
    }
}
static void createAntXTVT() {
    outln("\n   createAntXTVT ===============");
    Mat& V = G.antXTV; i64 F = G.freqBinQty;
    i64 b0 = (i64)(G.ezConAntXTVTFreqBinsFracL[0] * (double)(F - 1)), b1 = (i64)(G.ezConAntXTVTFreqBinsFracL[1] * (double)(F - 1)), b1p1 = b1 + 1;
    i64 qty = b1p1 - b0; VD avg = V.meanAxis1();
    double slope = (avg[b1] - avg[b0]) / (double)qty; VD div(qty); bool zero = false;
    for (i64 i = 0; i < qty; i++) { div[i] = (double)i * slope + avg[b0]; if (div[i] == 0) zero = true; }
    if (zero) for (i64 i = 0; i < qty; i++) div[i] += 1e-30;
    G.antXTVT.init(V.F, V.N, 1.0);
    for (i64 n = 0; n < V.N; n++) { double* o = G.antXTVT.col(n); const double* x = V.col(n); for (i64 i = 0; i < qty; i++) o[b0 + i] = x[b0 + i] / div[i]; }
}
static void thinXTVT(const Vec<char>& keep) {
    keepEzConOutRows(keep); G.antXTV = G.antXTV.keepCols(keep); G.antXTVT = G.antXTVT.keepCols(keep);
    G.antLen = G.antXTVT.N; G.antLenM1 = G.antLen - 1; G.ant1dTicksValid = false;
    if (!G.antLen) fatal("all antenna samples have been removed by the AntXTVT pluck options");
}
static void ezConAntXTVTMaxPluckDo() {
    outln("\n   ezConAntXTVTMaxPluckDo ===============");
    VD mx = G.antXTVT.maxAxis0(); Vec<char> keep(G.antLen, 1);
    if (G.ezConAntXTVTMaxPluckQtyL.n) pluckQty(keep, mx, G.ezConAntXTVTMaxPluckQtyL[0], G.ezConAntXTVTMaxPluckQtyL[1]);
    if (G.ezConAntXTVTMaxPluckValL.n) for (i64 n = 0; n < G.antLen; n++) if (mx[n] <= G.ezConAntXTVTMaxPluckValL[0] || G.ezConAntXTVTMaxPluckValL[1] <= mx[n]) keep[n] = 0;
    thinXTVT(keep);
}
static void ezConAntXTVTAvgPluckDo() {
    outln("\n   ezConAntXTVTAvgPluckDo ===============");
    VD av = G.antXTVT.meanAxis0(); Vec<char> keep(G.antLen, 1);
    if (G.ezConAntXTVTAvgPluckQtyL.n) pluckQty(keep, av, G.ezConAntXTVTAvgPluckQtyL[0], G.ezConAntXTVTAvgPluckQtyL[1]);
    if (G.ezConAntXTVTAvgPluckValL.n) for (i64 n = 0; n < G.antLen; n++) if (av[n] <= G.ezConAntXTVTAvgPluckValL[0] || G.ezConAntXTVTAvgPluckValL[1] <= av[n]) keep[n] = 0;
    thinXTVT(keep);
}
static void ezConAntXTVTPluckDo() {
    outln("\n   ezConAntXTVTPluckDo ==============="); Vec<char> keep(G.antLen, 1);
    for (i64 i = 0; i < G.ezConAntXTVTPluckL.n; i++) { i64 k = G.ezConAntXTVTPluckL[i]; if (k < 0 || k >= G.antLen) prt(" ========== Warning: ezConAntXTVTPluck %lld ignored, antLen = %lld\n", k, G.antLen); else keep[k] = 0; }
    thinXTVT(keep);
}
static void ezConAntXTVTClipDo() { for (i64 i = 0; i < G.antXTVT.d.n; i++) { double& v = G.antXTVT.d[i]; if (v < G.ezConAntXTVTClipL[0]) v = G.ezConAntXTVTClipL[0]; if (v > G.ezConAntXTVTClipL[1]) v = G.ezConAntXTVTClipL[1]; } }
// OpenCV-compatible 5x5 blur / GaussianBlur (sigma 0 -> [1 4 6 4 1]/16), border BORDER_REFLECT_101
static void filter5(Mat& m, const double* k) {
    i64 R = m.F, C = m.N; if (R < 1 || C < 1) return;
    auto refl = [](i64 i, i64 n) -> i64 { if (n == 1) return 0; while (i < 0 || i >= n) { if (i < 0) i = -i; if (i >= n) i = 2 * n - 2 - i; } return i; };
    Mat t = m;
    for (i64 c = 0; c < C; c++) for (i64 r = 0; r < R; r++) { double s = 0; for (int j = -2; j <= 2; j++) s += k[j + 2] * m.at(refl(r + j, R), c); t.at(r, c) = s; }
    for (i64 c = 0; c < C; c++) for (i64 r = 0; r < R; r++) { double s = 0; for (int j = -2; j <= 2; j++) s += k[j + 2] * t.at(r, refl(c + j, C)); m.at(r, c) = s; }
}
static void ezConAntXTVTSmoothDo() {
    static const double box[5] = {0.2, 0.2, 0.2, 0.2, 0.2}, gau[5] = {0.0625, 0.25, 0.375, 0.25, 0.0625};
    i64 s = G.ezConAntXTVTSmooth; int reps = 0; const double* k = box;
    if (s == 1) reps = 1; else if (s == 2) { reps = 1; k = gau; } else if (s == 11) reps = 2; else if (s == 22) { reps = 2; k = gau; } else if (s == 111) reps = 3; else if (s == 222) { reps = 3; k = gau; }
    prt("\n   ezConAntXTVTSmoothDo %lld ===============\n", s);
    for (int i = 0; i < reps; i++) filter5(G.antXTVT, k);
}
static void ezConAntXTVTFreqBinsClipDo() {
    outln("\n   ezConAntXTVTFreqBinsClipDo ===============");
    i64 c0 = G.ezConAntXTVTFreqBinsClipL[0], c1 = G.ezConAntXTVTFreqBinsClipL[1];
    if (c0 < 0) fatal("ezConAntXTVTFreqBinsClipL[0] < 0");
    if (G.freqBinQty <= c1) fatal("freqBinQty < ezConAntXTVTFreqBinsClipL[1]");
    G.antXTVT = G.antXTVT.rows(c0, c1);
    double fMinNew = (double)c0 * G.freqStep + G.freqAntMin; G.freqAntMax = (double)c1 * G.freqStep + G.freqAntMin; G.freqAntMin = fMinNew;
    G.freqCenter = (G.freqAntMin + G.freqAntMax) / 2.; G.dopplerSpanD2 = (G.freqAntMax - G.freqAntMin) / 2.; G.freqBinQty = c1 - c0;
    G.ezConAntXTVTFreqBinsClipUpdate = 1;
    rawPlotPrep();
}

// ------------------------------------------------------------------ file writers
static void writeFileEzb() {
    outln("\n   writeFileEzb ===============");
    OutFile o; if (!o.open(G.fileWriteNameEzb.c())) fatal(Str("Can not open ") + G.fileWriteNameEzb);
    o.w(Str("\n# from ") + PROGRAM_REVISION + "\n");
    o.w(Str("# ") + G.commandString + "\n\n");
    o.w(Str("lat ") + pyFloat(G.ezRAObsLat) + " long " + pyFloat(G.ezRAObsLon) + " amsl " + pyFloat(G.ezRAObsAmsl) + " name " + G.ezRAObsName + "\n");
    o.w(Str("freqMin ") + pyFloat(G.fileFreqMin) + " freqMax " + pyFloat(G.fileFreqMax) + fmt(" freqBinQty %lld\n", G.fileFreqBinQty));
    o.w(Str("ezbMenu: TimeUtcMjd  RaH  DecDeg  GLatDeg  GLonDeg  VLSR  Count  AzimuthDeg  ElevationDeg  AntXTVTCmDop    AntAvg  AntMax    RefAvg  RefMax    AntBAvg  AntBMax    AntRBAvg  AntRBMax    ")
        + G.antXNameL[1] + "TVTAvg  " + G.antXNameL[1] + "TVTMax\n");
    o.w("#        0           1    2       3        4        5     6      7           8             9               10      11        12      13        14       15         16        17          18           19\n");
    for (i64 n = 0; n < G.antLen; n++) {
        const double* c = G.ezConOut.col(n);
        o.w(fmt("%0.5f %0.3f %0.3f %0.3f %0.3f %0.3e %d %0.1f %0.1f %0.5e %0.5e %0.5e %0.5e %0.5e %0.5e %0.5e %0.5e %0.5e %0.5e %0.5e\n",
            c[0], c[1], c[2], c[3], c[4], c[5], (int)c[6], c[7], c[8], c[9], c[10], c[11], c[12], c[13], c[14], c[15], c[16], c[17], c[18], c[19]));
    }
    o.w("\n"); o.close();
}
static Str studyTime(i64 column, const Str& name) {
    Str O = Str("\n  ") + G.fileNameLast + "  ================================== ";
    for (int k = 0; k < 5; k++) O += fmt("%lld", column - 10);
    O += Str(" Time study of ") + name + "\n";
    VD d(G.antLen); for (i64 n = 0; n < G.antLen; n++) d[n] = G.ezConOut.at(column, n);
    double mx = vmax(d), mn = vmin(d);
    O += Str("                         ") + name + "Max = " + pyFloat(mx) + "\n";
    O += Str("                         ") + name + "Avg = " + pyFloat(vmean(d)) + "\n";
    O += Str("                         ") + name + "Min = " + pyFloat(mn) + "\n";
    double sp = (mx - mn) / 100.; if (sp == 0) sp = 1e-30;
    const char* pa = (column == 18 || column == 19) ? "ezConAntXTVTPluck" : "ezConAntPluck";
    auto tim = [](i64 i) { return i < G.dataTimeUtc.n ? G.dataTimeUtc[i].iso().sub(11, 16) : Str("     "); };
    VI as = argsort(d); i64 L = rmin<i64>(20, d.n);
    O += Str("\n Sample numbers of 20 highest-values of ") + name + ":\n";
    i64 lastHigh = 0;
    for (i64 i = 0; i < L; i++) {
        i64 k = as[as.n - 1 - i]; lastHigh = k; double v = d[k], pc = (v - mn) / sp;
        O += fmt(" i = %lld      sample %lld   ", i, k) + tim(k) + "   " + name + " = " + pyFloat(v) + "   " + pyFloat(pc) + " %";
        O += pc < 95 ? "  <=========== < 95%\n" : "\n"; if (i == 4 || i == 9 || i == 14) O += "\n";
    }
    O += fmt("                 Maybe try arguments like    -%s %lld\n", pa, as[as.n - 1]);
    for (i64 i = 1; i < L; i++) O += fmt("                                             -%s %lld\n", pa, as[as.n - 1 - i]);
    O += Str("\n Sample numbers of 20 lowest-values of ") + name + ":\n";
    for (i64 i = 0; i < L; i++) {
        i64 k = as[i]; double v = d[k], pc = (v - mn) / sp;
        O += fmt(" i = %lld      sample %lld   ", i, k) + tim(lastHigh) + "   " + name + " = " + pyFloat(v) + "   " + pyFloat(pc) + " %";   // ezCon prints the time of the last high sample here
        O += 5 < pc ? "  <=========== > 5%\n" : "\n"; if (i == 4 || i == 9 || i == 14) O += "\n";
    }
    O += fmt("                 Maybe try arguments like    -%s %lld\n", pa, as[0]);
    O += Str("\n Sample numbers of 20 largest change values of ") + name + ":\n";
    VD dd(rmax<i64>(0, d.n - 1)); for (i64 i = 0; i + 1 < d.n; i++) dd[i] = fabs(d[i + 1] - d[i]);
    VI ad = argsort(dd); i64 L2 = rmin<i64>(20, dd.n);
    for (i64 i = 0; i < L2; i++) {
        i64 k = ad[ad.n - 1 - i]; double dv = d[k + 1] - d[k];
        O += fmt(" i = %lld      sample %lld   ", i, k + 1) + tim(k + 1) + "   " + name + "Delta = " + pyFloat(dv) + "   " + pyFloat(dv / sp) + " %\n";
        if (i == 4 || i == 9 || i == 14) O += "\n";
    }
    if (L2) O += fmt("                 Maybe try arguments like    -%s %lld\n", pa, ad[ad.n - 1] + 1);
    return O;
}
static Str studyText() {
    Str s;
    const char* hdr = "\n\n\n============================================================================ ";
    s += Str(hdr) + "ant\n\n\n" + studyTime(10, "AntAvg") + studyTime(11, "AntMax");
    s += Str(hdr) + "ref\n\n\n" + studyTime(12, "RefAvg") + studyTime(13, "RefMax");
    s += Str(hdr) + "antB\n\n\n" + studyTime(14, "AntBAvg") + studyTime(15, "AntBMax");
    s += Str(hdr) + "antRB\n\n\n" + studyTime(16, "AntRBAvg") + studyTime(17, "AntRBMax");
    s += Str(hdr) + "antXTVT\n\n\n" + studyTime(18, G.antXNameL[1] + "TVTAvg") + studyTime(19, G.antXNameL[1] + "TVTMax");
    s += "\n\n\n============================================================================\n";
    return s;
}
// convert int matrix of (181 x 361) for npz
static void velGLonNormalize(Mat& vel, const VI& cnt, i64 c0, i64 c1) {
    if (!G.ezConGalNormalize) return;
    Mat avg; avg.init(vel.F, vel.N, 0.0);
    for (i64 g = c0; g < c1; g++) if (1 < cnt[g]) for (i64 f = 0; f < vel.F; f++) avg.at(f, g) = vel.at(f, g) / (double)cnt[g];
    double div;
    if (G.ezConGalNormalize == 1) div = vmean(avg.d); else if (G.ezConGalNormalize == 2) div = vmax(avg.d); else return;
    for (i64 i = 0; i < vel.d.n; i++) vel.d[i] /= div;
}
// numpy array (rows = freq bins, cols = gLon) row-major from our column storage
static VD rowMajor(const Mat& m) { VD r(m.F * m.N); for (i64 f = 0; f < m.F; f++) for (i64 n = 0; n < m.N; n++) r[f * m.N + n] = m.at(f, n); return r; }
static void writeGalNpz(const Str& name, const Mat& vel, const VI& cnt, const Vec<i64>& galDec, double center, double nearV, bool glon) {
    Vec<NpyEntry> e;
    e.push(npyStr("fileObsName", G.ezRAObsName)); e.push(npyF8Scalar("fileFreqMin", G.freqAntMin)); e.push(npyF8Scalar("fileFreqMax", G.freqAntMax));
    e.push(npyI8Scalar("fileFreqBinQty", G.freqBinQty));
    VD rm = rowMajor(vel);
    if (!glon) {
        e.push(npyF8Array2("velGLonP180", rm.d, vel.F, vel.N)); e.push(npyI8Array1("velGLonP180Count", cnt.d, cnt.n));
        e.push(npyI8Array2("galDecP90GLonP180Count", galDec.d, 181, 361));
        e.push(npyStr("antXTVTName", G.antXNameL[1] + "TVT"));
        e.push(npyF8Scalar("ezConGalCrossingGLatCenter", center)); e.push(npyF8Scalar("ezConGalCrossingGLatNear", nearV));
    } else {
        e.push(npyF8Array2("velGLatP90", rm.d, vel.F, vel.N)); e.push(npyI8Array1("velGLatP90Count", cnt.d, cnt.n));
        e.push(npyStr("antXTVTName", G.antXNameL[1] + "TVT"));
        e.push(npyF8Scalar("ezConGalCrossingGLonCenter", center)); e.push(npyF8Scalar("ezConGalCrossingGLonNear", nearV));
    }
    if (!writeNpz(name.c(), e)) fatal(Str("Can not write ") + name);
    outln(Str("   wrote ") + name);
}
static Str fileBase() { Str b = baseName(G.fileNameLast); return b.sub(0, b.len() - 4); }
static void writeFileGalRaDecNear() {
    if (!G.ezConGalRaDecNearNearL.n) return;
    outln("\n   writeFileGalRaDecNear ===============");
    const VD& R = G.ezConGalRaDecNearNearL;
    Mat vel; vel.init(G.fileFreqBinQty, 361, 0.0); VI cnt(361, 0); Vec<i64> gd(181 * 361, 0);
    for (i64 n = 0; n < G.antLen; n++) {
        double ra = G.ezConOut.at(1, n), de = G.ezConOut.at(2, n);
        if (R[0] - R[2] <= ra && ra <= R[0] + R[2] && R[1] - R[3] <= de && de <= R[1] + R[3]) {
            const double* s = G.antXTVT.col(n); i64 F = G.antXTVT.F;
            for (i64 f = 0; f < vel.F && f < F; f++) vel.at(f, 0) += s[F - 1 - f];
            cnt[0]++;
        }
    }
    i64 sum = 0; for (i64 i = 0; i < 361; i++) sum += cnt[i];
    prt(" velGLonP180CountSum = %lld\n", sum);
    if (sum) {
        velGLonNormalize(vel, cnt, 180, 361);
        Str name = fileBase() + fmt("_%02.1f_%02.1f_%02.1f_%02.1fRGal.npz", R[0], R[1], R[2], R[3]);
        writeGalNpz(name, vel, cnt, gd, 999., 0., false);
    }
}
static void writeFileGal() {
    if (G.ezConGalCrossingGLatNear == 0.) return;
    outln("\n   writeFileGal ===============");
    for (i64 ci = 0; ci < G.ezConGalCrossingGLatCenterL.n; ci++) {
        double c = G.ezConGalCrossingGLatCenterL[ci];
        Mat vel; vel.init(G.freqBinQty, 361, 0.0); VI cnt(361, 0); Vec<i64> gd(181 * 361, 0);
        i64 F = G.antXTVT.F;
        for (i64 n = 0; n < G.antLen; n++) {
            if (fabs(G.ezConOut.at(3, n) - c) <= G.ezConGalCrossingGLatNear) {
                i64 g = (i64)G.ezConOut.at(4, n) + 180; if (g < 0 || g > 360) continue;
                const double* s = G.antXTVT.col(n);
                for (i64 f = 0; f < vel.F && f < F; f++) vel.at(f, g) += s[F - 1 - f];
                cnt[g]++;
                i64 dk = (i64)(G.ezConOut.at(2, n) + 90); if (dk >= 0 && dk <= 180) gd[dk * 361 + g]++;
            }
        }
        outln(Str(" ezConGalCrossingGLatCenter = ") + fmt("%04.1f", c));
        i64 sum = 0; for (i64 i = 0; i < 361; i++) sum += cnt[i];
        prt(" velGLonP180CountSum = %lld\n", sum);
        if (sum) {
            velGLonNormalize(vel, cnt, 180, 361);
            Str name = fileBase() + (c < 0 ? fmt("n%04.1fGal.npz", -c) : fmt("p%04.1fGal.npz", c));
            writeGalNpz(name, vel, cnt, gd, c, G.ezConGalCrossingGLatNear, false);
            for (i64 g = 0; g < 361; g++) if (cnt[g]) for (i64 f = 0; f < vel.F; f++) vel.at(f, g) /= (double)cnt[g];
        }
        G.velGLonP180 = vel; G.velGLonP180Count = cnt; G.velGLonP180CountSum = sum; G.galDecP90GLonP180Count = gd;
    }
}
static void writeFileGLon() {
    if (!G.ezConGalCrossingGLonCenterL.n || G.ezConGalCrossingGLonNear == 0.) return;
    outln("\n   writeFileGLon ===============");
    Mat vel; vel.init(G.freqBinQty, 181, 0.0); VI cnt(181, 0); Vec<i64> none;
    for (i64 ci = 0; ci < G.ezConGalCrossingGLonCenterL.n; ci++) {
        double c = G.ezConGalCrossingGLonCenterL[ci]; i64 F = G.antXTVT.F;
        for (i64 n = 0; n < G.antLen; n++) {
            if (fabs(G.ezConOut.at(4, n) - c) <= G.ezConGalCrossingGLonNear) {
                i64 g = (i64)G.ezConOut.at(3, n) + 90; if (g < 0 || g > 180) continue;
                const double* s = G.antXTVT.col(n);
                for (i64 f = 0; f < vel.F && f < F; f++) vel.at(f, g) += s[F - 1 - f];
                cnt[g]++;
            }
        }
        outln(Str(" ezConGalCrossingGLonCenter = ") + pyFloat(c));
        i64 sum = 0; for (i64 i = 0; i < 181; i++) sum += cnt[i];
        prt(" velGLatP90CountSum = %lld\n", sum);
        if (sum) {
            velGLonNormalize(vel, cnt, 0, 180);
            Str name = fileBase() + (c < 0 ? fmt("n%05.1fGLon.npz", -c) : fmt("p%05.1fGLon.npz", c));
            writeGalNpz(name, vel, cnt, none, c, G.ezConGalCrossingGLonNear, true);
        }
    }
}
