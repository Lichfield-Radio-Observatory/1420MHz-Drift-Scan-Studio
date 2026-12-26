// ezc_state.h - global state and argument handling for ezCon260906aCpp241226V1.4 (port of ezCon260906a.py)
#pragma once
#include "rt.h"
#include "astro.h"
#include "help_text.h"
#include "plot.h"

static const char* PROGRAM_NAME = "ezCon260906a.py";            // ezCon revision this port follows
static const char* PROGRAM_REVISION = "ezCon260906aCpp241226V1.4 (C++ port of ezCon260906a.py)";

// 2-D signal array: F frequency bins by N samples, stored sample by sample (column-major like raw.T)
struct Mat {
    i64 F = 0, N = 0; VD d;
    void init(i64 f, i64 n, double v = 0) { F = f; N = n; d.resize(f * n); d.fill(v); }
    inline double& at(i64 f, i64 n) { return d.d[n * F + f]; }
    inline double at(i64 f, i64 n) const { return d.d[n * F + f]; }
    inline double* col(i64 n) { return d.d + n * F; }
    inline const double* col(i64 n) const { return d.d + n * F; }
    bool empty() const { return N == 0 || F == 0; }
    void release() { d.release(); F = N = 0; }
    Mat keepCols(const Vec<char>& keep) const {
        i64 k = 0; for (i64 n = 0; n < N; n++) k += keep[n] ? 1 : 0;
        Mat r; r.init(F, k); i64 j = 0;
        for (i64 n = 0; n < N; n++) if (keep[n]) { memcpy(r.col(j), col(n), (usize)F * 8); j++; }
        return r;
    }
    Mat rows(i64 f0, i64 f1) const {   // [f0, f1)
        Mat r; r.init(f1 - f0, N); for (i64 n = 0; n < N; n++) memcpy(r.col(n), col(n) + f0, (usize)(f1 - f0) * 8); return r;
    }
    // numpy semantics: data is (freq, sample) C-order there, so axis 0 is summed row by row (sequential) and axis 1 pairwise
    VD meanAxis0() const { VD r(N); for (i64 n = 0; n < N; n++) { const double* c = col(n); double s = 0; for (i64 f = 0; f < F; f++) s += c[f]; r[n] = s / (double)F; } return r; }   // per sample
    VD maxAxis0() const { VD r(N); for (i64 n = 0; n < N; n++) { const double* c = col(n); double m = c[0]; for (i64 f = 1; f < F; f++) { if (isNan(c[f])) { m = c[f]; break; } if (c[f] > m) m = c[f]; } r[n] = m; } return r; }
    VD meanAxis1() const { VD r(F, 0.0); for (i64 f = 0; f < F; f++) r[f] = N ? pairSum(d.d + f, N, F) / (double)N : RT_NAN; return r; }  // per freq bin
    VD maxAxis1() const { VD r(F, -__builtin_inf()); for (i64 n = 0; n < N; n++) { const double* c = col(n); for (i64 f = 0; f < F; f++) if (c[f] > r[f] || isNan(c[f])) r[f] = c[f]; } return r; }
    VI argmaxAxis0() const { VI r(N); for (i64 n = 0; n < N; n++) { const double* c = col(n); i64 b = 0; for (i64 f = 1; f < F; f++) if (c[f] > c[b]) b = f; r[n] = b; } return r; }
    double maxAll() const { double m = -__builtin_inf(); for (i64 i = 0; i < d.n; i++) if (d.d[i] > m) m = d.d[i]; return m; }
    double minAll() const { double m = __builtin_inf(); for (i64 i = 0; i < d.n; i++) if (d.d[i] < m) m = d.d[i]; return m; }
};

struct G_ {
    // ------------------------------------------------ arguments
    double ezRAObsLat = -999., ezRAObsLon = -999., ezRAObsAmsl = -999.; Str ezRAObsName;
    i64 ezConInputdB = 0, ezConUseRefSub = 0, ezConAntXInput = -1, ezConUseVlsr = 1, ezConRawDispIndex = 0;
    double ezConAddMHz = 0, ezConAzDeg = -999, ezConElDeg = -999, ezConAddAzDeg = 0, ezConAddElDeg = 0;
    VI ezConRawSamplesUseL; VD ezConRawFreqBinTrimL, ezConRawFreqTrimL; VI ezConRawFreqBinHideL, ezConAntFreqBinHideL, ezConRefFreqBinHideL;
    VD ezConAntMaxPluckValL; VI ezConAntSamplesUseL, ezConAntPluckL, ezConAntAvgPluckQtyL; VD ezConAntAvgPluckFracL;
    double ezConAntFreqBinSmooth = 999999.;
    VI ezConRefAvgPluckQtyL; VD ezConRefAvgPluckFracL;
    VD ezConAntBaselineFreqBinsFracL, ezConAntRABaselineFreqBinsFracL, ezConAntXTFreqBinsFracL, ezConAntXTVTFreqBinsFracL;
    VI ezConAntXTVTMaxPluckQtyL; VD ezConAntXTVTMaxPluckValL; VI ezConAntXTVTAvgPluckQtyL; VD ezConAntXTVTAvgPluckValL; VI ezConAntXTVTPluckL;
    VD ezConAntXTVTClipL; i64 ezConAntXTVTSmooth = 0; VI ezConAntXTVTFreqBinsClipL; i64 ezConAntXTVTFreqBinsClipUpdate = 0;
    i64 ezConAntXTVTIntegrate = 0, ezCon087Csv = 0; VD ezConAntXTVTLevelL; i64 ezConGalNormalize = 0;
    VI ezCon399SignalSampleByFreqBinL; VD ezConHeatVMinMaxL;
    i64 ezConDispGrid = 0, ezConDispFreqBin = 0, ezConAstroMath = 1, ezConRefMode = 10; VD ezConRefMode30L; double ezConRefMode31 = -1;
    VD ezConGalCrossingGLatCenterL; double ezConGalCrossingGLatNear = 5.; VD ezConGalCrossingGLonCenterL; double ezConGalCrossingGLonNear = 0.5;
    VD ezConGalRaDecNearNearL; double ezConVelGLonEdgeFrac = 0.5, ezConVelGLonEdgeLevel = 0.; VI ezConPlotRangeL; VI ezConPlotRequestedL;
    Str commandString, cmdDirectoryS;
    i64 ezConThreads = 0;          // C++ extra: number of PNG writer threads (0 = automatic)
    // ------------------------------------------------ data
    i64 rawLen = 0, rawLenM1 = 0, refQty = 0, antLen = 0, antLenM1 = 0;
    double ezRAObsLatFile = -999, ezRAObsLonFile = -999, ezRAObsAmslFile = -999; Str ezRAObsNameFile;
    double fileFreqMin = 0, fileFreqMax = 0; i64 fileFreqBinQty = 0;
    Mat raw, ant, ref, antB, antRA, antRB, antX, antXT, antXTV, antXTVT;
    VD azimuthDeg, elevationDeg; VI dataFileIdx; Vec<UtcTime> dataTimeUtc; VI rawIndex;
    Vec<char> maskRawAnt, maskRawRef;
    Str fileNameLast, studyOutString, fileWriteNameEzb, fileWriteNameStudy, titleS, OutFreqString;
    double freqStep = 0, freqCenterRaw = 0, dopplerSpanRawD2 = 0, freqCenter = 0, freqCenterRef = 0, dopplerSpanD2 = 0; i64 freqBinQty = 0;
    double freqAntMin = 0, freqAntMax = 0;
    Vec<Str> yTickHeatRawL, yTickHeatL; VD byFreqBinRawX, byFreqBinX;
    Mat ezConOut;            // F = 20 columns, N = rows : at(c, n)
    VD antRawAvg, antAvg, antMax, refRawAvg, refAvg, refMax, antBaseline, antBAvg, antBMax, antRAAvg, antRABaseline, antRBAvg, antRBMax;
    VD antXTAvg, antXTVAvg, antByFreqBinSumAvg, antByFreqBinMax, refByFreqBinSumAvg, refByFreqBinMax, antBByFreqBinSumAvg, antBByFreqBinMax;
    VD antRBByFreqBinSumAvg, antRBByFreqBinMax, antXTByFreqBinSumAvg, antXTByFreqBinMax, antXTVTByFreqBinSumAvg, antXTVTByFreqBinMax;
    VD ezCon399SignalSampleByFreqBin1d; bool have399 = false;
    Vec<Str> antXNameL;
    Mat velGLonP180; VI velGLonP180Count; i64 velGLonP180CountSum = 0; Vec<i64> galDecP90GLonP180Count;  // 181 x 361
    bool ant1dTicksValid = false; VD xTickLocsAnt; Vec<Str> xTickLabelsAnt; Str xLabelSAnt;
    i64 plotCountdown = 97;
};
static G_ G;
static bool wants(i64 p) { return G.ezConPlotRequestedL.contains(p); }

static void fatal(const Str& msg) {
    outln(); outln(); outln(); outln(); outln();
    outln(Str(" ========== FATAL ERROR:  ") + msg);
    outln(); outln(); outln(); outln(); outln("\a"); outFlush();
    saveJoinAll();
    exit(1);
}

static void printUsage() {
    outln(); outln("##############################################################################################"); outln();
    for (int i = 0; HELP_TEXT[i]; i++) outln(Str(HELP_TEXT[i]));
    outln();
    outln("  ezCon260906aCpp241226V1.4 extra option:");
    outln("    -ezConThreads        4           (number of threads writing .png files, default = all CPU cores)");
    outln(); outln("##############################################################################################"); outln();
    outFlush(); exit(0);
}

static double toF(const Str& s, bool& ok) { char* e; double v = strtod(s.c(), &e); ok = e != s.c() && *e == 0; return v; }
static i64 toI(const Str& s, bool& ok) { char* e; long long v = strtoll(s.c(), &e, 10); ok = e != s.c() && *e == 0; if (!ok) { double d = strtod(s.c(), &e); if (e != s.c() && *e == 0) { ok = true; v = (long long)d; } } return v; }

static void ezConArgumentsFile(const Str& fileName);

// Parse one option. words[i] is the option; returns number of words consumed (including option),
// or 0 if the option is not an ezCon option.  Used for both command line and ezDefaults files.
static int parseOption(const Vec<Str>& w, i64 i, const char* where) {
    Str a = w[i]; Str al = a.lower();
    auto need = [&](int k) { if (i + k >= w.n) fatal(Str("missing value(s) after ") + a + " in " + where); };
    auto F = [&](int k) { need(k); bool ok; double v = toF(w[i + k], ok); if (!ok) fatal(Str("bad number '") + w[i + k] + "' after " + a); return v; };
    auto I = [&](int k) { need(k); bool ok; i64 v = toI(w[i + k], ok); if (!ok) fatal(Str("bad integer '") + w[i + k] + "' after " + a); return v; };
    auto rec = [&](int k) { G.commandString += Str(" ") + a; for (int j = 1; j <= k; j++) { G.commandString += " "; G.commandString += w[i + j]; } return k + 1; };
    auto eq = [&](const char* o) { return al == Str(o).lower(); };
    if (eq("-ezRAObsLat")) { G.ezRAObsLat = F(1); return rec(1); }
    if (eq("-ezRAObsLon")) { G.ezRAObsLon = F(1); return rec(1); }
    if (eq("-ezRAObsAmsl")) { G.ezRAObsAmsl = F(1); return rec(1); }
    if (eq("-ezRAObsName")) { need(1); G.ezRAObsName = w[i + 1]; return rec(1); }
    if (al.startsWith("-ezconinputdb")) { G.ezConInputdB = I(1); return rec(1); }
    if (eq("-ezConUseRefSub")) { G.ezConUseRefSub = I(1); return rec(1); }
    if (eq("-ezConAntXInput")) { G.ezConAntXInput = I(1); return rec(1); }
    if (eq("-ezConUseVlsr")) { G.ezConUseVlsr = I(1); return rec(1); }
    if (eq("-ezConRawDispIndex")) { G.ezConRawDispIndex = I(1); return rec(1); }
    if (eq("-ezConDispGrid")) { G.ezConDispGrid = I(1); return rec(1); }
    if (eq("-ezConDispFreqBin")) { G.ezConDispFreqBin = I(1); return rec(1); }
    if (eq("-ezConAstroMath")) { G.ezConAstroMath = I(1); return rec(1); }
    if (eq("-ezConRefMode")) { G.ezConRefMode = I(1); return rec(1); }
    if (eq("-ezConRefMode30L")) { G.ezConRefMode = 30; G.ezConRefMode30L.clear(); for (int k = 1; k <= 3; k++) G.ezConRefMode30L.push(F(k)); return rec(3); }
    if (eq("-ezConRefMode31")) { G.ezConRefMode = 31; G.ezConRefMode31 = F(1); return rec(1); }
    if (eq("-ezConAntPluck")) { G.ezConAntPluckL.push(I(1)); return rec(1); }
    if (eq("-ezConGalNormalize")) { G.ezConGalNormalize = I(1); return rec(1); }
    if (eq("-ezConAddMHz")) { G.ezConAddMHz = F(1); return rec(1); }
    if (eq("-ezConAzimuth") || eq("-ezConAzDeg")) { G.ezConAzDeg = F(1); return rec(1); }
    if (eq("-ezConElevation") || eq("-ezConElDeg")) { G.ezConElDeg = F(1); return rec(1); }
    if (eq("-ezConAddAzDeg")) { G.ezConAddAzDeg = F(1); return rec(1); }
    if (eq("-ezConAddElDeg")) { G.ezConAddElDeg = F(1); return rec(1); }
    if (eq("-ezConAntFreqBinSmooth")) { G.ezConAntFreqBinSmooth = F(1); return rec(1); }
    if (eq("-ezConGalCrossingGLatCenter")) { G.ezConGalCrossingGLatCenterL.push(F(1)); return rec(1); }
    if (eq("-ezConGalCrossingGLatCenterL") || eq("-ezConGalCrossingGLonCenterL")) {
        double a0 = F(1), a1 = F(2); i64 num = I(3); VD& L = eq("-ezConGalCrossingGLatCenterL") ? G.ezConGalCrossingGLatCenterL : G.ezConGalCrossingGLonCenterL;
        double stp = num > 1 ? (a1 - a0) / (double)(num - 1) : 0; for (i64 k = 0; k < num; k++) L.push(num == 1 ? a0 : (double)k * stp + a0);
        if (num > 1) L[L.n - 1] = a1;
        return rec(3);
    }
    if (eq("-ezConGalCrossingGLat") || eq("-ezConGalCrossingGLatNear")) { G.ezConGalCrossingGLatNear = F(1); return rec(1); }
    if (eq("-ezConGalCrossingGLonCenter")) { G.ezConGalCrossingGLonCenterL.push(F(1)); return rec(1); }
    if (eq("-ezConGalCrossingGLonNear")) { G.ezConGalCrossingGLonNear = F(1); return rec(1); }
    if (eq("-ezConVelGLonEdgeFrac")) { G.ezConVelGLonEdgeFrac = F(1); return rec(1); }
    if (eq("-ezConVelGLonEdgeLevel")) { G.ezConVelGLonEdgeLevel = F(1); return rec(1); }
    if (eq("-ezConRawFreqBinTrimL")) { i64 x0 = I(1), x1 = I(2); if (x1 < x0) rswap(x0, x1); G.ezConRawFreqBinTrimL.push((double)x0); G.ezConRawFreqBinTrimL.push((double)x1); G.ezConRawFreqBinTrimL.push(F(3)); return rec(3); }
    if (eq("-ezConRawFreqTrimL")) { double x0 = F(1), x1 = F(2); if (x1 < x0) rswap(x0, x1); G.ezConRawFreqTrimL.push(x0); G.ezConRawFreqTrimL.push(x1); G.ezConRawFreqTrimL.push(F(3)); return rec(3); }
    auto hideL = [&](VI& L) { i64 x0 = I(1), x1 = I(2); if (x0 <= x1) for (i64 k = x0; k <= x1; k++) L.push(k); else for (i64 k = x0; k >= x1; k--) L.push(k); return rec(2); };
    if (eq("-ezConRawFreqBinHide")) { G.ezConRawFreqBinHideL.push(I(1)); return rec(1); }
    if (eq("-ezConRawFreqBinHideL")) return hideL(G.ezConRawFreqBinHideL);
    if (eq("-ezConAntFreqBinHide")) { G.ezConAntFreqBinHideL.push(I(1)); return rec(1); }
    if (eq("-ezConAntFreqBinHideL")) return hideL(G.ezConAntFreqBinHideL);
    if (eq("-ezConRefFreqBinHide")) { G.ezConRefFreqBinHideL.push(I(1)); return rec(1); }
    if (eq("-ezConRefFreqBinHideL")) return hideL(G.ezConRefFreqBinHideL);
    if (eq("-ezConRawSamplesUseL")) { G.ezConRawSamplesUseL.push(I(1)); G.ezConRawSamplesUseL.push(I(2)); return rec(2); }
    if (eq("-ezConAntMaxPluckValL")) { G.ezConAntMaxPluckValL.clear(); G.ezConAntMaxPluckValL.push(F(1)); G.ezConAntMaxPluckValL.push(F(2)); return rec(2); }
    if (eq("-ezConAntSamplesUseL")) { G.ezConAntSamplesUseL.push(I(1)); G.ezConAntSamplesUseL.push(I(2)); return rec(2); }
    if (eq("-ezConAntAvgPluckQtyL")) { G.ezConAntAvgPluckQtyL.push(I(1)); G.ezConAntAvgPluckQtyL.push(I(2)); return rec(2); }
    if (eq("-ezConAntAvgPluckFracL")) { G.ezConAntAvgPluckFracL.push(F(1)); G.ezConAntAvgPluckFracL.push(F(2)); return rec(2); }
    if (eq("-ezConRefAvgPluckQtyL")) { G.ezConRefAvgPluckQtyL.push(I(1)); G.ezConRefAvgPluckQtyL.push(I(2)); return rec(2); }
    if (eq("-ezConRefAvgPluckFracL")) { G.ezConRefAvgPluckFracL.push(F(1)); G.ezConRefAvgPluckFracL.push(F(2)); return rec(2); }
    if (eq("-ezConAntBaselineFreqBinsFracL")) { for (int k = 0; k < 4; k++) G.ezConAntBaselineFreqBinsFracL[k] = F(k + 1); return rec(4); }
    if (eq("-ezConAntRABaselineFreqBinsFracL")) { for (int k = 0; k < 4; k++) G.ezConAntRABaselineFreqBinsFracL[k] = F(k + 1); return rec(4); }
    if (eq("-ezConAntXTFreqBinsFracL")) { G.ezConAntXTFreqBinsFracL[0] = F(1); G.ezConAntXTFreqBinsFracL[1] = F(2); return rec(2); }
    if (eq("-ezConAntXTVTFreqBinsFracL")) { G.ezConAntXTVTFreqBinsFracL[0] = F(1); G.ezConAntXTVTFreqBinsFracL[1] = F(2); return rec(2); }
    if (eq("-ezConAntXTVTFreqBinsClipL")) { G.ezConAntXTVTFreqBinsClipL.push(I(1)); G.ezConAntXTVTFreqBinsClipL.push(I(2)); return rec(2); }
    if (eq("-ezConAntXTVTIntegrate")) { G.ezConAntXTVTIntegrate = (i64)F(1); return rec(1); }
    if (eq("-ezConAntXTVTMaxPluckQtyL")) { G.ezConAntXTVTMaxPluckQtyL.push(I(1)); G.ezConAntXTVTMaxPluckQtyL.push(I(2)); return rec(2); }
    if (eq("-ezConAntXTVTMaxPluckValL")) { G.ezConAntXTVTMaxPluckValL.push(F(1)); G.ezConAntXTVTMaxPluckValL.push(F(2)); return rec(2); }
    if (eq("-ezConAntXTVTAvgPluckQtyL")) { G.ezConAntXTVTAvgPluckQtyL.push(I(1)); G.ezConAntXTVTAvgPluckQtyL.push(I(2)); return rec(2); }
    if (eq("-ezConAntXTVTAvgPluckValL")) { G.ezConAntXTVTAvgPluckValL.push(F(1)); G.ezConAntXTVTAvgPluckValL.push(F(2)); return rec(2); }
    if (eq("-ezConAntXTVTPluck")) { G.ezConAntXTVTPluckL.push(I(1)); return rec(1); }
    if (eq("-ezConAntXTVTClipL")) { G.ezConAntXTVTClipL.clear(); G.ezConAntXTVTClipL.push(F(1)); G.ezConAntXTVTClipL.push(F(2)); return rec(2); }
    if (eq("-ezConAntXTVTSmooth")) { G.ezConAntXTVTSmooth = I(1); return rec(1); }
    if (eq("-ezCon087Csv")) { G.ezCon087Csv = I(1); return rec(1); }
    if (eq("-ezConAntXTVTLevelL")) { for (int k = 0; k < 4; k++) G.ezConAntXTVTLevelL[k] = F(k + 1); return rec(4); }
    if (eq("-ezCon399SignalSampleByFreqBinL")) { G.ezCon399SignalSampleByFreqBinL[0] = I(1); G.ezCon399SignalSampleByFreqBinL[1] = I(2); return rec(2); }
    if (eq("-ezConHeatVMinMaxL")) { G.ezConHeatVMinMaxL[0] = F(1); G.ezConHeatVMinMaxL[1] = F(2); return rec(2); }
    if (eq("-ezConPlotRangeL")) { G.ezConPlotRangeL.push(I(1)); G.ezConPlotRangeL.push(I(2)); return rec(2); }
    if (eq("-ezConGalRaDecNearNearL")) { G.ezConGalRaDecNearNearL.clear(); for (int k = 1; k <= 4; k++) G.ezConGalRaDecNearNearL.push(F(k)); return rec(4); }
    if (eq("-ezConThreads")) { G.ezConThreads = I(1); return rec(1); }
    return 0;
}

static void ezConArgumentsFile(const Str& fileName) {
    prt("\n   ezConArgumentsFile(%s) ===============\n", fileName.c());
    Vec<char> buf; if (!readWholeFile(fileName.c(), buf)) return;
    buf.push(0);
    const char* p = buf.d;
    while (*p) {
        const char* e = p; while (*e && *e != '\n') e++;
        Str line(p, e - p); p = *e ? e + 1 : e;
        Vec<Str> w = splitWs(line.c());
        if (!w.n || w[0][0] == '#') continue;
        Str l0 = w[0].lower();
        if (l0 == "-ezdefaultsend") return;
        if (l0 == "-ezdefaultsfile") { if (w.n > 1) ezConArgumentsFile(w[1]); continue; }
        int used = parseOption(w, 0, fileName.c());
        if (used) continue;
        if (l0.startsWith("-ezcon")) fatal(Str("Defaults file ( ") + fileName + " )\n has this line's unrecognized first word:\n" + line);
        if (l0.startsWith("-e")) continue;          // other ezRA programs' arguments
        G.commandString += Str(" ") + w[0]; G.cmdDirectoryS += w[0] + " ";
    }
}

static void ezConArgumentsCommandLine(Vec<Str>& argv) {
    outln("\n   ezConArgumentsCommandLine ===============");
    if (argv.n < 1) printUsage();
    for (i64 i = 0; i < argv.n;) {
        Str a = argv[i], al = a.lower();
        if (al == "-help" || al == "--help" || al == "-h" || al == "--h") printUsage();
        if (al.len() && al[0] == '#') { for (i64 j = i; j < argv.n; j++) G.commandString += Str(" ") + argv[j]; break; }
        if (al.len() >= 2 && al.startsWith("-e")) {
            if (al == "-ezdefaultsfile") { if (i + 1 < argv.n) { G.commandString += Str(" ") + a + " " + argv[i + 1]; ezConArgumentsFile(argv[i + 1]); } i += 2; continue; }
            int used = parseOption(argv, i, "command line");
            if (used) { i += used; continue; }
            if (al.startsWith("-ex") || al.startsWith("-ezez")) { i++; continue; }
            if (al.startsWith("-ezcon")) fatal(Str("Command line has this unrecognized word:\n") + a);
            i++; continue;   // other ezRA programs' arguments
        }
        G.commandString += Str(" ") + a; G.cmdDirectoryS += a + " "; i++;
    }
}

static void ezConArguments(Vec<Str>& argv, const Str& progPath) {
    G.ezConAntBaselineFreqBinsFracL = VD(); double b4[4] = {0, 0.2344, 0.7656, 1}; for (int k = 0; k < 4; k++) G.ezConAntBaselineFreqBinsFracL.push(b4[k]);
    G.ezConAntRABaselineFreqBinsFracL = G.ezConAntBaselineFreqBinsFracL;
    G.ezConAntXTFreqBinsFracL.push(0.15); G.ezConAntXTFreqBinsFracL.push(0.85);
    G.ezConAntXTVTFreqBinsFracL.push(0.25); G.ezConAntXTVTFreqBinsFracL.push(0.75);
    double lv[4] = {1., 0., 1., 0.}; for (int k = 0; k < 4; k++) G.ezConAntXTVTLevelL.push(lv[k]);
    G.ezCon399SignalSampleByFreqBinL.push(10); G.ezCon399SignalSampleByFreqBinL.push(0);
    G.ezConHeatVMinMaxL.push(0.); G.ezConHeatVMinMaxL.push(0.);
    G.commandString = progPath;
    ezConArgumentsFile(exeDir() + Str(PATHSEP == '\\' ? "\\" : "/") + "ezDefaults.txt");
    ezConArgumentsFile(Str("ezDefaults.txt"));
    ezConArgumentsCommandLine(argv);
    i64 x = G.ezConAntXInput;
    if (!(x == -1 || x == 0 || x == 2 || x == 4 || x == 5 || x == 6)) fatal(fmt("%lld is an unrecognized value for ezConAntXInput\n                            Allowed values = -1, 0, 2, 4, 5, or 6", x));
    if (!(G.ezConAntXTVTIntegrate == 0 || G.ezConAntXTVTIntegrate == 1 || G.ezConAntXTVTIntegrate == 4)) fatal(fmt("%lld is an unrecognized value for ezConAntXTVTIntegrate\n                            Allowed values = 0, 1, or 4", G.ezConAntXTVTIntegrate));
    i64 s0 = G.ezCon399SignalSampleByFreqBinL[0];
    if (!(s0 == 10 || s0 == 12 || s0 == 14 || s0 == 16 || s0 == 18)) fatal(fmt("%lld is an unrecognized value for ezCon399SignalSampleByFreqBinL[0]\n                            Allowed values = 10, 12, 14, 16, or 18", s0));
    if (G.ezConGalCrossingGLatCenterL.empty()) G.ezConGalCrossingGLatCenterL.push(0.);
    static const int all[] = {0, 1, 2, 7, 17, 27, 37, 47, 57, 61, 67, 77, 81, 82, 86, 87, 88, 89, 96, 97, 98, 99,
        100, 101, 102, 103, 104, 105, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 191,
        200, 201, 202, 207, 217, 227, 237, 241, 247, 257, 261, 262, 267, 277, 281, 282, 287, 297,
        300, 301, 302, 307, 317, 327, 337, 347, 357, 361, 367, 377, 381, 382, 383, 386, 387, 388, 391, 392, 393, 394, 396, 397, 398, 399,
        510, 519, 520, 529, 530, 541, 550, 690, 800, -1};
    if (G.ezConPlotRangeL.n) {
        for (int k = 0; all[k] >= 0; k++) for (i64 i = 0; i + 1 < G.ezConPlotRangeL.n; i += 2)
            if (G.ezConPlotRangeL[i] <= all[k] && all[k] <= G.ezConPlotRangeL[i + 1]) { G.ezConPlotRequestedL.push(all[k]); break; }
    } else for (int k = 0; all[k] >= 0; k++) G.ezConPlotRequestedL.push(all[k]);
    outln(Str("================== ezConPlotRangeL = ") + pyListI(G.ezConPlotRangeL));
    outln(Str("================== ezConPlotRequestedL = ") + pyListI(G.ezConPlotRequestedL));
    prt("================== len(ezConPlotRequestedL) = %lld\n", G.ezConPlotRequestedL.n);
    auto pf = [](const char* n, double v) { outln(Str("   ") + n + " = " + pyFloat(v)); };
    auto pi = [](const char* n, i64 v) { prt("   %s = %lld\n", n, v); };
    auto pl = [](const char* n, const Str& v) { outln(Str("   ") + n + " = " + v); };
    outln(); pl("ezRAObsName", G.ezRAObsName); pf("ezRAObsLat ", G.ezRAObsLat); pf("ezRAObsLon ", G.ezRAObsLon); pf("ezRAObsAmsl", G.ezRAObsAmsl);
    outln(); pf("ezConAddMHz", G.ezConAddMHz); pf("ezConAzDeg", G.ezConAzDeg); pf("ezConElDeg", G.ezConElDeg); pf("ezConAddAzDeg", G.ezConAddAzDeg); pf("ezConAddElDeg", G.ezConAddElDeg);
    outln(); pi("ezConInputdB ", G.ezConInputdB);
    outln(); pl("ezConRawSamplesUseL  ", pyListI(G.ezConRawSamplesUseL)); pl("ezConRawFreqBinTrimL ", pyListF(G.ezConRawFreqBinTrimL));
    pl("ezConRawFreqTrimL    ", pyListF(G.ezConRawFreqTrimL)); pl("ezConRawFreqBinHideL ", pyListI(G.ezConRawFreqBinHideL));
    pl("ezConAntFreqBinHideL ", pyListI(G.ezConAntFreqBinHideL)); pl("ezConRefFreqBinHideL ", pyListI(G.ezConRefFreqBinHideL));
    outln(); pi("ezConRefMode         ", G.ezConRefMode); pl("ezConRefMode30L      ", pyListF(G.ezConRefMode30L)); pf("ezConRefMode31       ", G.ezConRefMode31);
    outln(); pl("ezConAntMaxPluckValL ", pyListF(G.ezConAntMaxPluckValL)); pl("ezConAntSamplesUseL  ", pyListI(G.ezConAntSamplesUseL));
    pl("ezConAntPluckL       ", pyListI(G.ezConAntPluckL)); pl("ezConAntAvgPluckQtyL ", pyListI(G.ezConAntAvgPluckQtyL));
    pl("ezConAntAvgPluckFracL", pyListF(G.ezConAntAvgPluckFracL)); pf("ezConAntFreqBinSmooth", G.ezConAntFreqBinSmooth);
    outln(); pl("ezConRefAvgPluckQtyL ", pyListI(G.ezConRefAvgPluckQtyL)); pl("ezConRefAvgPluckFracL", pyListF(G.ezConRefAvgPluckFracL));
    outln(); pi("ezConUseRefSub       ", G.ezConUseRefSub);
    outln(); pl("ezConAntBaselineFreqBinsFracL  ", pyListF(G.ezConAntBaselineFreqBinsFracL)); pl("ezConAntRABaselineFreqBinsFracL", pyListF(G.ezConAntRABaselineFreqBinsFracL));
    outln(); pi("ezConAntXInput                 ", G.ezConAntXInput); pl("ezConAntXTVTLevelL             ", pyListF(G.ezConAntXTVTLevelL));
    outln(); pl("ezConAntXTFreqBinsFracL        ", pyListF(G.ezConAntXTFreqBinsFracL)); pi("ezConUseVlsr                   ", G.ezConUseVlsr);
    pl("ezConAntXTVTFreqBinsFracL      ", pyListF(G.ezConAntXTVTFreqBinsFracL));
    outln(); pl("ezConAntXTVTMaxPluckQtyL       ", pyListI(G.ezConAntXTVTMaxPluckQtyL)); pl("ezConAntXTVTMaxPluckValL       ", pyListF(G.ezConAntXTVTMaxPluckValL));
    pl("ezConAntXTVTAvgPluckQtyL       ", pyListI(G.ezConAntXTVTAvgPluckQtyL)); pl("ezConAntXTVTAvgPluckValL       ", pyListF(G.ezConAntXTVTAvgPluckValL));
    pl("ezConAntXTVTPluckL             ", pyListI(G.ezConAntXTVTPluckL)); pl("ezConAntXTVTClipL              ", pyListF(G.ezConAntXTVTClipL));
    pi("ezConAntXTVTSmooth             ", G.ezConAntXTVTSmooth); pl("ezConAntXTVTFreqBinsClipL      ", pyListI(G.ezConAntXTVTFreqBinsClipL));
    pi("ezConAntXTVTIntegrate          ", G.ezConAntXTVTIntegrate); pi("ezConGalNormalize              ", G.ezConGalNormalize); pi("ezCon087Csv                    ", G.ezCon087Csv);
    outln(); pl("ezCon399SignalSampleByFreqBinL ", pyListI(G.ezCon399SignalSampleByFreqBinL));
    outln(); pi("ezConRawDispIndex    ", G.ezConRawDispIndex); pi("ezConDispGrid        ", G.ezConDispGrid); pi("ezConDispFreqBin     ", G.ezConDispFreqBin);
    pl("ezConHeatVMinMaxL    ", pyListF(G.ezConHeatVMinMaxL));
    outln(); pi("ezConAstroMath       ", G.ezConAstroMath);
    outln(); pl("ezConGalCrossingGLatCenterL", pyListF(G.ezConGalCrossingGLatCenterL)); pf("ezConGalCrossingGLatNear   ", G.ezConGalCrossingGLatNear);
    outln(); pl("ezConGalCrossingGLonCenterL", pyListF(G.ezConGalCrossingGLonCenterL)); pf("ezConGalCrossingGLonNear   ", G.ezConGalCrossingGLonNear);
    outln(); pl("ezConGalRaDecNearNearL     ", pyListF(G.ezConGalRaDecNearNearL));
    outln(); pf("ezConVelGLonEdgeFrac ", G.ezConVelGLonEdgeFrac); pf("ezConVelGLonEdgeLevel", G.ezConVelGLonEdgeLevel);
    outln(); pl("ezConPlotRangeL      ", pyListI(G.ezConPlotRangeL));
}
