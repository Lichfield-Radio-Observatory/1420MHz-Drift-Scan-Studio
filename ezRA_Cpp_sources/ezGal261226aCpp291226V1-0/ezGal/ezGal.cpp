// ezGal - C++ port of ezGal261226a.py (ezRA - Easy Radio Astronomy, Ted Cline, https://github.com/tedcline/ezRA)
// with one correction of 29 Dec 2026: ezGal511velGLonI takes the velocity of each channel from velocityBin, as ezGal510 does
// (the original counts 1 km/s per channel, right only near 512 channels).  Made from ezGal250808aCpp021226V1-0.
// Port by Andrew Thornett.  Reads ezCon *Gal.npz files and makes the ezGal galaxy explorer .png plots.
#include "../common/rt.h"
#include "../common/deflate.h"
#include "../common/inflate.h"
#include "../common/plot.h"
#include "../common/astro.h"
#include "../common/sky.h"
#include "../common/npfmt.h"
#include "../common/polar.h"
#include "ezGal530.h"

#ifndef APP_TAG
#define APP_TAG "ezGal261226aCpp291226V1-0"
#endif
#define APP_EXE_NAME APP_TAG ".exe"
static const char* PROGRAM_NAME = "ezGal261226a_corrected_291226.py";               // as in the plot titles of the Python program
static const char* PROGRAM_REVISION = APP_TAG " (C++ port of ezGal261226a.py, ezGal511 corrected 29 Dec 2026)";

struct GP {
    Str obsName; i64 normalizeIn = 0; Vec<double> freqBinAdjust; i64 csv510 = 0; Str edgesUFile, edgesLFile; double edgeLevel[3] = {1.01, 20, 160}; double gain61X = 120.;
    i64 plotRange[2] = {0, 9999}; i64 dispGrid = 0; i64 threads = 0;
    Str commandString, cmdDirectoryS, fileNameLast, titleS, fileObsName, antXTVTName;
    i64 plotCountdown = 25;
    double freqMin = 0, freqMax = 0; i64 F = 0;
    VD vel;            // velGLonP180 [F][361]
    VI cnt;            // velGLonP180Count [361]
    VI dec;            // galDecP90GLonP180Count [181][361]
    i64 cntSum = 0, nonzero = 0;
    double freqStep = 0, freqCenter = 0, vSpanMax = 0; VD velocityBin;
    bool edgesDone = false; VD uEdge, lEdge;
};
static GP P;
static double& V(i64 f, i64 g) { return P.vel[f * 361 + g]; }

static void fatal(const Str& msg) { saveJoinAll(); out("\n\n\n\n\n ========== FATAL ERROR:  "); outln(msg); outln("\n\n\n\n"); outFlush(); exit(1); }

static void printUsage() {
    const char* L[] = {
        "", "", "##############################################################################################", "", "USAGE:",
        "  Windows:   " APP_TAG ".exe [optional arguments] radioDataFileDirectories",
        "  Linux:     ./" APP_TAG "    [optional arguments] radioDataFileDirectories", "",
        "  Easy Radio Astronomy (ezRA) ezGal GALaxy explorer program,",
        "  to read ezCon format *Gal.npz condensed data file(s),",
        "  and optionally create .png plot files.",
        "  (C++ version of ezGal261226a.py with ezGal511 corrected: same arguments, no Python needed)", "",
        "  \"radioDataFileDirectories\" may be one or more *Gal.npz condensed data files:",
        "         ezGal  bigDish220320_05Gal.npz",
        "         ezGal  bigDish220320_05Gal.npz bigDish220321_00Gal.npz",
        "  \"radioDataFileDirectories\" may be one or more directories:",
        "         ezGal  .",
        "         ezGal  bigDish2203",
        "         ezGal  bigDish2203 bigDish2204",
        "  \"radioDataFileDirectories\" may be a mix of *Gal.npz condensed data files and directories", "",
        "  Arguments and \"radioDataFileDirectories\" may be in any mixed order.", "",
        "  Arguments are read first from inside the ezGal program,",
        "  then in order from the ezDefaults.txt in the ezGal program's directory,",
        "  then in order from the ezDefaults.txt in current directory,",
        "  then in order from the command line.  For duplicates, last read wins.", "",
        "EXAMPLES:", "",
        "    -ezRAObsName         bigDish    (observatory name for plot titles)", "",
        "    -ezGalNormalizeIn    2    (normalize each incoming .npz file, 0/1/2 for None/Average/Maximum)", "",
        "    -ezGal510Csv         1    (create ezGal510 CSV file for 3d plots with rinearn.com/en-us/graph3d)", "",
        "    -ezGalVelGLonEdgeLevelL  1.06   40   140",
        "        (velGLon level for ezGal540velGLonEdgesB: velGLonLevel, highGLonMin, velGLonUEdge[gLon=0])", "",
        "    -ezGal540edgesUFile  edgesUFile.txt      (read edgesUFile.txt for velGLonUEdge values",
        "    -ezGal540edgesLFile  edgesLFile.txt      (read edgesLFile.txt for velGLonLEdge values", "",
        "    -ezGalFreqBinAdjustL   10 245 1419.4 1421.4  (adjust freqBin and freqs from .npz files", "",
        "    -ezGal61XGain           150     (maximum height in ezGal61XgLonSpectraCascade plots)", "",
        "    -ezGalPlotRangeL     0  500     (save only this range of ezGal plots to file, to save time)",
        "    -ezGalDispGrid          1       (turn on graphical display plot grids)", "",
        "    -ezGalThreads           4       (C++ only: threads writing .png files, default = CPU cores - 1)", "",
        "    -ezDefaultsFile ../bigDish8.txt (additional file of ezRA arguments)", "",
        "    -eXXXXXXXXXXXXXXzIgonoreThisWholeOneWord",
        "         (any one word starting with -eX is ignored, handy for long command line editing)", "", "",
        nullptr};
    for (int i = 0; L[i]; i++) outln(Str(L[i]));
    outln(Str(" programRevision = ") + PROGRAM_REVISION);
    outln("\n\n\n\n       The Society of Amateur Radio Astronomers (SARA)\n                    radio-astronomy.org\n\n\n\n\n");
    outln("##############################################################################################\n");
    outFlush(); exit(0);
}
static int parseOption(const Str& k, Vec<Str>& w, i64 i) {
    auto need = [&](int n) { if (i + n >= w.n) fatal(Str("Missing value after -") + k); };
    auto F = [&](i64 j) { return strtod(w[j].c(), nullptr); }; auto I = [&](i64 j) { return (i64)strtoll(w[j].c(), nullptr, 10); };
    if (k == "ezraobsname") { need(1); P.obsName = w[i + 1]; return 2; }
    if (k == "ezgalnormalizein") { need(1); P.normalizeIn = I(i + 1); return 2; }
    if (k == "ezgalfreqbinadjustl") { need(4); P.freqBinAdjust = Vec<double>(); for (int j = 0; j < 4; j++) P.freqBinAdjust.push(j < 2 ? (double)I(i + 1 + j) : F(i + 1 + j)); return 5; }
    if (k == "ezgal510csv") { need(1); P.csv510 = I(i + 1); return 2; }
    if (k == "ezgaldispgrid") { need(1); P.dispGrid = I(i + 1); return 2; }
    if (k == "ezgal61xgain") { need(1); P.gain61X = F(i + 1); return 2; }
    if (k == "ezgal540edgesufile") { need(1); P.edgesUFile = w[i + 1]; return 2; }
    if (k == "ezgal540edgeslfile") { need(1); P.edgesLFile = w[i + 1]; return 2; }
    if (k == "ezgalvelglonedgelevell") { need(3); for (int j = 0; j < 3; j++) P.edgeLevel[j] = F(i + 1 + j); return 4; }
    if (k == "ezgalplotrangel") { need(2); P.plotRange[0] = I(i + 1); P.plotRange[1] = I(i + 2); return 3; }
    if (k == "ezgalthreads") { need(1); P.threads = I(i + 1); return 2; }
    return 0;
}
static void argumentsFile(const Str& name) {
    outln(Str("\n   ezGalArgumentsFile(") + name + ") ===============");
    Vec<char> buf; if (!readWholeFile(name.c(), buf)) return;
    outln(Str("      success opening ") + name);
    buf.push(0); const char* p = buf.d;
    while (*p) {
        const char* e = p; while (*e && *e != '\n') e++;
        Str line(p, e - p); p = *e ? e + 1 : e;
        Vec<Str> w = splitWs(line.c()); if (!w.n || w[0][0] == '#') continue;
        Str k = w[0].lower(); if (k.len() < 2 || k[0] != '-') continue;
        Str key = k.sub(1, k.len());
        if (key == "ezraobsname" || key.startsWith("ezgal")) {
            if (parseOption(key, w, 0)) continue;
            fatal(Str("Defaults file ( ") + name + " )\n has this line's unrecognized first word:\n" + line);
        }
    }
}
static void argumentsCommandLine(Vec<Str>& a) {
    outln("\n   ezGalArgumentsCommandLine ===============");
    if (a.n < 1) printUsage();
    for (i64 i = 0; i < a.n;) {
        if (!a[i].len()) { i++; continue; }
        if (a[i][0] != '-') { if (a[i][0] == '#') break; P.cmdDirectoryS += a[i] + " "; i++; continue; }
        Str k = a[i].sub(1, a[i].len()); if (k.len() && k[0] == '-') k = k.sub(1, k.len()); k = k.lower();
        if (k == "help" || k == "h") printUsage();
        if (k == "ezdefaultsfile") { if (i + 1 < a.n) argumentsFile(a[i + 1]); i += 2; continue; }
        int u = parseOption(k, a, i); if (u) { i += u; continue; }
        if (k.startsWith("ex") || k.startsWith("ezez")) { i++; continue; }
        fatal(Str("Command line has this unrecognized first word:\n-") + k);
    }
}
static Str levelListStr() { return Str("[") + pyFloat(P.edgeLevel[0]) + fmt(", %lld, %lld]", (i64)P.edgeLevel[1], (i64)P.edgeLevel[2]); }
static void arguments(Vec<Str>& a, const Str& progPath) {
    P.commandString = progPath; for (i64 i = 0; i < a.n; i++) P.commandString += Str("  ") + a[i];
    argumentsFile(exeDir() + Str(PATHSEP == '\\' ? "\\" : "/") + "ezDefaults.txt");
    argumentsFile(Str("ezDefaults.txt"));
    argumentsCommandLine(a);
    P.edgeLevel[1] = (double)(i64)P.edgeLevel[1]; P.edgeLevel[2] = (double)(i64)P.edgeLevel[2];
    { Str fa("["); for (int j = 0; j < P.freqBinAdjust.n; j++) fa += (j ? Str(", ") : Str("")) + (j < 2 ? fmt("%lld", (i64)P.freqBinAdjust[j]) : pyFloat(P.freqBinAdjust[j]));
      prt("\n   ezGalNormalizeIn = %lld\n   ezGalFreqBinAdjustL    = %s]\n", P.normalizeIn, fa.c()); }
    prt("\n   ezRAObsName = %s\n\n   ezGal510Csv = %lld\n   ezGal540edgesUFile = %s\n   ezGal540edgesLFile = %s\n   ezGalVelGLonEdgeLevelL = %s\n\n   ezGal61XGain           = %s\n\n   ezGalPlotRangeL = [%lld, %lld]\n   ezGalDispGrid   = %lld\n",
        P.obsName.c(), P.csv510, P.edgesUFile.c(), P.edgesLFile.c(), levelListStr().c(), pyFloat(P.gain61X).c(), P.plotRange[0], P.plotRange[1], P.dispGrid);
}

// ---------------------------------------------------------------- reading *Gal.npz
static void normalizeIn(VD& v, const VD& cnt, i64 F) {     // by the average or the maximum of the averaged spectra of longitudes 0 to +180
    if (!P.normalizeIn) return;
    auto s = [&](i64 f, int g) { double x = v[f * 361 + g]; return cnt[g] > 1 ? x / cnt[g] : x; };
    double d = 0;
    if (P.normalizeIn == 1) { double sum = 0; i64 n = 0; for (i64 f = 0; f < F; f++) for (int g = 180; g < 361; g++) { double x = s(f, g); if (!isNan(x)) { sum += x; n++; } } d = n ? sum / (double)n : 0; }
    else if (P.normalizeIn == 2) { d = -1e300; for (i64 f = 0; f < F; f++) for (int g = 180; g < 361; g++) d = rmax(d, s(f, g)); }
    if (d != 0) for (i64 k = 0; k < v.n; k++) v[k] /= d;
}
static bool isAbsPath(const Str& s) { return s.len() && (s[0] == '/' || s[0] == '\\' || (s.len() > 1 && s[1] == ':')); }
static void readDataDir() {
    outln("\n   readDataDir ===============");
    Vec<Str> dirs = splitWs(P.cmdDirectoryS.c()); Str sep(PATHSEP == '\\' ? "\\" : "/"); i64 qty = 0;
    for (i64 dc = 0; dc < dirs.n; dc++) {
        Str directory = dirs[dc]; Vec<Str> files;
        if (directory.endsWith("Gal.npz")) { files.push(directory); directory = "."; }
        else if (!listDir(directory.c(), files)) fatal(Str("Can not read directory ") + directory);
        for (i64 fc = 0; fc < files.n; fc++) {
            Str fn = files[fc];
            prt("\r %lld  file = %lld of %lld  in dir %lld of %lld = %s                                      ", qty + 1, fc + 1, files.n, dc + 1, dirs.n, (directory + sep + fn).c());
            if (!fn.endsWith("Gal.npz")) continue;
            Str full = (directory == "." || isAbsPath(fn)) ? fn : directory + sep + fn;
            Vec<ZipItem> items; if (!readZip(full.c(), items)) fatal(Str("Can not read ") + full);
            NpyArr a, b, c, s;
            if (!npzGet(items, "velGLonP180", a) || !npzGet(items, "velGLonP180Count", b) || !npzGet(items, "galDecP90GLonP180Count", c)) fatal(Str("Missing arrays in ") + full);
            if (a.shape.n != 2 || a.shape[1] != 361 || b.v.n != 361 || c.v.n != 181 * 361) fatal(Str("Unexpected array shapes in ") + full);
            if (!qty) {
                NpyArr o; if (npzGet(items, "fileObsName", o)) P.fileObsName = o.str;
                if (P.obsName.len()) P.fileObsName = P.obsName;
                NpyArr x; if (npzGet(items, "fileFreqMin", x)) P.freqMin = x.v[0]; if (npzGet(items, "fileFreqMax", x)) P.freqMax = x.v[0];
                if (npzGet(items, "fileFreqBinQty", x)) P.F = (i64)x.v[0];
                normalizeIn(a.v, b.v, a.shape[0]); P.vel = a.v; P.cnt = VI(361); for (int g = 0; g < 361; g++) P.cnt[g] = (i64)b.v[g];
                P.dec = VI(181 * 361); for (i64 k = 0; k < P.dec.n; k++) P.dec[k] = (i64)c.v[k];
                if (P.F != a.shape[0]) P.F = a.shape[0];
            } else {
                if (a.v.n != P.vel.n) fatal(Str("velGLonP180 of ") + full + " has a different size");
                normalizeIn(a.v, b.v, a.shape[0]); for (i64 k = 0; k < P.vel.n; k++) P.vel[k] += a.v[k];
                for (int g = 0; g < 361; g++) P.cnt[g] += (i64)b.v[g];
                for (i64 k = 0; k < P.dec.n; k++) P.dec[k] += (i64)c.v[k];
            }
            if (npzGet(items, "antXTVTName", s)) P.antXTVTName = s.str; else P.antXTVTName = "AntXTVT";
            qty++; P.fileNameLast = fn; outln("");
        }
    }
    outln("");
    if (!qty) fatal("no data file loaded");
    prt(" fileNameLast = %s\n VelNpz_Qty   = %lld\n\n fileFreqMin =  %s\n fileFreqMax =  %s\n fileFreqBinQty =  %lld\n\n velGLonP180.shape =  (%lld, 361)\n antXTVTName = %s\n",
        P.fileNameLast.c(), qty, pyFloat(P.freqMin).c(), pyFloat(P.freqMax).c(), P.F, P.F, P.antXTVTName.c());
    P.cntSum = 0; for (int g = 0; g < 361; g++) P.cntSum += P.cnt[g];
    prt("\n velGLonP180CountSum = %lld\n", P.cntSum);
    if (!P.cntSum) fatal("no data loaded");
    prt("      fileObsName =  %s\n", P.fileObsName.c());
    for (int g = 0; g < 361; g++) if (P.cnt[g]) for (i64 f = 0; f < P.F; f++) V(f, g) /= (double)P.cnt[g];
    if (P.freqBinAdjust.n) {
        i64 lo = (i64)P.freqBinAdjust[0], hi = (i64)P.freqBinAdjust[1];
        if (lo < 0 || hi < lo || hi >= P.F) fatal(fmt("ezGalFreqBinAdjustL: the freqBins %lld to %lld are not all in the data (0 to %lld)", lo, hi, P.F - 1));
        P.freqMin = P.freqBinAdjust[2]; P.freqMax = P.freqBinAdjust[3]; i64 n = hi - lo + 1; VD v(n * 361);
        for (i64 f = 0; f < n; f++) for (int g = 0; g < 361; g++) v[f * 361 + g] = P.vel[(f + lo) * 361 + g];
        P.vel = v; P.F = n;
        prt("\n After ezGalFreqBinAdjustL\n     fileFreqMin =  %s\n     fileFreqMax =  %s\n     fileFreqBinQty =  %lld\n\n     velGLonP180.shape =  (%lld, 361)\n", pyFloat(P.freqMin).c(), pyFloat(P.freqMax).c(), P.F, P.F);
    }
    P.nonzero = 0; for (int g = 0; g < 361; g++) P.nonzero += P.cnt[g] != 0;
}
static Str lastPart(const Str& s) { i64 k = s.len() - 1; while (k >= 0 && s[k] != '/' && s[k] != '\\') k--; return s.sub(k + 1, s.len()); }
static void plotPrep() {
    outln("\n   plotPrep ===============");
    P.freqStep = (P.freqMax - P.freqMin) / (double)(P.F - 1);
    double d2 = (P.freqMax - P.freqMin) / 2.; P.freqCenter = (P.freqMin + P.freqMax) / 2.;
    prt("                         freqStep = %s\n                         dopplerSpanD2 = %s\n                         freqCenter = %s\n", pyFloat(P.freqStep).c(), pyFloat(d2).c(), pyFloat(P.freqCenter).c());
    P.titleS = Str("  ") + lastPart(P.fileNameLast) + "           " + P.fileObsName + "          (" + PROGRAM_NAME + ")";
    P.vSpanMax = d2 * (299792458. / P.freqCenter) / 1000.;
    prt("                         velocitySpanMax = %s\n", pyFloat(P.vSpanMax).c());
    P.velocityBin = VD(P.F);
    double step = (2 * P.vSpanMax) / (double)(P.F - 1);
    for (i64 i = 0; i < P.F; i++) P.velocityBin[i] = -P.vSpanMax + i * step;
    if (P.F > 1) P.velocityBin[P.F - 1] = P.vSpanMax;
}

// ---------------------------------------------------------------- helpers
static bool inRange(i64 n) { return P.plotRange[0] <= n && n <= P.plotRange[1]; }
static void announce(const Str& name, const char* tail = " ================================") { prt("\n  %lld plotting %s%s\n", P.plotCountdown, name.c(), tail); }
static Figure* newFig(const Str& name) { Figure* f = new Figure(); f->fileName = name; f->ax.title = P.titleS; return f; }
static void done(Figure* f) { renderFigure(*f); delete f; }
static double ptPx(double pt) { return pt * PT; }
static PLine dotsLine(const VD& x, const VD& y, const char* color) { PLine L; L.x = x; L.y = y; L.c = colorByName(color); L.line = false; L.marker = 2; L.ms = ptPx(8); return L; }
static void gLonTicks(Axes& a) {
    a.xTicksSet = true; double t[5] = {180, 90, 0, -90, -180}; const char* l[5] = {"180", "90", "0", "-90", "-180"};
    for (int k = 0; k < 5; k++) { a.xt.push(t[k]); a.xtl.push(Str(l[k])); }
    a.xlabel = "Galactic Longitude (degrees)";
}
static VD gLonX() { VD x(361); for (int g = 0; g < 361; g++) x[g] = g - 180.; return x; }
static PMesh velMesh() {
    PMesh m; m.nx = 361; m.ny = (int)P.F; m.X = VD(361 * P.F); m.Y = VD(361 * P.F); m.Z = P.vel;
    for (i64 f = 0; f < P.F; f++) for (int g = 0; g < 361; g++) { m.X[f * 361 + g] = g - 180.; m.Y[f * 361 + g] = P.velocityBin[f]; }
    double mn = 1e300, mx = -1e300; for (i64 k = 0; k < P.vel.n; k++) { mn = rmin(mn, P.vel[k]); mx = rmax(mx, P.vel[k]); }
    m.levels = contourLevels(mn, mx, 100, true);
    return m;
}
static void whiteGrid(Axes& a, double yLine) {
    RGB w{1, 1, 1}; a.axl.push(PAxLine{true, yLine, w, ptPx(0.5)});
    a.axl.push(PAxLine{false, 90., w, ptPx(0.5)}); a.axl.push(PAxLine{false, 0., w, ptPx(0.5)}); a.axl.push(PAxLine{false, -90., w, ptPx(0.5)});
}
static Str countLabel(const char* eq) { return Str("\nVelocity Count: Sum=") + commas(P.cntSum) + fmt(" Nonzero%s%lld of 361", eq, P.nonzero); }
static double velMax() { double m = -1e300; for (i64 k = 0; k < P.vel.n; k++) m = rmax(m, P.vel[k]); return m; }
static double velMin() { double m = 1e300; for (i64 k = 0; k < P.vel.n; k++) m = rmin(m, P.vel[k]); return m; }
static double velMean() { return P.vel.n ? pairSum(P.vel.d, P.vel.n, 1) / (double)P.vel.n : RT_NAN; }
static Str gLonDegS(int g) { return g < 180 ? fmt("-%03d", 180 - g) : fmt("+%03d", g - 180); }

// ---------------------------------------------------------------- 510 .. 519
static void plot510() {
    P.plotCountdown--;
    if (!(inRange(510) && P.cntSum)) return;
    Str name("ezGal510velGLon.png"); announce(name);
    prt("                         velGLonP180CountNonzero = %lld of 361\n\n                         np.nanmax(velGLonP180) = %s\n                         np.mean(velGLonP180) = %s\n                         np.nanmin(velGLonP180) = %s\n",
        P.nonzero, pyFloat(velMax()).c(), pyFloat(velMean()).c(), pyFloat(velMin()).c());
    Figure* f = newFig(name); Axes& a = f->ax;
    PMesh m = velMesh(); a.meshes.push(m); a.order.push(0);
    whiteGrid(a, 0.);
    a.cbar = true; a.cbBounds = m.levels; a.cbPad = 0.06;
    a.x0 = 180; a.x1 = -180; a.xSet = true; gLonTicks(a);
    a.y0 = -P.vSpanMax; a.y1 = P.vSpanMax; a.ySet = true;
    a.ylabel = Str("Velocity (km/s) by Galactic Longitude") + countLabel("=");
    done(f);
    if (P.csv510) {
        Str cn("ezGal510velGLonMsh.csv"); prt("\n                         writing %s\n", cn.c());
        OutFile o; if (!o.open(cn.c())) fatal(Str("Can not open ") + cn);
        auto nospace = [](const Str& s) { Str r; for (i64 i = 0; i < s.len(); i++) if (s[i] != ' ') r += s[i]; return r; };
        Str s = nospace(npArray2string(P.velocityBin, ",")); o.w(Str(",") + s.sub(1, s.len() - 1) + "\n");
        for (int n = -180; n <= 180; n++) {
            VD col(P.F); for (i64 k = 0; k < P.F; k++) col[k] = V(k, n + 180);
            Str t = nospace(npArray2string(col, ",")); o.w(fmt("%d.,", n) + t.sub(1, t.len() - 1) + "\n");
        }
        o.w("\n"); o.close();
    }
}
// ezGal511: ezGal510 with the longitudes without data filled in.  scipy's griddata(method='linear') on a grid of whole columns is, at the
// points of the grid, the straight line between the nearest columns with data to the left and to the right; outside them it is nan.
static void plot511() {
    P.plotCountdown--;
    if (!(inRange(511) && P.cntSum)) return;
    Str name("ezGal511velGLonI.png"); announce(name);
    prt("                         velGLonP180CountNonzero = %lld of 361\n\n                         np.nanmax(velGLonP180) = %s\n                         np.mean(velGLonP180) = %s\n                         np.nanmin(velGLonP180) = %s\n",
        P.nonzero, pyFloat(velMax()).c(), pyFloat(velMean()).c(), pyFloat(velMin()).c());
    PMesh m = velMesh(); double mn = 1e300, mx = -1e300;
    for (i64 f = 0; f < P.F; f++) {
        int last = -1; for (int g = 0; g < 361; g++) m.Z[f * 361 + g] = RT_NAN;
        for (int g = 0; g < 361; g++) {
            if (!P.cnt[g] || !(V(f, g) > 0.)) continue;
            m.Z[f * 361 + g] = V(f, g);
            if (last >= 0) for (int k = last + 1; k < g; k++) { double w = (double)(k - last) / (g - last); m.Z[f * 361 + k] = V(f, last) * (1 - w) + V(f, g) * w; }
            last = g;
        }
    }
    for (i64 k = 0; k < m.Z.n; k++) if (!isNan(m.Z[k])) { mn = rmin(mn, m.Z[k]); mx = rmax(mx, m.Z[k]); }
    // the large gap around column 68 (longitude -112), which the northern hemisphere does not see: the lowest value
    int hi = 68, lo = 68; for (int g = 68; g < 361; g++) if (P.cnt[g] > 0) { hi = g; break; }
    for (int g = 67; g >= 0; g--) if (P.cnt[g] > 0) { lo = 68 - (67 - g); break; }
    for (i64 f = 0; f < P.F; f++) for (int g = lo; g < hi; g++) m.Z[f * 361 + g] = mn;
    m.levels = contourLevels(mn, mx, 100, true);
    Figure* f = newFig(name); Axes& a = f->ax; a.meshes.push(m); a.order.push(0);
    whiteGrid(a, 0.);
    a.cbar = true; a.cbBounds = m.levels; a.cbPad = 0.06;
    a.x0 = 180; a.x1 = -180; a.xSet = true; gLonTicks(a);
    a.y0 = -P.vSpanMax; a.y1 = P.vSpanMax; a.ySet = true;
    a.ylabel = Str("Interpolated Velocity (km/s) by Galactic Longitude") + countLabel("=");
    done(f);
}
static void plot519() {
    P.plotCountdown--;
    if (!(inRange(519) && P.cntSum)) return;
    Str name("ezGal519velGLonCount.png"); announce(name);
    Figure* f = newFig(name); Axes& a = f->ax;
    PLine L; L.c = RGB{0, 0, 1}; L.lw = ptPx(1.5);
    for (int g = 0; g < 361; g++) { L.x.push(g - 180.); L.y.push((double)P.cnt[g]); L.x.push(g - 180.); L.y.push(0.); L.x.push(RT_NAN); L.y.push(RT_NAN); }
    a.lines.push(L);
    PLine H; H.c = RGB{0, 0, 1}; H.lw = ptPx(1.5); H.x.push(-180); H.y.push(0); H.x.push(180); H.y.push(0); a.lines.push(H);
    a.x0 = 182; a.x1 = -182; a.xSet = true; gLonTicks(a);
    prt("                         velGLonP180CountNonzero = %lld of 361\n\n", P.nonzero);
    a.ylabel = Str("Velocity Data Counts by Galactic Longitude") + countLabel(" = ");
    done(f);
    OutFile o; if (!o.open("ezGal519velGLonCount.txt")) fatal("Can not open \n ezGal519velGLonCount.txt\n file to write out velGLonCount data");
    Str hash; for (int k = 0; k < 80; k++) hash += '#';
    auto hs = [&](i64 c) { return hash.sub(0, rmax<i64>(0, rmin<i64>(c, 80))); };
    o.w("\ngLonDeg (-180thru180)   velGLonCount   gLonDegForHaystackSrt.cmd (180thru359to0thru180)       (RtoL)\n\n");
    for (int g = 0; g < 180; g++) o.w(fmt("%4d  %5lld  %4d  ", g - 180, P.cnt[g], g + 180) + hs(P.cnt[g]) + "\n");
    o.w(fmt("0000  %5lld  0000  ", P.cnt[180]) + hs(P.cnt[180]) + "\n");
    for (int g = 181; g < 361; g++) o.w(fmt("%4d  %5lld  %4d  ", g - 180, P.cnt[g], g - 180) + hs(P.cnt[g]) + "\n");
    o.w("\n\n\n\n\n* velGLonCount Things-To-Do for Haystack srt.cmd command file    (RtoL)");
    o.w("\n* velGLonCountTrigger = 15"); o.w("\n\n:5              * short pause of 5 seconds"); o.w("\n: record");
    o.w("\n* later, do not forget at the end,       : roff\n\n"); o.w("\n* 600 + 240 + 060 = 900 seconds = 10 + 4 + 1 minutes = 15 min data collection\n\n");
    for (int g = 0; g < 180; g++) if (P.cnt[g] <= 15) o.w(fmt(": G%03d    * have %5lld\n:600\n:240\n:060\n*\n", g + 180, P.cnt[g]));
    for (int g = 180; g < 361; g++) if (P.cnt[g] <= 15) o.w(fmt(": G%03d    * have %5lld\n:600\n:240\n:060\n*\n", g - 180, P.cnt[g]));
    o.close();
}
static void plotAvgMax(int num, bool isMax) {
    P.plotCountdown--;
    if (!(inRange(num) && P.cntSum)) return;
    Str name = isMax ? Str("ezGal517velGLonMax.png") : Str("ezGal516velGLonAvg.png"); announce(name);
    VD v(361);
    for (int g = 0; g < 361; g++) {
        if (isMax) { double m = -1e300; for (i64 f = 0; f < P.F; f++) m = rmax(m, V(f, g)); v[g] = m; }
        else { double s = 0; for (i64 f = 0; f < P.F; f++) s += V(f, g); v[g] = s / (double)P.F; }
    }
    double mn = 1e300; for (int g = 0; g < 361; g++) mn = rmin(mn, v[g]);
    for (int g = 0; g < 361; g++) if (v[g] <= mn) v[g] = RT_NAN;
    Figure* f = newFig(name); Axes& a = f->ax;
    PLine L; L.c = RGB{0, 0, 1}; L.lw = ptPx(1.5);
    for (int g = 0; g < 361; g++) { if (isNan(v[g])) continue; L.x.push(g - 180.); L.y.push(v[g] * 211.061103656); L.x.push(g - 180.); L.y.push(mn); L.x.push(RT_NAN); L.y.push(RT_NAN); }
    a.lines.push(L);
    a.x0 = 182; a.x1 = -182; a.xSet = true; gLonTicks(a);
    prt("                         velGLonP180CountNonzero = %lld of 361\n", P.nonzero);
    a.ylabel = Str(isMax ? "Maximum Power by Galactic Longitude" : "Average Power by Galactic Longitude") + countLabel(" = ");
    done(f);
}

// ---------------------------------------------------------------- polar figures (520, 521, 529, 570)
static void quadrantTexts(PolarFig& f, bool sunAtCenter) {
    double rq = (double)P.F * 1.1; RGB red{1, 0, 0}, blue{0, 0, 1};
    f.texts.push(PolarText{-2.55, rq, Str("Quadrant 1"), red, 2, 3}); f.texts.push(PolarText{-0.6, rq, Str("Quadrant 2"), red, 2, 3});
    f.texts.push(PolarText{0.6, rq, Str("Quadrant 3"), red, 0, 3}); f.texts.push(PolarText{2.55, rq, Str("Quadrant 4"), red, 0, 3});
    f.texts.push(PolarText{-3.05, rq * 0.95, Str("Toward"), blue, 2, 3}); f.texts.push(PolarText{3.05, rq * 0.95, Str("Galactic Center"), blue, 0, 3});
    if (sunAtCenter) f.texts.push(PolarText{-2.2, rq * 0.95, Str("Sun at\nCenter"), blue, 2, 3});
}
static void plotPolar(int num) {
    P.plotCountdown--;
    if (!(inRange(num) && P.cntSum)) return;
    Str name = num == 520 ? Str("ezGal520velGLonPolarI.png") : (num == 521 ? Str("ezGal521velGLonPolarD.png") : Str("ezGal529velGLonPolarCount.png"));
    announce(name);
    PolarFig f; f.name = name; f.title = P.titleS; f.nT = 361; f.nR = (int)P.F; f.img = VD(361 * P.F); f.rorigin = -0.5; f.rmax = (double)P.F - 0.5;
    double mn = 1e300, mx = -1e300;
    for (int g = 0; g < 361; g++) for (i64 r = 0; r < P.F; r++) {
        double v = num == 529 ? (double)P.cnt[g] : (num == 520 ? V(r, g) : V(P.F - 1 - r, g));
        f.img[g * P.F + r] = v; mn = rmin(mn, v); mx = rmax(mx, v);
    }
    f.imMin = mn; f.imMax = mx; f.cbMin = mn; f.cbMax = mx;
    f.rgrids.push(num == 529 ? (double)P.F : P.F / 2.);
    double td[4] = {90, 180, 270, 360}; const char* tl[4] = {"-90", "0", "90", "180 and -180"}; for (int k = 0; k < 4; k++) { f.thetaDeg.push(td[k]); f.thetaLbl.push(Str(tl[k])); }
    quadrantTexts(f, num != 529);
    f.xlabel = "Galactic Longitude (degrees) of Spectra";
    if (num == 520) f.ylabel = "Increasing Radius Is Increasing \"Velocity\",\n\nIncreasing Radius Is Increasing Receding,\n\nIncreasing Radius Is Decreasing Doppler Frequency\n\n";
    else if (num == 521) f.ylabel = "Decreasing Radius Is Increasing \"Velocity\",\n\nDecreasing Radius Is Increasing Receding,\n\nDecreasing Radius Is Decreasing Doppler Frequency\n\n";
    else f.ylabel = Str("Velocity Data Counts by Galactic Longitude\n\nVelocity Count Sum = ") + commas(P.cntSum) + fmt("\n\nVelocity Count Nonzero = %lld of 361\n\n", P.nonzero);
    renderPolarFig(f);
}

// ---------------------------------------------------------------- 530
static void plot530() {
    P.plotCountdown--;
    if (!(inRange(530) && P.cntSum)) return;
    Str name("ezGal530galDecGLon.png"); announce(name);
    Figure* f = newFig(name); Axes& a = f->ax;
    PMesh m; m.nx = 361; m.ny = 181; m.X = VD(361 * 181); m.Y = VD(361 * 181); m.Z = VD(361 * 181);
    double mn = 1e300, mx = -1e300;
    for (int d = 0; d < 181; d++) for (int g = 0; g < 361; g++) { i64 k = (i64)d * 361 + g; m.X[k] = g - 180.; m.Y[k] = d; m.Z[k] = (double)P.dec[k]; mn = rmin(mn, m.Z[k]); mx = rmax(mx, m.Z[k]); }
    m.levels = contourLevels(mn, mx, 20, true); a.meshes.push(m); a.order.push(0);
    {
        double above = 0; bool first = true;
        prt("\n                         DecDeg Values   Gap Above     LeftGLonDeg     RightGLonDeg\n");
        for (int d = 180; d >= 0; d--) {
            bool any = false; for (int g = 0; g < 361; g++) any = any || P.dec[(i64)d * 361 + g] != 0;
            if (!any) continue;
            double dec = d - 90.; Str L("  none"), R("  none");
            if (!(dec < -63. || 63. < dec)) { int h = (int)((dec + 90.) * 2.); L = fmt("%5.1f", GLON_DEC_LEFT[h]); R = fmt("%5.1f", GLON_DEC_RIGHT[h]); }
            if (first) prt("                         %5.1f                        %s           %s\n", dec, L.c(), R.c());
            else prt("                         %5.1f           %5.1f         %s           %s\n", dec, above - dec, L.c(), R.c());
            above = dec; first = false;
        }
        prt("\n                        python3  ../ezRA/ezDec.py  a180p40\n");
    }
    whiteGrid(a, 90.);
    a.cbar = true; a.cbBounds = m.levels; a.cbPad = 0.06;
    a.x0 = 180; a.x1 = -180; a.xSet = true; gLonTicks(a);
    a.ylabel = Str("Velocity Counts on Declination by Galactic Longitude\nVelocity Count Sum = ") + commas(P.cntSum);
    a.y0 = 0; a.y1 = 180; a.ySet = true; a.yTicksSet = true;
    const char* yl[7] = {"-90", "-60", "-30", "0", "30", "60", "90"}; for (int k = 0; k < 7; k++) { a.yt.push(30. * k); a.ytl.push(Str(yl[k])); }
    done(f);
}

// ---------------------------------------------------------------- velocity edges, 540 .. 560
static VD loadTxt(const Str& name, bool& ok) {
    VD r; Vec<char> buf; ok = readWholeFile(name.c(), buf); if (!ok) return r; buf.push(0);
    const char* p = buf.d;
    while (*p) {
        const char* e = p; while (*e && *e != '\n') e++;
        Str line(p, e - p); p = *e ? e + 1 : e;
        i64 h = 0; while (h < line.len() && line[h] != '#') h++; line = line.sub(0, h);
        Vec<Str> w = splitWs(line.c());
        for (i64 i = 0; i < w.n; i++) { Str t = w[i].lower(); r.push(t == "nan" || t == "-nan" ? RT_NAN : strtod(w[i].c(), nullptr)); }
    }
    return r;
}
static bool anyTrue(const VD& v) { for (i64 i = 0; i < v.n; i++) if (v[i] != 0) return true; return false; }   // NaN is True
static Str f6(double v) { if (isNan(v)) return Str("nan"); return fmt("%f", v); }
static void findEdges() {
    if (!(P.plotRange[0] <= 569 && 540 <= P.plotRange[1] && P.cntSum)) return;
    P.edgesDone = true;
    prt("\n          findVelGLonEdges ================================\n                         ezGalVelGLonEdgeLevelL = %s\n", levelListStr().c());
    VD uFile, lFile; bool ok;
    if (P.edgesUFile.len()) { uFile = loadTxt(P.edgesUFile, ok); if (!ok) fatal(Str("   Error in opening file or reading ") + P.edgesUFile + " file."); }
    prt("      no error opening %s\n      len(velGLonUEdgeFile) = %lld\n\n", P.edgesUFile.c(), uFile.n);
    if (P.edgesLFile.len()) { lFile = loadTxt(P.edgesLFile, ok); if (!ok) fatal(Str("   Error in opening file or reading ") + P.edgesLFile + " file."); }
    prt("      no error opening %s\n      len(velGLonLEdgeFile) = %lld\n", P.edgesLFile.c(), lFile.n);
    P.uEdge = VD(361, RT_NAN); P.lEdge = VD(361, RT_NAN);
    if (!P.edgesUFile.len() || !P.edgesLFile.len()) {
        prt("                         velGLonP180CountNonzero = %lld of 361\n                         velGLonP180Max  = %s\n                         velGLonP180Mean = %s\n                         velGLonP180Min  = %s\n",
            P.nonzero, pyFloat(velMax()).c(), pyFloat(velMean()).c(), pyFloat(velMin()).c());
        i64 highGLonMin = (i64)P.edgeLevel[1]; double slope = 999.;
        for (int g = 360; g >= 0; g--) {
            if (!P.cnt[g]) continue;
            i64 gLon = g - 180; i64 first = -1, last = -1;
            for (i64 f = 0; f < P.F; f++) if (P.edgeLevel[0] <= V(f, g)) { if (first < 0) first = f; last = f; }
            bool any = first > 0 || (first == 0 && last > 0);
            if (any) {
                if (0 <= gLon && gLon < highGLonMin) {
                    if (990. < slope) {
                        i64 lo = -999, hi = -999;
                        for (i64 k = 0; k < highGLonMin + 180 && k < 361; k++) if (P.cnt[k]) lo = k - 180;
                        for (i64 k = highGLonMin + 180; k < 361; k++) if (P.cnt[k]) { hi = k - 180; break; }
                        Str e = fmt("   Error: ezGalVelGLonEdgeLevelL[1] (%lld) value is invalid.\n          ezGalVelGLonEdgeLevelL = %s\n          No data is available for gLon = %lld degrees.\n\n", highGLonMin, levelListStr().c(), highGLonMin);
                        if (lo > -999) e += fmt("          Closest lower gLon with data is %lld degrees.\n", lo);
                        if (hi > -999) e += fmt("          Closest higher gLon with data is %lld degrees.\n", hi);
                        fatal(e + "          Try one of those ?");
                    }
                    P.uEdge[g] = P.edgeLevel[2] + gLon * slope;
                } else {
                    P.uEdge[g] = P.velocityBin[last];
                    if (highGLonMin == gLon) slope = (P.uEdge[highGLonMin + 180] - P.edgeLevel[2]) / (double)highGLonMin;
                }
                P.lEdge[g] = P.velocityBin[first];
            } else if (0 <= gLon && gLon < highGLonMin) P.uEdge[g] = P.edgeLevel[2] + gLon * slope;
        }
    }
    if (P.edgesUFile.len()) { P.uEdge = uFile; while (P.uEdge.n < 361) P.uEdge.push(RT_NAN); }
    if (P.edgesLFile.len()) { P.lEdge = lFile; while (P.lEdge.n < 361) P.lEdge.push(RT_NAN); }
    for (int which = 0; which < 2; which++) {
        const char* fn = which ? "ezGal540edgesLFileOut.txt" : "ezGal540edgesUFileOut.txt"; const VD& e = which ? P.lEdge : P.uEdge;
        OutFile o; if (!o.open(fn)) fatal(Str("Can not open \n ") + fn);
        o.w(Str("\n# ") + (which ? "velGLonLEdge" : "velGLonUEdge") + " values for -ezGalVelGLonEdgeLevelL  " + pyFloat(P.edgeLevel[0]) + fmt("  %lld  %lld\n", (i64)P.edgeLevel[1], (i64)P.edgeLevel[2]));
        for (int g = 0; g < 361; g++) {
            if (!(g % 10)) o.w(g < 180 ? fmt("# Galactic Longitude -%03d\n", 180 - g) : fmt("# Galactic Longitude +%03d\n", g - 180));
            o.w(f6(e[g]) + "\n");
        }
        o.w("# end of file\n"); o.close();
    }
}
static Str levelLabel() { return fmt("ezGalVelGLonEdgeLevelL = %0.3f  %lld  %lld", P.edgeLevel[0], (i64)P.edgeLevel[1], (i64)P.edgeLevel[2]); }
static bool q1Data() { for (int k = 180; k <= 270; k++) if (P.cnt[k]) return true; return false; }      // any data at longitudes 0 to 90
static void noQ1Data(Axes& a, double top, double y) {
    a.y0 = 0; a.y1 = top; a.ySet = true; const char* s[4] = {"=======================", "Warning: No data between GLon 0 and 90.", "  Can not create this plot.", "======================="};
    for (int k = 0; k < 4; k++) { PText t; t.x = 1.7; t.y = y * (1. - 0.1 * k); t.s = s[k]; a.texts.push(t); }
}
static void printQ1Max(bool last) {
    if (!q1Data()) return;
    double m = -1e300; i64 at = -1;
    for (int k = 0; k <= 90; k++) { double v = P.uEdge[180 + k]; if (!isNan(v) && v > m) m = v; }
    for (int k = 0; k <= 90; k++) if (P.uEdge[180 + k] == m) { at = k; if (!last) break; }
    if (last) at = -1, [&] { for (int k = 0; k <= 90; k++) if (P.uEdge[180 + k] == m) { at = k; break; } }();
    prt("                         velGLonUEdgeQ1Max = %s at glon = %lld\n", pyFloat(m).c(), at);
}
static void plot540() {
    P.plotCountdown--;
    if (!(inRange(540) && P.cntSum)) return;
    Str name = fmt("ezGal540velGLonEdgesB_%0.4f.png", P.edgeLevel[0]); announce(name);
    Figure* f = newFig(name); Axes& a = f->ax;
    PMesh m = velMesh(); a.meshes.push(m); a.order.push(0);
    whiteGrid(a, 0.);
    a.cbar = true; a.cbBounds = m.levels; a.cbPad = 0.06;
    a.x0 = 180; a.x1 = -180; a.xSet = true; gLonTicks(a);
    a.y0 = -P.vSpanMax; a.y1 = P.vSpanMax; a.ySet = true;
    a.lines.push(dotsLine(gLonX(), P.uEdge, "r")); a.lines.push(dotsLine(gLonX(), P.lEdge, "b"));
    a.ylabel = Str("Velocity Edges: Upper (Red) and Lower (Blue) (km/s)\n") + levelLabel();
    printQ1Max(true);
    done(f);
}
static void plot541() {
    P.plotCountdown--;
    if (!(inRange(541) && P.edgesDone && anyTrue(P.uEdge))) return;
    Str name = fmt("ezGal541velGLonEdges_%0.4f.png", P.edgeLevel[0]); announce(name);
    Figure* f = newFig(name); Axes& a = f->ax; RGB k{0, 0, 0};
    a.axl.push(PAxLine{true, 0., k, ptPx(0.5)}); a.axl.push(PAxLine{false, 90., k, ptPx(0.5)}); a.axl.push(PAxLine{false, 0., k, ptPx(0.5)}); a.axl.push(PAxLine{false, -90., k, ptPx(0.5)});
    a.lines.push(dotsLine(gLonX(), P.uEdge, "r")); a.lines.push(dotsLine(gLonX(), P.lEdge, "b"));
    a.x0 = 180; a.x1 = -180; a.xSet = true; gLonTicks(a);
    a.ylabel = Str("Velocity Upper Edge (Red) and Lower Edge (Blue)  (km/s)\n") + levelLabel();
    a.y0 = -270; a.y1 = 270; a.ySet = true;
    printQ1Max(true);
    done(f);
}
static PText axText(double x, double y, const Str& s, int ha = 0, int font = 0) { PText t; t.x = x; t.y = y; t.s = s; t.axesCoords = true; t.ha = ha; t.font = font; return t; }
static void plot550() {
    P.plotCountdown--;
    if (!(inRange(550) && P.edgesDone && anyTrue(P.uEdge))) return;
    Str name = fmt("ezGal550galRot_%0.4f.png", P.edgeLevel[0]); announce(name);
    VD vmaxKm(91), rKpc(91);
    for (int k = 0; k <= 90; k++) {
        double s = sin(k * PI_ / 180.); vmaxKm[k] = P.uEdge[180 + k] + 220 * s;
        rKpc[k] = ((26000. * 9.46e12) * 220. * s / (220. * s + P.uEdge[180 + k])) / 3.0857e16;
    }
    prt("                         galGasRadiusKpc.max() = %s\n", pyFloat(vmax(rKpc)).c());
    Figure* f = newFig(name); Axes& a = f->ax; a.grid = P.dispGrid != 0;
    a.lines.push(dotsLine(rKpc, vmaxKm, "g"));
    a.xlabel = "Gas Radius from Galactic Center (kiloparsecs)  (Sun = 8 kpc)"; a.x0 = -0.2; a.x1 = 8.5; a.xSet = true;
    a.ylabel = Str("Gas Max Velocity around Galactic Center (km/s)\n") + levelLabel();
    a.texts.push(axText(0.02, 0.95, "( wikipedia.org/wiki/Sun says \"about 220 km/s\" )"));
    double m = -1e300; for (int k = 0; k <= 90; k++) if (!isNan(vmaxKm[k])) m = rmax(m, vmaxKm[k]);
    if (!q1Data()) { noQ1Data(a, 300., 200.); done(f); return; }
    a.y0 = 0; a.y1 = 1.1 * m; a.ySet = true;
    printQ1Max(false);
    i64 at = 0; for (int k = 0; k <= 90; k++) if (vmaxKm[k] == m) { at = k; break; }
    prt("                         galGasVelMaxKmQ1Max = %s at glon = %lld\n", pyFloat(m).c(), at);
    a.texts.push(axText(0.02, 0.89, fmt("maximum = %lld = %lld%%", (i64)m, (i64)(100. * m / 220))));
    done(f);
}
static void plot559() {
    P.plotCountdown--;
    if (!inRange(559)) return;
    Str name("ezGal559planetRot.png"); announce(name);
    const char* nm[9] = {"Mercury", "Venus", "Earth", "Mars", "Jupiter", "Saturn", "Uranus", "Neptune", "Pluto"};
    double au[9] = {0.39, 0.72, 1., 1.52, 5.2, 9.54, 19.19, 30.07, 39.42}, yr[9] = {0.24, 0.62, 1., 1.88, 11.86, 29.45, 84.02, 164.79, 247.9};
    Figure* f = newFig(name); Axes& a = f->ax;
    PLine L; L.c = RGB{0, 0, 1}; L.lw = ptPx(1.5); L.marker = 1; L.ms = ptPx(7);
    for (int i = 0; i < 9; i++) { double v = au[i] * 1.495978707e8 * 2 * PI_ / (yr[i] * 365.25 * 24 * 60 * 60); L.x.push(au[i]); L.y.push(v); PText t; t.x = au[i] + 1; t.y = v; t.s = nm[i]; t.font = 4; a.texts.push(t); }
    a.lines.push(L);
    a.xlabel = "Radius from Sun (AU)"; a.x0 = -1.; a.x1 = 45.; a.xSet = true; a.ylabel = "Velocity around Sun (km/sec)";
    a.texts.push(axText(0.95, 0.95, "( wikipedia.org/wiki/Planet#Solar_System )", 2)); a.texts.push(axText(0.52, 0.75, "\"Keplerian Rotation\""));
    done(f);
}
static void plot560() {
    P.plotCountdown--;
    if (!(inRange(560) && P.edgesDone && anyTrue(P.uEdge))) return;
    Str name = fmt("ezGal560galMass_%0.4f.png", P.edgeLevel[0]); announce(name);
    VD rKpc(91), mass(91);
    for (int k = 0; k <= 90; k++) {
        double s = sin(k * PI_ / 180.), vKm = P.uEdge[180 + k] + 220 * s;
        double rKm = (26000. * 9.46e12) * 220. * s / 220. * s + vKm;   // as written in ezGal261226a.py
        rKpc[k] = rKm / 3.0857e16;
        double vM = vKm * 1e3, rM = rKm * 1e3; mass[k] = vM * vM * rM / 6.6743e-11 / 1.98e30;
    }
    bool ok = false; for (int k = 0; k <= 90; k++) ok = ok || !isNan(P.uEdge[180 + k]);
    if (ok) prt("                         galGasRadiusKpc.max() = %s\n", pyFloat(vmax(rKpc)).c());
    double m = -1e300; i64 at = 0; for (int k = 0; k <= 90; k++) if (!isNan(mass[k]) && mass[k] > m) m = mass[k];
    for (int k = 0; k <= 90; k++) if (mass[k] == m) { at = k; break; }
    if (ok) prt("                         np.nanmax(galMassKg) = %s kg\n                         np.nanmax(galMassKg) / 1.98e30 = %.4g solar masses\n", pyFloat(m * 1.98e30).c(), m);
    Figure* f = newFig(name); Axes& a = f->ax; a.grid = P.dispGrid != 0;
    if (ok) a.lines.push(dotsLine(rKpc, mass, "b"));
    a.xlabel = "Radius from Galactic Center (kiloparsecs)  (Sun = 8 kpc)"; a.x0 = -0.2; a.x1 = 8.5; a.xSet = true;
    a.ylabel = Str("Enclosed Mass (Solar Masses)\n") + levelLabel();
    a.texts.push(axText(0.02, 0.95, "( wikipedia.org/wiki/Milky_Way says 1.15e+12 )")); a.texts.push(axText(0.02, 0.89, "( Sofue 2017 says 1e+11 )"));
    if (ok) { a.y0 = 0; a.y1 = 1.1 * m; a.ySet = true; printQ1Max(false); } else noQ1Data(a, 3.6e11, 2.0e11);
    if (ok) prt("                         galMassSolarMassesQ1Max = %s at glon = %lld\n", pyFloat(m).c(), at);
    Str ms = fmt("%0.2e", m); if (ok) a.texts.push(axText(0.02, 0.83, Str("measured maximum = ") + ms)); a.texts.push(axText(0.02, 0.77, "the mass beyond Sun radius is not measured"));
    a.texts.push(axText(0.98, 0.15, "( wikipedia.org/wiki/Milky_Way says", 2)); a.texts.push(axText(0.97, 0.09, "(about 90%) ... of the Milky Way", 2)); a.texts.push(axText(0.99, 0.03, "is invisible ... termed \"dark matter\" )", 2));
    done(f);
}

// ---------------------------------------------------------------- 570, 580 galactic arms
static void plot570() {
    P.plotCountdown--;
    if (!(inRange(570) && P.cntSum)) return;
    Str name("ezGal570galArmsSun.png"); announce(name);
    const double Rs = 26000. * 9.46e12, Rs2 = Rs * Rs, lim = Rs * 3.;
    PolarFig f; f.name = name; f.title = P.titleS; f.rorigin = 0; f.rmax = lim; f.zeroNorth = true; f.face = RGB{0, 0, 0};
    double lastMin = 0, lastMax = 0;
    for (int gd = 0; gd < 241; gd++) {
        int g = gd + 180; if (g >= 360) g -= 360;
        if (P.cnt[g] <= 0) continue;
        double gr = gd * 0.01745329251, sg = sin(gr), cg = cos(gr);
        for (int root = 0; root < 2; root++) {
            PolarScatter s; s.diam = ptPx(1.0 + 1.5); s.alpha = 0.75; double mn = 1e300, mx = -1e300; bool any = false;
            for (i64 k = 0; k < P.F; k++) {
                double rv = Rs * 220. * sin(gr) / (220. * sin(gr) + P.velocityBin[k]);
                if (lim < rv || rv < -lim || rv < 0.) rv = RT_NAN;
                double a12 = rv * rv - Rs2 * sg * sg; if (a12 < 0.) a12 = RT_NAN;
                double pr = (root ? -sqrt(a12) : sqrt(a12)) + Rs * cg; if (pr < 0.) pr = RT_NAN;
                s.th.push(gr); s.r.push(pr); s.c.push(V(k, g));
                if (!isNan(pr)) { mn = rmin(mn, V(k, g)); mx = rmax(mx, V(k, g)); any = true; }
            }
            if (any) { s.vmin = mn; s.vmax = mx; lastMin = mn; lastMax = mx; } else { s.vmin = 0; s.vmax = 0; lastMin = 0; lastMax = 0; }
            f.sc.push(s);
        }
    }
    f.cbMin = lastMin; f.cbMax = lastMax; f.cbAlpha = 0.75;
    if (!(f.cbMax > f.cbMin)) { if (f.cbMin == 0) { f.cbMin = -0.1; f.cbMax = 0.1; } else { double d = 0.1 * fabs(f.cbMin); f.cbMin -= d; f.cbMax += d; } }
    auto dot = [&](double r, RGB c, double s, double al) { PolarScatter p; p.th.push(0.); p.r.push(r); p.col = c; p.diam = ptPx(sqrt(s) + 1.5); p.alpha = al; f.sc.push(p); };
    dot(0., RGB{0, 0, 0}, 120, 0.75); dot(0., RGB{1, 1, 0}, 100, 1.); dot(Rs, RGB{0, 0, 0}, 120, 0.75); dot(Rs, rgb255(0, 128, 0), 100, 1.);
    f.rgrids.push(lim);
    double td[4] = {0, 90, 180, 270}; const char* tl[4] = {"0", "90", "                               180 and -180 Galactic Longitude", "-90"}; for (int k = 0; k < 4; k++) { f.thetaDeg.push(td[k]); f.thetaLbl.push(Str(tl[k])); }
    double rq = lim * 1.4; RGB red{1, 0, 0};
    f.texts.push(PolarText{0.9, rq, Str("Quadrant 1"), red, 0, 1}); f.texts.push(PolarText{2.25, rq, Str("Quadrant 2"), red, 0, 1});
    f.texts.push(PolarText{-2.25, rq, Str("Quadrant 3"), red, 2, 1}); f.texts.push(PolarText{-0.9, rq, Str("Quadrant 4"), red, 2, 1});
    f.ylabel = "Possible Galactic Atomic Hydrogen\n\nSun = Yellow Dot, Galactic Center = Green Dot\n\n";
    renderPolarFig(f);
}
static void plot580() {
    P.plotCountdown--;
    if (!(inRange(580) && P.cntSum)) return;
    Str name("ezGal580galArmsGC.png"); announce(name);
    const double Rs = 26000. * 9.46e12, Rs2 = Rs * Rs, RsKpc = Rs * 3.24078e-17, lim = Rs * 4.;
    prt("                         galSunRadiusKpc = %s\n", pyFloat(RsKpc).c());
    VD x, y, z; double vmn = velMin();
    for (int gd = -1; gd <= 241; gd++) {
        int g = gd + 180; if (g >= 360) g -= 360;
        double gr = gd * 0.01745329251, cg = cos(gr), sg = sin(gr);
        if (-1 < gd && gd < 241) {
            if (P.cnt[g] <= 0) continue;
            double top = -1e300; for (i64 k = 0; k < P.F; k++) top = rmax(top, V(k, g));
            for (int root = 0; root < 2; root++) for (i64 k = 0; k < P.F; k++) {
                double rv = Rs * 220. * sin(gr) / (220. * sin(gr) + P.velocityBin[k]);
                if (lim < rv || rv < -lim || rv < 0.) continue;
                double a12 = rv * rv - Rs2 * sg * sg; if (a12 < 0. || isNan(a12)) continue;
                double pr = ((root ? -sqrt(a12) : sqrt(a12)) + Rs * cg) * 3.24078e-17; if (pr < 0. || isNan(pr)) continue;
                x.push(-pr * sg); y.push(-pr * -cg - RsKpc); z.push(root ? V(k, g) : V(k, g) / top);      // as ezGal261226a.py: only the first of the two distances is divided
            }
        } else {
            for (int k = 0; k < 371; k++) { double pr = 37. * k / 370.; x.push(-pr * sg); y.push(-pr * -cg - RsKpc); z.push(vmn); }
        }
    }
    // griddata linear onto xi = linspace(-20, 20, 401), yi = linspace(20, -20, 401): lattice index = (x+20)*10, (20-y)*10
    VD lx(x.n), ly(y.n); for (i64 i = 0; i < x.n; i++) { lx[i] = (x[i] + 20.) * 10.; ly[i] = (20. - y[i]) * 10.; }
    VD zi = griddataLinearLattice(lx, ly, z, 0., 0., 401, 401);
    Figure* f = newFig(name); Axes& a = f->ax; a.face = RGB{0, 0, 0}; a.faceSet = true;
    PImage im; im.nx = 401; im.ny = 401; im.v = zi; im.x0 = -0.5; im.x1 = 400.5; im.y0 = -0.5; im.y1 = 400.5;
    double mn = 1e300, mx = -1e300; for (i64 i = 0; i < zi.n; i++) if (!isNan(zi[i])) { mn = rmin(mn, zi[i]); mx = rmax(mx, zi[i]); }
    im.vmin = mn; im.vmax = mx; a.images.push(im);
    a.cbar = true; a.cbMin = mn; a.cbMax = mx; a.cbLevels = 0; a.cbPad = 0.1;
    a.x0 = -0.5; a.x1 = 400.5; a.xSet = true; a.y0 = 400.5; a.y1 = -0.5; a.ySet = true;
    auto dot = [&](double xx, double yy, RGB c, double s) { PScatter p; p.x.push(xx); p.y.push(yy); p.col = c; p.marker = 1; p.size = ptPx(sqrt(s) + 1.5); a.scat.push(p); a.order.push((int)(-a.scat.n)); };
    dot(200., 200., RGB{0, 0, 0}, 120); dot(200., 200., rgb255(0, 128, 0), 100); dot(200., RsKpc * 10. + 200., RGB{0, 0, 0}, 120); dot(200., RsKpc * 10. + 200., RGB{1, 1, 0}, 100);
    const char* lab[9] = {"-20", "-15", "-10", "-5", "0", "5", "10", "15", "20"};
    a.xTicksSet = true; a.yTicksSet = true; for (int k = 0; k < 9; k++) { a.xt.push(50. * k); a.xtl.push(Str(lab[k])); a.yt.push(400. - 50. * k); a.ytl.push(Str(lab[k])); }
    a.xlabel = "Distance (kiloparsecs)"; a.ylabel = "Possible Galactic Atomic Hydrogen\n\nGalactic Center = Green Dot, Sun = Yellow Dot";
    done(f);
}

// ---------------------------------------------------------------- 601 .. 605 spectra grids, 610 .. 614 cascades, 710
static void renderGrid(const Str& name, int rows, int cols, Vec<Axes>& axs, const Str& sup) {
    fontInit();
    static Canvas cv; const double W = 3000, H = 1800; cv.init((int)(W + 2 * ORGX), (int)(H + 2 * ORGY));
    double L = ORGX + 0.125 * W, Rr = ORGX + 0.9 * W, T = ORGY + 0.12 * H, B = ORGY + 0.89 * H;
    double cw = (Rr - L) / (cols + (cols - 1) * 0.2), ch = (B - T) / (rows + (rows - 1) * 0.2);
    for (i64 i = 0; i < axs.n; i++) {
        int r = (int)(i / cols), c = (int)(i % cols);
        Rect R{L + c * cw * 1.2, T + r * ch * 1.2, L + c * cw * 1.2 + cw, T + r * ch * 1.2 + ch};
        renderAxes(cv, axs[i], R);
    }
    drawText(cv, ORGX + 0.5 * W, ORGY + 0.02 * H, sup, 1, RGB{0, 0, 0}, 0, 1, 0, 1);
    finishCanvas(cv, name);
}
static Axes spectrumCell(int g, double yLo, double yHi) {
    Axes a;
    if (P.cnt[g]) {
        PLine L; L.x = P.velocityBin; L.y = VD(P.F); for (i64 k = 0; k < P.F; k++) L.y[k] = V(k, g); L.c = colorByName("C0"); L.lw = ptPx(0.5); a.lines.push(L);
        a.x0 = -P.vSpanMax; a.x1 = P.vSpanMax; a.xSet = true; a.y0 = yLo; a.y1 = yHi; a.ySet = true;
    } else { a.x0 = -0.055; a.x1 = 0.055; a.xSet = true; a.y0 = 0; a.y1 = 1; a.ySet = true; }
    a.xTicksSet = true; a.yTicksSet = true;
    a.axl.push(PAxLine{false, 0., RGB{0, 0, 1}, ptPx(0.5)});
    a.texts.push(axText(0.02, 0.85, "gLon", 0, 3)); a.texts.push(axText(0.99, 0.85, gLonDegS(g), 2, 3));
    return a;
}
static void spectraStats(double& yLo, double& yHi) {
    prt("                         velGLonP180CountNonzero = %lld of 361\n", P.nonzero);
    double mx = velMax(); i64 gAt = 0;
    { bool found = false; for (int g = 0; g < 361 && !found; g++) for (i64 f = 0; f < P.F; f++) if (V(f, g) == mx) { gAt = g; found = true; break; } }
    prt("                         gLon of maximum spectrum value = %lld\n", gAt - 180);
    yHi = 1.01 * mx; yLo = 0.99 * velMin();
    prt("                         yLimMax = %s\n                         yLimMin = %s\n", pyFloat(yHi).c(), pyFloat(yLo).c());
}
static void plot60X() {
    if (!(P.plotRange[0] <= 604 && 601 <= P.plotRange[1] && P.cntSum)) return;
    double yLo, yHi; spectraStats(yLo, yHi);
    for (int q = 1; q <= 4; q++) {
        int num = 600 + q; P.plotCountdown--;
        if (!inRange(num)) continue;
        Str name = fmt("ezGal%dgLonSpectra.png", num); announce(name, " ============");
        int start = (int[]){-1, 180, 270, 0, 90}[q];
        Vec<Axes> axs; for (int i = 0; i < 90; i++) axs.push(spectrumCell(start + i, yLo, yHi));
        renderGrid(name, 9, 10, axs, P.titleS + "\nAverage " + P.antXTVTName + " Velocity Spectra for" + fmt(" Galactic Longitudes (Galactic Quadrant %d)", q));
    }
}
static void plot605() {
    if (!(inRange(605) && P.cntSum)) return;
    double yLo, yHi; spectraStats(yLo, yHi);
    P.plotCountdown--;
    Str name("ezGal605gLonSpectra.png"); announce(name, " ============");
    Vec<Axes> axs; for (int i = 0; i < 60; i++) { int g = 184 + 4 * i; if (360 < g) g -= 360; axs.push(spectrumCell(g, yLo, yHi)); }
    renderGrid(name, 6, 10, axs, P.titleS + "\nAverage " + P.antXTVTName + " Spectra for Galactic Longitudes 4 to 240");
}
struct Cascade { Vec<VD> ys; double gain; };
static void drawCascade(Canvas& cv, Axes& a, Rect R, void* arg) {
    Cascade* c = (Cascade*)arg; double W = R.r - R.l, Hh = R.b - R.t;
    auto X = [&](double v) { return R.l + (v - a.x0) / (a.x1 - a.x0) * W; };
    auto Y = [&](double v) { return R.b - (v - a.y0) / (a.y1 - a.y0) * Hh; };
    int cl = (int)floor(R.l), ct = (int)floor(R.t), cr = (int)ceil(R.r), cb = (int)ceil(R.b);
    const VD& xb = P.velocityBin; i64 n = xb.n; double depth = 100 * c->gain;
    for (i64 t = 0; t < c->ys.n; t++) {
        const VD& y = c->ys[t];
        for (i64 k = 0; k + 1 < n; k++) cv.segMask(X(xb[k]), Y(y[k]), X(xb[k + 1]), Y(y[k + 1]), ptPx(0.5));
        cv.flushMask(RGB{0, 0, 0}, cl, ct, cr, cb);
        // fill_between(y, y - 100*gain) in white, column by column
        double px0 = X(xb[0]), px1 = X(xb[n - 1]); if (px1 < px0) rswap(px0, px1);
        for (int px = rmax(cl, (int)floor(px0)); px < rmin(cr, (int)ceil(px1)); px++) {
            double xc = a.x0 + (px + 0.5 - R.l) / W * (a.x1 - a.x0);
            double fi = (xc - xb[0]) / (xb[n - 1] - xb[0]) * (n - 1); if (fi < 0 || fi > n - 1) continue;
            i64 k = rmin<i64>((i64)fi, n - 2); double tt = fi - k; double yv = y[k] * (1 - tt) + y[k + 1] * tt;
            double ytop = Y(yv), ybot = Y(yv - depth); if (ybot < ytop) rswap(ytop, ybot);
            ytop = rmax(ytop, (double)ct); ybot = rmin(ybot, (double)cb);
            for (int py = (int)floor(ytop); py < (int)ceil(ybot); py++) { double cov = rmin(py + 1.0, ybot) - rmax((double)py, ytop); if (cov > 0) cv.blend(px, py, RGB{1, 1, 1}, (float)cov); }
        }
    }
}
static void plot61X() {
    if (!(P.plotRange[0] <= 614 && 610 <= P.plotRange[1] && P.cntSum)) return;
    double yLo, yHi; spectraStats(yLo, yHi); double vmx = velMax();
    for (int q = 0; q < 5; q++) {
        int num = 610 + q; P.plotCountdown--;
        if (!inRange(num)) continue;
        Str name = fmt("ezGal%dgLonSpectraCascade.png", num); announce(name, " ============");
        int start = (int[]){180, 180, 270, 0, 90}[q], stop = (int[]){539, 269, 359, 89, 179}[q], qty = (int[]){360, 90, 90, 90, 90}[q];
        double yMax = (double)(int[]){179, 89, 179, -91, -1}[q];
        Cascade c; c.gain = P.gain61X / vmx;
        for (int i = 0; i < qty; i++) {
            int g = stop - i; VD y(P.F);
            for (i64 k = 0; k < P.F; k++) y[k] = q ? (V(k, g) * c.gain - c.gain) + (g - 180.) : (V(k, g - 180) * c.gain - c.gain) + (g - 360.);
            for (i64 k = 0; k < P.F; k++) yMax = rmax(yMax, y[k]);
            c.ys.push(y);
        }
        Figure* f = newFig(name); Axes& a = f->ax; a.custom = drawCascade; a.customArg = &c;
        a.xlabel = "Velocity (km/s)"; a.x0 = -P.vSpanMax; a.x1 = P.vSpanMax; a.xSet = true;
        if (q) { a.ylabel = fmt("Galactic Quadrant %d", q); a.y0 = start - 182; a.y1 = yMax + 2; }
        else { a.ylabel = "Galactic Longitudes   (-180 thru +179 degrees)"; a.y0 = -186; a.y1 = yMax + 6; }
        a.ySet = true;
        done(f);
    }
}
static void plot710() {
    if (!(inRange(710) && P.cntSum)) return;
    prt("                         velGLonP180CountNonzero = %lld of 361\n", P.nonzero);
    P.plotCountdown = P.nonzero;
    double yLo = 0.95 * velMin(), yHi = 1.05 * velMax();
    prt("                         yLimMin = %s\n                         yLimMax = %s\n", pyFloat(yLo).c(), pyFloat(yHi).c());
    for (int g = 0; g < 361; g++) {
        if (!P.cnt[g]) continue;
        Str name = fmt("ezGal710gLonDegP180_%03dByFreqBinAvg.png", g); announce(name, " ============");
        prt("                         gLonP180 = %d\n                         gLonP180 - 180 = %d\n                         velGLonP180Count[gLonP180] = %lld\n", g, g - 180, P.cnt[g]);
        P.plotCountdown--;
        Figure* f = newFig(name); Axes& a = f->ax; a.grid = P.dispGrid != 0;
        PLine L; L.x = P.velocityBin; L.y = VD(P.F); for (i64 k = 0; k < P.F; k++) L.y[k] = V(k, g); L.c = colorByName("C0"); L.lw = ptPx(1.5); a.lines.push(L);
        a.xlabel = "Velocity (km/s)"; a.x0 = -P.vSpanMax; a.x1 = P.vSpanMax; a.xSet = true; a.y0 = yLo; a.y1 = yHi; a.ySet = true;
        a.ylabel = P.antXTVTName + " Average Velocity Spectrum\n\nGalactic Longitude = " + gLonDegS(g) + " degrees";
        done(f);
    }
}

// ---------------------------------------------------------------- main
static int appMain(Vec<Str>& args, const Str& progPath) {
    double startTime = wallSeconds();
    outln("\n         For help, run\n            ezGal -help\n\n=================================================");
    { Str c = ctimeStr(); outln(Str(" Local time = ") + c); }
    outln(Str(" programRevision = ") + PROGRAM_REVISION + "\n");
    arguments(args, progPath);
    outln(Str(" This C++ command = ") + P.commandString);
    if (P.threads > 0) g_maxThreads = (int)P.threads;
    readDataDir();
    plotPrep();
    plot510(); plot511(); plot519(); plotAvgMax(516, false); plotAvgMax(517, true);
    plotPolar(520); plotPolar(521); plotPolar(529);
    plot530();
    findEdges(); plot540(); plot541(); plot550(); plot559(); plot560();
    plot570(); plot580();
    plot60X(); plot605(); plot61X();
    plot710();
    saveJoinAll();
    prt("\n ezGalVelGLonEdgeLevelL = %s\n ezGalPlotRangeL = [%lld, %lld]\n", levelListStr().c(), P.plotRange[0], P.plotRange[1]);
    double el = wallSeconds() - startTime;
    Str O = Str("\n That C++ command\n   ") + P.commandString + "\n";
    O += fmt(" took %lld seconds = %1.1f minutes\n", (i64)el, (double)(i64)el / 60.);
    { Str c = ctimeStr(); O += Str(" Now = ") + c.sub(0, c.len() - 5) + "\n"; }
    O += Str("\n programRevision = ") + PROGRAM_REVISION + "\n";
    outln(O);
    outln("\n\n\n\n\n       The Society of Amateur Radio Astronomers (SARA)\n                    radio-astronomy.org\n\n\n\n\n");
    outFlush(); return 0;
}
#include "../common/app.h"
