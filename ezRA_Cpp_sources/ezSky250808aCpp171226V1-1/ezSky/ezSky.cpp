// ezSky - C++ port of ezSky250808a.py (ezRA - Easy Radio Astronomy, Ted Cline, https://github.com/tedcline/ezRA)
// V1-1 171226: ezSky410 sinusoidal map fixed (data tracks and sky border were drawn in the wrong place).
// Port by Andrew Thornett.  Reads ezCon .ezb condensed data files and makes the ezSky sky map .png plots.
#include "../common/rt.h"
#include "../common/deflate.h"
#include "../common/inflate.h"
#include "../common/plot.h"
#include "../common/astro.h"
#include "../common/sky.h"
#include "../common/npfmt.h"
#include "skybg_data.h"

#ifndef APP_TAG
#define APP_TAG "ezSky250808aCpp171226V1-1"
#endif
#define APP_EXE_NAME APP_TAG ".exe"
static const char* PROGRAM_NAME = "ezSky250808a.py";               // as in the plot titles of the Python program
static const char* PROGRAM_REVISION = APP_TAG " (C++ port of ezSky250808a.py)";

// ---------------------------------------------------------------- settings and data
struct GP {
    Str obsName;
    double raH = -999., decDeg = -999., addRaH = 0., addDecDeg = 0.;
    i64 input = 14, dispGrid = 0; double voGain = 50.; i64 halfTallDec = 3;
    i64 csv400 = 0, csv500 = 0, csv520 = 0; double ballCsv = -999.;
    double gLatCenter = 0., gLatNear = 0., gLonCenter = 0., gLonNear = 0.;
    VD raDecNearNear;
    Vec<Str> maskOutName; VD maskOutNS;          // ezSkyMaskOutL = [name, north, south]
    Vec<Str> maskInL; double maskValue = -999.;
    double xyLim[7] = {999., 999., 999., 999., 999., 999., 0.};
    i64 plotRange[2] = {0, 9999};
    i64 threads = 0;
    Str commandString, cmdDirectoryS, fileNameLast, titleS, inputS;
    i64 plotCountdown = 31;
    // data
    VD raH_, decDeg_, gLatDeg, gLonDeg, azDeg, elDeg, power, fileIndex; i64 antLen = 0, antLenM1 = 0;
    // RaDec half-degree grid (ezSkyGridRadec)
    bool radecDone = false; VD radecCount, radecPower, raHalfDeg, decHalfDeg;
    // RaDec boxes (ezSkyGridRadecBox)
    bool radecBoxDone = false; VD radecCountBox, radecPowerBox, radecRaBox, radecDecBox;
    double raDegPerBox = 0, decDegPerBox = 0, raDegMinMax[2] = {999., 999.}, decDegMinMax[2] = {999., 999.};
    // Galactic grid
    bool galDone = false; VD galacticPower, galacticGLatHalfDeg, galacticGLonHalfDeg;
    Vec<char> maskGalactic;                      // 361 x 721, empty when no mask
    bool galBoxDone = false; VD galacticPowerBox, gLatBox, gLonBox;
    double gLonDegPerBox = 0, gLatDegPerBox = 0, gLonDegMinMax[2] = {999., 999.}, gLatDegMinMax[2] = {999., 999.};
    // cached x ticks of the sample plots
    bool ticksValid = false; VD xtLoc; Vec<Str> xtLab;
};
static GP P;
static PRGB g_bg; static Vec<u8> g_bgPixels;
static const char* COLCOLOR[20] = {"green", "green", "green", "green", "green", "green", "green", "black", "black", "violet",
                                   "blue", "blue", "violet", "violet", "red", "red", "orange", "orange", "green", "green"};
static const double RATIOX = 1624.0 / 720.0, RATIOY = 812.0 / 360.0;

static void fatal(const Str& msg) {
    saveJoinAll();
    out("\n\n\n\n\n ========== FATAL ERROR:  "); outln(msg); outln("\n\n\n\n"); outFlush(); exit(1);
}

static void printUsage() {
    const char* L[] = {
        "", "", "##############################################################################################", "", "USAGE:",
        "  Windows:   " APP_TAG ".exe [optional arguments] radioDataFileDirectories",
        "  Linux:     ./" APP_TAG "    [optional arguments] radioDataFileDirectories", "",
        "  Easy Radio Astronomy (ezRA) ezSky Sky Mapper program,",
        "  to read ezCon format .ezb condensed data text file(s),",
        "  and optionally create .png plot files.",
        "  (C++ version of ezSky250808a.py: same arguments, no Python needed)", "",
        "  BETA software by an amateur (Andrew Thornett): no guarantees, no liability, use at your own risk.",
        "  Please report problems to contact@astronomy.me.uk", "",
        "  \"radioDataFileDirectories\" may be one or more .ezb condensed data text files:",
        "         ezSky  bigDish220320_05.ezb",
        "         ezSky  bigDish220320_05.ezb bigDish220321_00.ezb",
        "  \"radioDataFileDirectories\" may be one or more directories:",
        "         ezSky  .",
        "         ezSky  bigDish2203",
        "         ezSky  bigDish2203 bigDish2204",
        "  \"radioDataFileDirectories\" may be a mix of .ezb condensed data text files and directories", "",
        "  Arguments and \"radioDataFileDirectories\" may be in any mixed order.", "",
        "  Arguments are read first from inside the ezSky program,",
        "  then in order from the ezDefaults.txt in the ezSky program's directory,",
        "  then in order from the ezDefaults.txt in current directory,",
        "  then in order from the command line.  For duplicates, last read wins.", "",
        "DESCRIPTION:", "",
        "  ezSky -help               (print this help)",
        "  ezSky -h                  (print this help)", "",
        "    -ezRAObsName         bigDish   (observatory name for plot titles)", "",
        "    -ezSkyInput          18        (choose input .ezb data column)", "",
        "    -ezSkyRAH            2.4       (force Right Ascension (hours))",
        "    -ezSkyDecDeg         14.3      (force Declination     (degrees))",
        "    -ezSkyAddRAH         9.4       (add to data file's Right Ascension (hours))",
        "    -ezSkyAddDecDeg      -2.6      (add to data file's Declination     (degrees))", "",
        "    -ezSkyDispGrid       1         (turn on graphical display plot grids)",
        "    -ezSkyVOGain         100       (vertical offset gain  of ezSky200RBPVO_  plot traces)", "",
        "    -ezSkyHalfTallDec    9         (almost half height of ezSky301RBPT_  plot traces (in halfDegrees))", "",
        "    -ezSkyMaskOutL       ezSkyMaskBigDish_-49.7_-90    -49.7    -90.0",
        "         (Radio sky mask input for ezSky plots,",
        "          from declination -49.6 to -90 degrees to create radio sky mask.",
        "          Northern hemisphere: south horizon declination = latitude - 90.",
        "          Written to file \"ezSkyMaskBigDish_-49.7_-90.npz\".)", "",
        "    -ezSkyMaskIn         ezSkyMaskBigDish_-49.7_-90.npz", "",
        "    -ezSkyMaskValue      1   (ezSkyMask value (default -999. for nan, -998. for np.nanmin()))", "",
        "    -ezSky400Csv         1   (create CSV file of ezSky400 for 3d plots with rinearn.com/en-us/graph3d)",
        "    -ezSky500Csv         1   (create CSV file of ezSky500 for 3d plots with rinearn.com/en-us/graph3d)",
        "    -ezSky520Csv         1   (create CSV file of ezSky520 for 3d plots with rinearn.com/en-us/graph3d)",
        "    -ezSkyBallCsv        7.1 (create CSV files for ezSky400 ezSky500 ball 4d plots with RinearnGraph3D)", "",
        "    -ezSkyGalCrossingGLatCenter   1.0",
        "         (defines center of Galactic crossing  in Galactic Latitude degrees)",
        "    -ezSkyGalCrossingGLatNear     3.0",
        "         (defines \"close to Galactic crossing\" in Galactic Latitude degrees)", "",
        "    -ezSkyGalCrossingGLonCenter   71.0",
        "         (defines center of Galactic crossing  in Galactic Longitude degrees)",
        "    -ezSkyGalCrossingGLonNear     2.0",
        "         (defines \"close to Galactic crossing\" in Galactic Longitude degrees)", "",
        "    -ezSkyRaDecNearNearL       0.8  41.3  0.1  0.2",
        "         (filter to only RaDec span 0.8 +/-0.1 hours, 41.3 +/-0.2 degrees)", "",
        "    -ezSkyPlotRangeL     0  300    (save only this range of ezSky plots to file, to save time)", "",
        "    -ezSkyXYLimL controls the zoomed interpolated ezSky405 plot",
        "    -ezSkyXYLimL     999  999     999  999     999 999      0",
        "         (also plot into minimum-sized sky boxes,",
        "          with X and Y used limits,",
        "          with no data dots (size 0))",
        "    -ezSkyXYLimL     0.04 .05     999  999     999 999      0",
        "         (also plot into 0.04 by 0.05  sky boxes (RaDec or Galactic degrees),",
        "          with X and Y used limits,",
        "          with no data dots (size 0))",
        "    -ezSkyXYLimL     999  999     12.3 14.5    67  78.95    10",
        "         (also plot into minimum-sized sky boxes,",
        "          with XMin XMax YMin YMax minimum and maximum limits (RaDec or Galactic degrees),",
        "          with data dot size of 10)",
        "    -ezSkyXYLimL     0.04 .05     12.3 14.5    67  78.95    -5",
        "         (also plot into 0.04 by 0.05  sky boxes (RaDec or Galactic degrees),",
        "          with XMin XMax YMin YMax minimum and maximum limits (RaDec or Galactic degrees),",
        "          with data connected dot size of 5)", "",
        "    -ezSkyThreads        4         (C++ only: threads writing .png files, default = CPU cores - 1)", "",
        "    -ezDefaultsFile ../bigDish.txt      (additional file of ezRA arguments)", "",
        "    -eXXXXXXXXXXXXXXzIgonoreThisWholeOneWord",
        "         (any one word starting with -eX is ignored, handy for long command line editing)", "",
        "EXAMPLES:", "",
        "  Windows:   " APP_TAG ".exe  .",
        "             " APP_TAG ".exe  .  -ezSkyInput  18  -ezSkyPlotRangeL  200  450", "",
        "  Linux:     ./" APP_TAG "  .",
        "             ./" APP_TAG "  .  -ezSkyInput  18  -ezSkyPlotRangeL  200  450", "",
        nullptr};
    for (int i = 0; L[i]; i++) outln(Str(L[i]));
    outln(Str(" programRevision = ") + PROGRAM_REVISION);
    outln("\n\n\n\n       The Society of Amateur Radio Astronomers (SARA)\n                    radio-astronomy.org\n\n\n\n\n");
    outln("##############################################################################################\n");
    outFlush(); exit(0);
}

// one option at words[i] (words[i] already without a leading '-' or '--' and lower case in k); returns words used, 0 = unknown
static int parseOption(const Str& k, Vec<Str>& w, i64 i) {
    auto need = [&](int n) { if (i + n >= w.n) fatal(Str("Missing value after -") + k); };
    auto F = [&](i64 j) { return strtod(w[j].c(), nullptr); }; auto I = [&](i64 j) { return (i64)strtoll(w[j].c(), nullptr, 10); };
    if (k == "ezraobsname") { need(1); P.obsName = w[i + 1]; return 2; }
    if (k == "ezskyrah") { need(1); P.raH = F(i + 1); return 2; }
    if (k == "ezskydecdeg") { need(1); P.decDeg = F(i + 1); return 2; }
    if (k == "ezskyaddrah") { need(1); P.addRaH = F(i + 1); return 2; }
    if (k == "ezskyadddecdeg") { need(1); P.addDecDeg = F(i + 1); return 2; }
    if (k == "ezskydispgrid") { need(1); P.dispGrid = I(i + 1); return 2; }
    if (k == "ezskyinput") { need(1); P.input = I(i + 1); return 2; }
    if (k == "ezskyvogain") { need(1); P.voGain = F(i + 1); return 2; }
    if (k == "ezsky400csv") { need(1); P.csv400 = I(i + 1); return 2; }
    if (k == "ezsky500csv") { need(1); P.csv500 = I(i + 1); return 2; }
    if (k == "ezsky520csv") { need(1); P.csv520 = I(i + 1); return 2; }
    if (k == "ezskyballcsv") { need(1); P.ballCsv = F(i + 1); return 2; }
    if (k == "ezskygalcrossingglatcenter") { need(1); P.gLatCenter = F(i + 1); return 2; }
    if (k == "ezskygalcrossingglatnear") { need(1); P.gLatNear = F(i + 1); return 2; }
    if (k == "ezskygalcrossinggloncenter") { need(1); P.gLonCenter = F(i + 1); return 2; }
    if (k == "ezskygalcrossingglonnear") { need(1); P.gLonNear = F(i + 1); return 2; }
    if (k == "ezskyradecnearnearl") { need(4); P.raDecNearNear = VD(); for (int j = 1; j <= 4; j++) P.raDecNearNear.push(F(i + j)); return 5; }
    if (k == "ezskyhalftalldec") { need(1); P.halfTallDec = I(i + 1); return 2; }
    if (k == "ezskyplotrangel") { need(2); P.plotRange[0] = I(i + 1); P.plotRange[1] = I(i + 2); return 3; }
    if (k == "ezskymaskoutl") { need(3); P.maskOutName = Vec<Str>(); P.maskOutName.push(w[i + 1]); P.maskOutNS = VD(); P.maskOutNS.push(F(i + 2)); P.maskOutNS.push(F(i + 3)); return 4; }
    if (k == "ezskymaskin") { need(1); P.maskInL.push(w[i + 1]); return 2; }
    if (k == "ezskymaskvalue") { need(1); P.maskValue = F(i + 1); return 2; }
    if (k == "ezskyxyliml") { need(7); for (int j = 0; j < 7; j++) P.xyLim[j] = F(i + 1 + j); return 8; }
    if (k == "ezskythreads") { need(1); P.threads = I(i + 1); return 2; }
    return 0;
}
static void argumentsFile(const Str& name) {
    outln(Str("\n   ezSkyArgumentsFile(") + name + ") ===============");
    Vec<char> buf; if (!readWholeFile(name.c(), buf)) return;
    outln(Str("      success opening ") + name);
    buf.push(0); const char* p = buf.d;
    while (*p) {
        const char* e = p; while (*e && *e != '\n') e++;
        Str line(p, e - p); p = *e ? e + 1 : e;
        Vec<Str> w = splitWs(line.c()); if (!w.n || w[0][0] == '#') continue;
        Str k = w[0].lower(); if (k.len() < 2 || k[0] != '-') continue;
        Str key = k.sub(1, k.len());
        if (key == "ezskythreads" || key.startsWith("ezra") || key.startsWith("ezsky")) {
            if (parseOption(key, w, 0)) continue;
            if (key.startsWith("ezsky")) fatal(Str("Defaults file ( ") + name + " )\n has this line's unrecognized first word:\n" + line);
        }
    }
}
static void argumentsCommandLine(Vec<Str>& a) {
    outln("\n   ezSkyArgumentsCommandLine ===============");
    if (a.n < 1) printUsage();
    for (i64 i = 0; i < a.n;) {
        if (!a[i].len()) { i++; continue; }
        if (a[i][0] != '-') {
            if (a[i][0] == '#') break;
            P.cmdDirectoryS += a[i] + " "; i++; continue;
        }
        Str k = a[i].sub(1, a[i].len()); if (k.len() && k[0] == '-') k = k.sub(1, k.len()); k = k.lower();
        if (k == "help" || k == "h") printUsage();
        if (k == "ezdefaultsfile") { if (i + 1 < a.n) argumentsFile(a[i + 1]); i += 2; continue; }
        if (k == "ezraobsname") { if (i + 1 < a.n) P.obsName = a[i + 1]; i += 2; continue; }
        int u = (k.startsWith("ezsky")) ? parseOption(k, a, i) : 0; if (u) { i += u; continue; }
        if (k.startsWith("ex") || k.startsWith("ezez")) { i++; continue; }
        fatal(Str("Command line has this unrecognized word:\n") + k);
    }
}
static Str pyListStr(const Vec<Str>& v) { Str s("["); for (i64 i = 0; i < v.n; i++) { if (i) s += ", "; s += Str("'") + v[i] + "'"; } return s + "]"; }
static void arguments(Vec<Str>& a, const Str& progPath) {
    P.commandString = progPath; for (i64 i = 0; i < a.n; i++) P.commandString += Str("  ") + a[i];
    argumentsFile(exeDir() + Str(PATHSEP == '\\' ? "\\" : "/") + "ezDefaults.txt");
    argumentsFile(Str("ezDefaults.txt"));
    argumentsCommandLine(a);
    if (!P.cmdDirectoryS.len()) fatal("No .ezb data files nor directories requested.");
    prt("\n   ezRAObsName = %s\n\n   ezSkyRAH       = %s\n   ezSkyDecDeg    = %s\n   ezSkyAddRAH    = %s\n   ezSkyAddDecDeg = %s\n",
        P.obsName.c(), pyFloat(P.raH).c(), pyFloat(P.decDeg).c(), pyFloat(P.addRaH).c(), pyFloat(P.addDecDeg).c());
    prt("\n   ezSkyInput  = %lld\n   ezSkyVOGain = %s\n   ezSkyHalfTallDec = %lld\n   ezSkyDispGrid    = %lld\n   ezSkyPlotRangeL  = [%lld, %lld]\n",
        P.input, pyFloat(P.voGain).c(), P.halfTallDec, P.dispGrid, P.plotRange[0], P.plotRange[1]);
    prt("   ezSky400Csv  = %lld\n   ezSky500Csv  = %lld\n   ezSky520Csv  = %lld\n   ezSkyBallCsv = %s\n", P.csv400, P.csv500, P.csv520, pyFloat(P.ballCsv).c());
    prt("\n   ezSkyGalCrossingGLatCenter = %s\n   ezSkyGalCrossingGLatNear   = %s\n   ezSkyGalCrossingGLonCenter = %s\n   ezSkyGalCrossingGLonNear   = %s\n   ezSkyRaDecNearNearL        = %s\n",
        pyFloat(P.gLatCenter).c(), pyFloat(P.gLatNear).c(), pyFloat(P.gLonCenter).c(), pyFloat(P.gLonNear).c(), pyListF(P.raDecNearNear).c());
    Str mo("[]"); if (P.maskOutName.n) mo = Str("['") + P.maskOutName[0] + "', " + pyFloat(P.maskOutNS[0]) + ", " + pyFloat(P.maskOutNS[1]) + "]";
    VD xy; for (int j = 0; j < 7; j++) xy.push(P.xyLim[j]);
    prt("\n   ezSkyMaskInL     = %s\n   ezSkyMaskOutL    = %s\n   ezSkyMaskValue   = %s\n   ezSkyXYLimL      = %s\n", pyListStr(P.maskInL).c(), mo.c(), pyFloat(P.maskValue).c(), pyListF(xy).c());
    if (P.maskOutName.n && P.maskOutNS[0] <= P.maskOutNS[1]) fatal(Str("ezSkyMaskOutL:  ") + pyFloat(P.maskOutNS[0]) + " is <= " + pyFloat(P.maskOutNS[1]));
    if (P.input < 0 || P.input > 19) fatal(fmt("ezSkyInput = %lld must be a .ezb data column number 0 through 19", P.input));
}

// ---------------------------------------------------------------- reading .ezb files
static bool nextLine(const char*& p, Vec<Str>& w) {
    while (*p) {
        const char* e = p; while (*e && *e != '\n') e++;
        Str line(p, e - p); p = *e ? e + 1 : e;
        w = splitWs(line.c()); if (w.n && w[0][0] != '#') return true;
    }
    return false;
}
static bool isAbsPath(const Str& s) { return s.len() && (s[0] == '/' || s[0] == '\\' || (s.len() > 1 && s[1] == ':')); }
static void readDataDir() {
    outln("\n   readDataDir ===============");
    bool nn = P.raDecNearNear.n >= 4; double rMin = 0, rMax = 0, dMin = 0, dMax = 0;
    if (nn) { rMin = P.raDecNearNear[0] - P.raDecNearNear[2]; rMax = P.raDecNearNear[0] + P.raDecNearNear[2]; dMin = P.raDecNearNear[1] - P.raDecNearNear[3]; dMax = P.raDecNearNear[1] + P.raDecNearNear[3]; }
    i64 ezbQty = 0, fileIndexThis = -1; Vec<Str> dirs = splitWs(P.cmdDirectoryS.c()); Str sep(PATHSEP == '\\' ? "\\" : "/");
    for (i64 dc = 0; dc < dirs.n; dc++) {
        Str directory = dirs[dc]; Vec<Str> files;
        if (directory.lower().endsWith(".ezb")) { files.push(directory); directory = "."; }
        else if (!listDir(directory.c(), files)) fatal(Str("Can not read directory ") + directory);
        for (i64 fc = 0; fc < files.n; fc++) {
            Str fn = files[fc]; if (!fn.lower().endsWith(".ezb")) continue;
            Str full = (fn[0] == PATHSEP || fn[0] == '.' || isAbsPath(fn)) ? fn : directory + sep + fn;
            prt("\r file = %s of %s in dir %lld of %lld = %s", commas(fc + 1).c(), commas(files.n).c(), dc + 1, dirs.n, (directory + sep + fn).c());
            Vec<char> buf; if (!readWholeFile(full.c(), buf)) continue; buf.push(0);
            fileIndexThis++;
            const char* p = buf.d; Vec<Str> w;
            if (!nextLine(p, w) || w.n < 7 || !(w[0] == "lat") || !(w[2] == "long") || !(w[4] == "amsl") || !(w[6] == "name")) continue;
            if (!P.obsName.len()) { Str nm; for (i64 k = 7; k < w.n; k++) { if (k > 7) nm += " "; nm += w[k]; } P.obsName = nm; }
            if (!nextLine(p, w) || w.n < 5 || !(w[0] == "freqMin") || !(w[2] == "freqMax") || !(w[4] == "freqBinQty")) continue;
            if (!nextLine(p, w) || !(w[0] == "ezbMenu:")) continue;
            Str two = fmt("%02lld", P.input); if (P.input >= 10) two = fmt("%lld", P.input);
            P.inputS = two + (P.input + 1 < w.n ? w[P.input + 1] : Str(""));
            double raThis = P.raH, decThis = P.decDeg;
            while (*p) {
                const char* e = p; while (*e && *e != '\n') e++;
                const char* q = p; while (q < e && (*q == ' ' || *q == '\t' || *q == '\r')) q++;
                if (q < e && *q != '#') {
                    double row[20]; int n = 0; const char* r = q;
                    while (r < e && n < 20) { char* end; double v = strtod(r, &end); if (end == r) break; row[n++] = v; r = end; while (r < e && (*r == ' ' || *r == '\t' || *r == '\r')) r++; }
                    if (n > P.input && n > 8) {
                        if (P.raH == -999.) raThis = row[1] + P.addRaH;
                        if (raThis < 0.) raThis += 24.; else if (24. <= raThis) raThis -= 24.;
                        if (P.decDeg == -999.) decThis = row[2] + P.addDecDeg;
                        if (!(nn && (raThis < rMin || rMax < raThis || decThis < dMin || dMax < decThis))) {
                            P.raH_.push(raThis); P.decDeg_.push(decThis); P.gLatDeg.push(row[3]); P.gLonDeg.push(row[4]);
                            P.azDeg.push(row[7]); P.elDeg.push(row[8]); P.power.push(row[P.input]); P.fileIndex.push((double)fileIndexThis);
                            P.antLen++;
                        }
                    }
                }
                p = *e ? e + 1 : e;
            }
            ezbQty++; P.fileNameLast = fn;
            prt("       Last sample = %s                                      \n", commas(P.antLen - 1).c());
        }
    }
    outln("\r                                                                                  ");
    if (ezbQty < 1) fatal("No .ezb data files found.");
    if (P.antLen < 1) fatal("No data samples found.");
    prt(" Total number of valid .ezb files = %s\n\n Total samples read          = 0 through %s\n\n", commas(ezbQty).c(), commas(P.antLen - 1).c());
}
static Str lastPart(const Str& s) { i64 k = s.len() - 1; while (k >= 0 && s[k] != '/' && s[k] != '\\') k--; return s.sub(k + 1, s.len()); }
static void plotPrep() {
    outln("\n  plotPrep ===============");
    P.antLenM1 = P.antLen - 1;
    P.titleS = Str("  ") + lastPart(P.fileNameLast) + "           " + P.obsName + "          (" + PROGRAM_NAME + ")";
}

// ---------------------------------------------------------------- plot helpers
static bool gate(i64 num, const Str& name, i64 gateNum = -1) {
    P.plotCountdown--;
    if (gateNum < 0) gateNum = num;
    if (P.plotRange[1] < gateNum || gateNum < P.plotRange[0]) return false;
    prt("\n  %s  %lld plotting %s ================================\n", P.fileNameLast.c(), P.plotCountdown, name.c());
    return true;
}
static Figure* newFig(const Str& name) { Figure* f = new Figure(); f->fileName = name; f->ax.title = P.titleS; return f; }
static void done(Figure* f) { renderFigure(*f); delete f; }
static void statPrint(const char* nm, const VD& v, bool avg = true) {
    prt("                         %sMax = %s\n", nm, pyFloat(vmax(v)).c());
    if (avg) prt("                         %sAvg = %s\n", nm, pyFloat(vmean(v)).c());
    prt("                         %sMin = %s\n", nm, pyFloat(vmin(v)).c());
}
static double ptPx(double pt) { return pt * PT; }
// marker '.' of scatter size s (points^2) with edge linewidth lw (points): diameter in pixels
static double dotPx(double s, double lw) { return ptPx(0.5 * sqrt(s) + lw); }
static void addScatter(Axes& a, const PScatter& s) { a.scat.push(s); a.order.push((int)(-a.scat.n)); }
static void addMesh(Axes& a, const PMesh& m) { a.meshes.push(m); if (!m.lines) a.order.push((int)(a.meshes.n - 1)); }
static PScatter dots(const VD& x, const VD& y, double s, double lw, const char* color) { PScatter p; p.x = x; p.y = y; p.col = colorByName(color); p.marker = 1; p.size = dotPx(s, lw); return p; }
static PScatter dotsC(const VD& x, const VD& y, const VD& c, double s, double lw, int marker) {
    PScatter p; p.x = x; p.y = y; p.c = c; p.vmin = vmin(c); p.vmax = vmax(c); p.marker = marker;
    if (marker == 3) { p.size = ptPx(sqrt(s)); p.lw = ptPx(lw); } else p.size = dotPx(s, lw);
    return p;
}
static PScatter bars(const VD& x, const VD& y, double s, const char* color) { PScatter p; p.x = x; p.y = y; p.col = colorByName(color); p.marker = 3; p.size = ptPx(sqrt(s)); p.lw = ptPx(1.5); return p; }
// set ticks the way plt.xticks(locs, labels) does after limits were set: the view expands to include all ticks
static void setTicksExpand(Axes& a, bool xAxis, const VD& t, const Vec<Str>& lab) {
    double tmn = 1e300, tmx = -1e300; for (i64 i = 0; i < t.n; i++) { tmn = rmin(tmn, t[i]); tmx = rmax(tmx, t[i]); }
    double& lo = xAxis ? a.x0 : a.y0; double& hi = xAxis ? a.x1 : a.y1;
    if (t.n) { if (lo < hi) { lo = rmin(tmn, lo); hi = rmax(tmx, hi); } else { lo = rmax(tmx, lo); hi = rmin(tmn, hi); } }
    if (xAxis) { a.xTicksSet = true; a.xt = t; a.xtl = lab; } else { a.yTicksSet = true; a.yt = t; a.ytl = lab; }
}
static Vec<Str> strs(const char* const* s, int n) { Vec<Str> r; for (int i = 0; i < n; i++) r.push(Str(s[i])); return r; }
static VD dseq(double a, double step, int n) { VD r; for (int i = 0; i < n; i++) r.push(a + step * i); return r; }
static double nanMin(const VD& v) { double m = 1e300; bool any = false; for (i64 i = 0; i < v.n; i++) if (!isNan(v[i])) { m = rmin(m, v[i]); any = true; } return any ? m : RT_NAN; }
static double nanMax(const VD& v) { double m = -1e300; bool any = false; for (i64 i = 0; i < v.n; i++) if (!isNan(v[i])) { m = rmax(m, v[i]); any = true; } return any ? m : RT_NAN; }
static double nanMean(const VD& v) { VD w; for (i64 i = 0; i < v.n; i++) if (!isNan(v[i])) w.push(v[i]); return vmean(w); }

// ---------------------------------------------------------------- 010 .. 100 sample plots
static void plot1dAnt(const Str& name, const VD& y, const Str& xLabel, bool ylim, double yl0, double yl1, const char* color, const Str& ylabel, bool hlines) {
    Figure* f = newFig(name); Axes& a = f->ax; a.grid = P.dispGrid != 0;
    VD x(y.n); for (i64 i = 0; i < y.n; i++) x[i] = (double)i;
    if (xLabel.len()) {   // plt.scatter(range(antLen), data, s=1., c=color): default 'o' marker
        PScatter s; s.x = x; s.y = y; s.col = colorByName(color); s.marker = 1; s.size = ptPx(sqrt(1.0) + 1.5); addScatter(a, s);
        a.xlabel = xLabel;
    } else {
        PLine L; L.y = y; L.c = colorByName(color); L.lw = ptPx(1.5); a.lines.push(L);
        a.xlabel = Str("Sample Number (last=") + commas(P.antLenM1) + ")";
    }
    if (hlines) {   // plt.hlines(data, 0, antLenM1, colors='red')
        VD v = y; qsort(v.d, (usize)v.n, sizeof(double), cmpD);
        PLine H; H.c = RGB{1, 0, 0}; H.lw = ptPx(1.5);
        for (i64 i = 0; i < v.n; i++) { if (isNan(v[i]) || (i && v[i] == v[i - 1])) continue; H.x.push(0); H.y.push(v[i]); H.x.push((double)P.antLenM1); H.y.push(v[i]); H.x.push(RT_NAN); H.y.push(RT_NAN); }
        a.lines.push(H);
    }
    if (!P.ticksValid) {
        P.ticksValid = true;
        double lo, hi; autoXForIndex(P.antLen, lo, hi);
        VD t = maxNTicks(lo, hi, 9); TickFmt tf = scalarFormat(t, lo, hi); Vec<Str> lab; for (i64 i = 0; i < t.n; i++) lab.push(fmtTick(t[i], tf));
        for (i64 i = t.n - 2; i >= 0; i--) { i64 k = (i64)t[i]; if (0 <= k && k <= P.antLen) lab[i] = commas(k); else { t.erase(i); lab.erase(i); } }
        P.xtLoc = t; P.xtLab = lab;
    }
    a.xTicksSet = true; a.xt = P.xtLoc; a.xtl = P.xtLab; a.xRot = 45; a.xAnchor = true;
    a.x0 = 0; a.x1 = (double)rmax<i64>(P.antLenM1, 1); a.xSet = true;
    a.ylabel = ylabel; if (ylim) { a.y0 = yl0; a.y1 = yl1; a.ySet = true; }
    done(f);
}
static VD sorted(const VD& v) { VD s = v; qsort(s.d, (usize)s.n, sizeof(double), cmpD); return s; }
static i64 countNotNan(const VD& v) { i64 c = 0; for (i64 i = 0; i < v.n; i++) if (!isNan(v[i])) c++; return c; }
static void plotSamples() {
    if (gate(10, "ezSky010raH.png")) { statPrint("raH", P.raH_); plot1dAnt("ezSky010raH.png", P.raH_, "", true, 0., 24., "green", "Right Ascension (hours)", false); }
    if (gate(20, "ezSky020decDeg.png")) { statPrint("decDeg", P.decDeg_); plot1dAnt("ezSky020decDeg.png", P.decDeg_, "", true, -90., 90., "green", "Declination (degrees)", false); }
    if (gate(21, "ezSky021decDegHoriz.png")) { statPrint("decDeg", P.decDeg_); plot1dAnt("ezSky021decDegHoriz.png", P.decDeg_, "", true, -90., 90., "green", "Declination (degrees)", true); }
    if (gate(30, "ezSky030gLatDeg.png")) { statPrint("gLatDeg", P.gLatDeg); plot1dAnt("ezSky030gLatDeg.png", P.gLatDeg, "", true, -90., 90., "green", "Galactic Latitude (degrees)", false); }
    if (gate(31, "ezSky031gLatDegSorted.png")) { statPrint("gLatDeg", P.gLatDeg); plot1dAnt("ezSky031gLatDegSorted.png", sorted(P.gLatDeg), commas(P.antLen) + " Samples Sorted by Value", true, -90., 90., "green", "Sorted Galactic Latitude (degrees)", false); }
    P.plotCountdown--;
    if (!(P.plotRange[1] < 32 || 32 < P.plotRange[0] || P.gLatNear == 0.)) {
        prt("\n  %s  %lld plotting ezSky032gLatDegSortedCross.png ================================\n", P.fileNameLast.c(), P.plotCountdown);
        statPrint("gLatDeg", P.gLatDeg);
        VD d = sorted(P.gLatDeg); for (i64 i = 0; i < d.n; i++) if (d[i] < P.gLatCenter - P.gLatNear || P.gLatCenter + P.gLatNear < d[i]) d[i] = RT_NAN;
        plot1dAnt("ezSky032gLatDegSortedCross.png", d, commas(countNotNan(d)) + " Galactic Crossing Samples Sorted by Value", true, -90., 90., "green",
                  Str("Sorted Galactic Latitude (degrees)\nezSkyGalCrossingGLatNear = ") + pyFloat(P.gLatNear), false);
    }
    if (gate(40, "ezSky040gLonDeg.png")) { statPrint("gLonDeg", P.gLonDeg); plot1dAnt("ezSky040gLonDeg.png", P.gLonDeg, "", true, -180., 180., "green", "Galactic Longitude (degrees)", false); }
    if (gate(41, "ezSky041gLonDegSorted.png")) { statPrint("gLonDeg", P.gLonDeg); plot1dAnt("ezSky041gLonDegSorted.png", sorted(P.gLonDeg), commas(P.antLen) + " Samples Sorted by Value", true, -180., 180., "green", "Sorted Galactic Longitude (degrees)", false); }
    P.plotCountdown--;
    if (!(P.plotRange[1] < 43 || 43 < P.plotRange[0] || P.gLonNear == 0.)) {
        prt("\n  %s  %lld plotting ezSky042gLonDegSortedCross.png ================================\n", P.fileNameLast.c(), P.plotCountdown);
        statPrint("gLonDeg", P.gLonDeg);
        VD d = sorted(P.gLonDeg); for (i64 i = 0; i < d.n; i++) if (d[i] < P.gLonCenter - P.gLonNear || P.gLonCenter + P.gLonNear < d[i]) d[i] = RT_NAN;
        plot1dAnt("ezSky042gLonDegSortedCross.png", d, commas(countNotNan(d)) + " Galactic Crossing Samples Sorted by Value", true, -90., 90., "green",
                  Str("Sorted Galactic Longitude (degrees)\nezSkyGalCrossingGLonNear = ") + pyFloat(P.gLonNear), false);
    }
    if (gate(70, "ezSky070azDeg.png")) { statPrint("azDeg", P.azDeg); plot1dAnt("ezSky070azDeg.png", P.azDeg, "", true, 0., 360., "green", "Azimuth (degrees)", false); }
    if (gate(80, "ezSky080elDeg.png")) { statPrint("elDeg", P.elDeg); plot1dAnt("ezSky080elDeg.png", P.elDeg, "", true, -95., 195., "green", "Elevation (degrees)", false); }
    if (gate(90, "ezSky090fileIndex.png")) { statPrint("fileIndex", P.fileIndex, false); plot1dAnt("ezSky090fileIndex.png", P.fileIndex, "", false, 0, 0, "blue", "Data File Index", false); }
    Str nm = Str("ezSky100input_") + P.inputS + ".png";
    if (gate(100, nm)) {
        Str s2 = P.inputS.sub(2, P.inputS.len());
        prt("                         %sMax = %s\n                         %sAvg = %s\n                         %sMin = %s\n", s2.c(), pyFloat(vmax(P.power)).c(), s2.c(), pyFloat(vmean(P.power)).c(), s2.c(), pyFloat(vmin(P.power)).c());
        plot1dAnt(nm, P.power, "", false, 0, 0, COLCOLOR[P.input], s2, false);
    }
}

// ---------------------------------------------------------------- 600 azimuth elevation
static void plot600() {
    Str nm = Str("ezSky600azEl_") + P.inputS + ".png"; if (!gate(600, nm)) return;
    Figure* f = newFig(nm); Axes& a = f->ax;
    addScatter(a, dotsC(P.azDeg, P.elDeg, P.power, 10, 1.5, 1));
    a.hcbar = true; a.hcbMin = vmin(P.power); a.hcbMax = vmax(P.power);
    RGB k{0, 0, 0}; a.axl.push(PAxLine{true, 0., k, ptPx(0.5)}); a.axl.push(PAxLine{false, 90., k, ptPx(0.5)}); a.axl.push(PAxLine{false, 180., k, ptPx(0.5)}); a.axl.push(PAxLine{false, 270., k, ptPx(0.5)});
    a.x0 = 0; a.x1 = 360; a.xSet = true; a.y0 = -90; a.y1 = 90; a.ySet = true;
    VD xt = dseq(0, 30, 13); Vec<Str> xl; for (int i = 0; i < 13; i++) xl.push(fmt("%d", i * 30)); setTicksExpand(a, true, xt, xl);
    const char* yl[7] = {"-90", "-60", "-30", "0", "30", "60", "90"}; setTicksExpand(a, false, dseq(-90, 30, 7), strs(yl, 7));
    a.ylabel = P.inputS.sub(2, P.inputS.len()) + " Color in AzEl Coordinates";
    done(f);
}

// ---------------------------------------------------------------- RaDec grids
static void gridRadec() {
    if (P.radecDone) return; P.radecDone = true;
    outln("\n  ezSkyGridRadec ================================");
    const int NR = 721, ND = 361; VD cnt((i64)NR * ND, 0.), pw((i64)NR * ND, 0.);
    for (i64 i = 0; i < P.antLen; i++) {
        i64 ra = (i64)(P.raH_[i] * 30.); if (720 <= ra) ra -= 720;
        i64 de = (i64)(P.decDeg_[i] + P.decDeg_[i] + 180.);
        if (ra < 0 || ra >= NR || de < 0 || de >= ND) continue;
        cnt[ra * ND + de] += 1; pw[ra * ND + de] += P.power[i];
    }
    for (i64 d = 0; d < ND; d++) { cnt[720 * ND + d] = cnt[d]; pw[720 * ND + d] = pw[d]; }
    for (i64 d = 0; d < ND; d++) for (i64 r = 0; r < NR; r++) {
        double c = cnt[r * ND + d];
        if (c != 0) { P.radecCount.push(c); P.radecPower.push(pw[r * ND + d] / c); P.raHalfDeg.push((double)r); P.decHalfDeg.push((double)d); }
    }
    prt("                         len(radecPower) = %s\n", commas(P.radecPower.n).c());
}
static void gridRadecBox() {
    if (P.radecBoxDone) return; P.radecBoxDone = true;
    outln("\n  ezSkyGridRadecBox ================================");
    double raHMin = vmin(P.raH_), raDegMin = raHMin * 15., raHMax = vmax(P.raH_), raDegMax = raHMax * 15.;
    if (raDegMin == raDegMax) raDegMax += 1e-8;
    prt("                         raDegMin   = %s         raHMin    = %s\n", pyFloat(raDegMin).c(), pyFloat(raHMin).c());
    prt("                         raDegMax   = %s         raHMax    = %s\n", pyFloat(raDegMax).c(), pyFloat(raHMax).c());
    double decDegMin = vmin(P.decDeg_), decDegMax = vmax(P.decDeg_); if (decDegMin == decDegMax) decDegMax += 1e-8;
    prt("                         decDegMin  = %s\n                         decDegMax  = %s\n", pyFloat(decDegMin).c(), pyFloat(decDegMax).c());
    double* L = P.xyLim; double* rm = P.raDegMinMax; double* dm = P.decDegMinMax;
    if (0. < L[0] && L[0] <= 360.) {
        P.raDegPerBox = L[0];
        rm[0] = (0. <= L[2] && L[2] <= 360.) ? L[2] : raDegMin;
        rm[1] = (0. <= L[3] && L[3] <= 360.) ? L[3] : rmin(raDegMax, rmin(rm[0] + 720. * L[0], 360.));
    } else {
        rm[0] = (0. <= L[2] && L[2] <= 360.) ? L[2] : raDegMin;
        rm[1] = (0. <= L[3] && L[3] <= 360.) ? L[3] : raDegMax;
        P.raDegPerBox = (rm[1] - rm[0]) / 720.;
    }
    prt("                         raDegPerBox        = %s\n                         raDegMinMaxL       = [%s, %s]\n", pyFloat(P.raDegPerBox).c(), pyFloat(rm[0]).c(), pyFloat(rm[1]).c());
    if (0. < L[1] && L[1] <= 180.) {
        P.decDegPerBox = L[1];
        dm[0] = (-90. <= L[4] && L[4] <= 90.) ? L[4] : decDegMin;
        dm[1] = (-90. <= L[5] && L[5] <= 90.) ? L[5] : rmin(decDegMax, rmin(dm[0] + 360. * L[1], 180.));
    } else {
        dm[0] = (-90. <= L[4] && L[4] <= 90.) ? L[4] : decDegMin;
        dm[1] = (-90. <= L[5] && L[5] <= 90.) ? L[5] : decDegMax;
        P.decDegPerBox = (dm[1] - dm[0]) / 360.;
    }
    prt("                         decDegPerBox       = %s\n                         decDegMinMaxL      = [%s, %s]\n", pyFloat(P.decDegPerBox).c(), pyFloat(dm[0]).c(), pyFloat(dm[1]).c());
    const int NR = 722, ND = 362; VD cnt((i64)NR * ND, 0.), pw((i64)NR * ND, 0.);
    for (i64 i = 0; i < P.antLen; i++) {
        double ra = P.raH_[i] * 15.;
        if (ra <= rm[1]) {
            i64 rb = (i64)(0.5 * (ra - rm[0]) / P.raDegPerBox + 0.5); double de = P.decDeg_[i];
            if (de <= dm[1]) {
                i64 db = (i64)(0.5 * (de - dm[0]) / P.decDegPerBox + 0.5);
                if (0 <= rb && rb <= 720 && 0 <= db && db <= 180) { cnt[rb * ND + db] += 1; pw[rb * ND + db] += P.power[i]; }
            }
        }
    }
    for (i64 y = 0; y < ND; y++) for (i64 x = 0; x < NR; x++) {
        double c = cnt[x * ND + y];
        if (c != 0) { P.radecCountBox.push(c); P.radecPowerBox.push(pw[x * ND + y] / c); P.radecRaBox.push((double)x); P.radecDecBox.push((double)y); }
    }
}

// ---------------------------------------------------------------- 200 .. 309 maps over the radio sky background picture
static void initBackground() {
    if (g_bg.rgb) return;
    i64 L = (i64)strlen(SKYBG_HEX); Vec<u8> z(L / 2);
    for (i64 i = 0; i < L / 2; i++) { auto hv = [](char c) { return c <= '9' ? c - '0' : c - 'a' + 10; }; z[i] = (u8)(hv(SKYBG_HEX[2 * i]) * 16 + hv(SKYBG_HEX[2 * i + 1])); }
    if (!zlibInflate(z.d, z.n, g_bgPixels) || g_bgPixels.n != (i64)SKYBG_W * SKYBG_H * 3) fatal("Can not decode the built-in ezSkyBackground1 picture");
    g_bg.w = SKYBG_W; g_bg.h = SKYBG_H; g_bg.rgb = g_bgPixels.d; g_bg.cx0 = 0; g_bg.sx = 1; g_bg.cy0 = 0; g_bg.sy = 1;
}
static Figure* mapFig(const Str& name, const Str& ylabel, bool background) {
    Figure* f = newFig(name); Axes& a = f->ax;
    a.x0 = 0; a.x1 = 1624; a.xSet = true; a.y0 = 812; a.y1 = 0; a.ySet = true;   // invert_yaxis()
    if (background) { initBackground(); a.bg = &g_bg; }
    VD xt; for (int i = 720; i >= 0; i -= 60) xt.push(i * RATIOX);
    const char* xl[13] = {"0", "2", "4", "6", "8", "10", "12", "14", "16", "18", "20", "22", "24"};
    VD yt; for (int i = 360; i >= 0; i -= 30) yt.push(i * RATIOY);
    const char* yl[13] = {"-90", "-75", "-60", "-45", "-30", "-15", "0", "15", "30", "45", "60", "75", "90"};
    setTicksExpand(a, true, xt, strs(xl, 13)); setTicksExpand(a, false, yt, strs(yl, 13));
    a.tickFont = 2; a.ylabel = ylabel;
    return f;
}
static void scaledRadec(VD& xs, VD& ys) { xs = VD(P.raHalfDeg.n); ys = VD(P.raHalfDeg.n); for (i64 i = 0; i < xs.n; i++) { xs[i] = (720 - P.raHalfDeg[i]) * RATIOX; ys[i] = (360 - P.decHalfDeg[i]) * RATIOY; } }
static void plot200() {
    Str nm = Str("ezSky200RBVO_") + P.inputS + ".png"; if (!gate(200, nm)) return;
    gridRadec();
    Figure* f = mapFig(nm, P.inputS.sub(2, P.inputS.len()) + " Vertical Offset in RaDec Coordinates", true); Axes& a = f->ax;
    VD xs, ys; scaledRadec(xs, ys);
    RGB cc = colorByName(COLCOLOR[P.input]); double last = 9999;
    for (i64 i = 0; i < ys.n; i++) if (last != ys[i]) { last = ys[i]; a.axl.push(PAxLine{true, last, cc, ptPx(0.5)}); }
    double mx = vmax(P.radecPower), av = vmean(P.radecPower), mn = vmin(P.radecPower), gain;
    prt("                         radecPowerMax = %s\n                         radecPowerAvg = %s\n                         radecPowerMin = %s\n", pyFloat(mx).c(), pyFloat(av).c(), pyFloat(mn).c());
    if (mx == mn) gain = 0.; else if (av - mn < mx - av) gain = P.voGain / (mx - av); else gain = P.voGain / (av - mn);
    prt("                                            radecPowerGain = %s\n", pyFloat(gain).c());
    VD yo(ys.n); for (i64 i = 0; i < ys.n; i++) yo[i] = ys[i] + gain * (av - P.radecPower[i]);
    addScatter(a, dots(xs, yo, 1, 1.5, COLCOLOR[P.input]));
    done(f);
}
static const int GAL_L[250] = {400,412,420,428,432,435,443,446,450,453,456,460,463,466,468,469,471,474,477,479,481,482,484,485,486,489,
    491,492,493,495,496,497,499,500,501,503,504,505,507,508,509,510,511,512,513,514,515,516,516,517,518,519,520,521,522,522,
    523,524,525,526,526,527,528,529,530,530,531,532,532,533,534,535,535,536,537,537,538,538,539,540,540,541,541,542,542,543,
    543,544,545,545,546,546,547,547,548,549,549,550,550,551,551,552,552,553,554,555,555,556,556,557,558,558,559,559,560,561,
    561,562,562,563,563,563,564,564,564,565,566,566,567,567,568,568,569,570,570,571,571,572,572,573,573,574,574,574,575,575,
    576,577,577,578,578,579,579,580,580,581,581,582,583,583,584,584,585,585,586,587,587,588,588,589,590,590,591,592,593,593,
    594,595,595,596,596,597,598,598,599,600,601,602,602,603,604,605,605,606,607,608,609,610,610,611,612,613,614,614,615,616,
    617,618,619,621,622,622,624,625,626,627,628,630,632,633,634,636,637,638,640,641,642,644,647,648,649,652,654,657,659,660,
    662,665,668,671,675,678,681,685,688,692,696,703,707,715};
static const int GAL_R[250] = {363,355,347,343,336,332,328,325,321,318,315,311,308,305,302,300,299,297,294,292,289,288,287,284,283,282,
    280,278,277,276,273,272,271,270,269,268,266,265,264,263,262,261,260,259,258,257,256,254,253,253,252,251,250,249,249,248,
    247,246,246,245,244,243,242,242,241,241,240,239,238,237,236,236,235,235,234,234,233,232,231,230,230,229,229,228,228,227,
    226,225,225,224,224,223,223,222,221,221,220,220,219,219,218,218,217,216,216,215,215,214,214,213,213,213,212,212,211,210,
    209,209,208,208,207,207,206,206,205,204,204,203,203,203,203,202,202,201,201,200,200,199,199,198,197,197,196,196,195,195,
    194,193,193,192,192,191,191,190,190,189,188,188,187,187,186,186,185,184,183,183,183,182,182,181,180,180,179,179,178,178,
    177,176,176,175,175,174,173,172,171,170,170,169,168,167,166,166,165,165,164,163,162,161,160,159,159,158,157,156,155,154,
    153,152,151,150,149,148,147,145,144,143,142,141,139,137,136,135,133,132,131,129,127,126,124,122,120,119,117,114,111,109,
    108,106,103,100,96,93,90,86,83,75,72,68,60,52};
static void plot201() {
    Str nm = Str("ezSky201RBMax_") + P.inputS + ".png"; if (!gate(201, nm)) return;
    gridRadec();
    Figure* f = mapFig(nm, P.inputS.sub(2, P.inputS.len()) + " Local Maximum in RaDec Coordinates", true); Axes& a = f->ax;
    VD xs, ys; scaledRadec(xs, ys);
    VD gr, gl, gy; for (int k = 0; k < 250; k++) { gr.push((720 - GAL_R[k]) * RATIOX); gl.push((720 - GAL_L[k]) * RATIOX); gy.push((360 - (54 + k)) * RATIOY); }
    addScatter(a, dots(gr, gy, 100, 1.5, "red")); addScatter(a, dots(gl, gy, 100, 1.5, "red"));
    auto green = [&](i64 n) { VD x1(1, xs[n]), y1(1, ys[n]); addScatter(a, dots(x1, y1, 100, 1.5, "green")); };
    double decLast = 9999; i64 nR = -1, nL = -1; double pR = -9999, pL = -9999; const VD& dh = P.decHalfDeg; const VD& rh = P.raHalfDeg;
    for (i64 n = dh.n - 1; n >= 0; n--) {
        if (dh[n] < decLast - 1) {
            decLast = dh[n];
            if (nL + 1) {
                i64 d = (i64)dh[nL]; if (54 <= d && d < 304) prt("          DecDeg = %s   RaH = %.1f    Left raHDiff = %.1f\n", pyFloat(d / 2. - 90.).c(), rh[nL] / 30., (rh[nL] - GAL_L[d - 54]) / 30.);
                green(nL); nL = -1;
            }
            pL = -9999;
            if (nR + 1) {
                i64 d = (i64)dh[nR]; if (54 <= d && d < 304) prt("          DecDeg = %s   RaH = %.1f        Right raHDiff = %.1f\n", pyFloat(d / 2. - 90.).c(), rh[nR] / 30., (rh[nR] - GAL_R[d - 54]) / 30.);
                green(nR); nR = -1;
            }
            pR = -9999;
        }
        if (rh[n] < 360) { if (pR < P.radecPower[n]) { pR = P.radecPower[n]; nR = n; } }
        else { if (pL < P.radecPower[n]) { pL = P.radecPower[n]; nL = n; } }
    }
    if (nR + 1) { i64 d = (i64)dh[nR]; if (54 <= d && d < 304) prt("\n          DecDeg = %s   RaH = %.1f        Right raHDiff = %.1f\n", pyFloat(d / 2. - 90.).c(), rh[nR] / 30., (rh[nR] - GAL_R[d - 54]) / 30.); green(nR); }
    if (nL + 1) { i64 d = (i64)dh[nL]; if (54 <= d && d < 304) prt("          DecDeg = %s   RaH = %.1f    Left raHDiff = %.1f\n", pyFloat(d / 2. - 90.).c(), rh[nL] / 30., (rh[nL] - GAL_L[d - 54]) / 30.); green(nL); }
    done(f);
}
// power or count colour maps 300, 301, 306 .. 309
static void plotRadecColour(int num, int gateNum, const Str& nm, const Str& ylabel, bool useCount, bool tall, bool greenOver, bool bgAlways) {
    if (!gate(num, nm, gateNum)) return;
    gridRadec();
    const VD& val = useCount ? P.radecCount : P.radecPower;
    if (useCount) prt("                         radecCount.max() = %s\n                         radecCount.min() = %s\n", pyFloat(vmax(val)).c(), pyFloat(vmin(val)).c());
    else if (num != 300) prt("                         radecPower.max() = %s\n                         radecPower.min() = %s\n", pyFloat(vmax(val)).c(), pyFloat(vmin(val)).c());
    bool maskMode = num != 300 && P.maskValue != -999.;
    bool bg = bgAlways || !maskMode;
    Figure* f = mapFig(nm, ylabel, bg); Axes& a = f->ax;
    VD X, Y, C;
    if (maskMode) {
        double mv = P.maskValue == -998. ? vmin(val) : P.maskValue;
        for (int d = 0; d < 360; d++) for (int r = 0; r < 720; r++) { X.push(r * RATIOX); Y.push(d * RATIOY); C.push(mv); }
    }
    VD xs, ys; scaledRadec(xs, ys);
    for (i64 i = 0; i < xs.n; i++) { X.push(xs[i]); Y.push(ys[i]); C.push(val[i]); }
    if (tall) for (i64 t = P.halfTallDec; t > 0; t--) {
        double o = t * RATIOY;
        for (i64 i = 0; i < xs.n; i++) { X.push(xs[i]); Y.push(ys[i] - o); C.push(val[i]); }
        for (i64 i = 0; i < xs.n; i++) { X.push(xs[i]); Y.push(ys[i] + o); C.push(val[i]); }
    }
    PScatter s = dotsC(X, Y, C, 1, 1.5, 3); addScatter(a, s);
    if (greenOver) addScatter(a, bars(X, Y, 1, "green"));
    a.hcbar = true; a.hcbMin = s.vmin; a.hcbMax = s.vmax;
    done(f);
}
static void plotRadecMaps() {
    plot200(); plot201();
    Str in2 = P.inputS.sub(2, P.inputS.len());
    plotRadecColour(300, 300, Str("ezSky300RB_") + P.inputS + ".png", in2 + " Color in RaDec Coordinates", false, false, false, true);
    plotRadecColour(301, 301, Str("ezSky301RBT_") + P.inputS + ".png", in2 + " Color Tall in RaDec Coordinates", false, true, false, false);
    plotRadecColour(306, 307, "ezSky306RBP.png", "Pointings in RaDec Coordinates", true, false, true, true);
    plotRadecColour(307, 307, "ezSky307RBPT.png", "Pointings Tall in RaDec Coordinates", true, true, true, true);
    plotRadecColour(308, 308, "ezSky308RBCS.png", "Count Color Short in RaDec Coordinates", true, false, false, true);
    plotRadecColour(309, 309, "ezSky309RBCT.png", "Count Color Tall in RaDec Coordinates", true, true, false, true);
}

// ---------------------------------------------------------------- CSV writers
static Str sci18(double v) { if (isNan(v)) return Str("nan"); if (v == __builtin_inf()) return Str("inf"); if (v == -__builtin_inf()) return Str("-inf"); return fmt("%.18e", v); }
// np.savetxt(name, column_stack((lon, lat, z)), delimiter=",") with lon = r/2-180, lat = c/2-90, z = zi[c, r]  (zi rows = 361 lat, cols = 721 lon)
static void writeCsvLonLat(const Str& name, const VD& zi) {
    OutFile o; if (!o.open(name.c())) fatal(Str("Can not open ") + name + " file to write CSV out");
    Str buf;
    for (i64 r = 0; r < 721; r++) for (i64 c = 0; c < 361; c++) {
        buf += sci18(r / 2. - 180.); buf += ","; buf += sci18(c / 2. - 90.); buf += ","; buf += sci18(zi[c * 721 + r]); buf += "\n";
        if (buf.len() > 1 << 20) { o.w(buf); buf = Str(""); }
    }
    o.w(buf); o.close();
    outln(Str("   wrote ") + name);
}
static void writeBallCsv(const Str& name, const VD& zi, int nLat, int nLon) {   // zi: nLat rows of nLon (361 x 721)
    outln(Str("\n   writing ") + name);
    double mean = nanMean(zi);
    OutFile o; if (!o.open(name.c())) fatal(Str("Can not open \n ") + name + "\n file to write CSV out");
    Str buf;
    for (int c = 0; c < nLat; c++) {
        for (int r = 0; r < nLon; r++) {
            double lon = r / 2. - 180., lat = c / 2. - 90., z = zi[(i64)c * nLon + r];
            double R = 1.0 + P.ballCsv * (z - mean);
            double row[4] = {R * cos(-lon * PI_ / 180.) * cos(lat * PI_ / 180.), R * sin(-lon * PI_ / 180.) * cos(lat * PI_ / 180.), R * sin(lat * PI_ / 180.), z};
            Str s = npArrayStr(row, 4); buf += s.sub(1, s.len() - 1); buf += "\n";
        }
        buf += "\n";
        if (buf.len() > 1 << 20) { o.w(buf); buf = Str(""); }
    }
    o.w(buf); o.close();
}

// ---------------------------------------------------------------- 400 .. 450 interpolated RaDec maps
static void maskNan(VD& zi) {
    if (P.maskValue == -999.) return;
    double v = P.maskValue == -998. ? nanMin(zi) : P.maskValue;
    for (i64 i = 0; i < zi.n; i++) if (isNan(zi[i])) zi[i] = v;
}
static PMesh meshOf(int nx, int ny, const VD& X, const VD& Y, const VD& Z, int levels, bool lines) {
    PMesh m; m.nx = nx; m.ny = ny; m.X = X; m.Y = Y; m.Z = Z; m.lines = lines; m.lw = ptPx(0.2);
    double zmin = nanMin(Z), zmax = nanMax(Z); if (!isNan(zmin)) m.levels = contourLevels(zmin, zmax, levels, !lines);
    return m;
}
static void latticeXY(int nx, int ny, double x0, double y0, VD& X, VD& Y) { X = VD((i64)nx * ny); Y = VD((i64)nx * ny); for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) { X[(i64)j * nx + i] = x0 + i; Y[(i64)j * nx + i] = y0 + j; } }
static bool radecSpanOk(const Str& nm) {
    double a = vmin(P.raHalfDeg), b = vmax(P.raHalfDeg), c = vmin(P.decHalfDeg), d = vmax(P.decHalfDeg);
    prt("                         raHalfDegMin  = %s\n                         raHalfDegMax  = %s\n                         decHalfDegMin = %s\n                         decHalfDegMax = %s\n", pyFloat(a).c(), pyFloat(b).c(), pyFloat(c).c(), pyFloat(d).c());
    if (a == b) { outln(Str("\n============= WARNING: Can not create the ") + nm + " plot.\n              All this data has only one Right Ascension value.\n"); return false; }
    if (c == d) { outln(Str("\n============= WARNING: Can not create the ") + nm + " plot.\n              All this data has only one Declination value.\n"); return false; }
    return true;
}
static const char* RA_LBL[13] = {" 0  ", "2", "4", "6", "8", "10", "12", "14", "16", "18", "20", "22", "24"};
static const char* DEG90_LBL[13] = {"-90", "-75", "-60", "-45", "-30", "-15", "0", "15", "30", "45", "60", "75", "90"};
static const char* LON180_LBL[13] = {"180", "150", "120", "90", "60", "30", "0", "-30", "-60", "-90", "-120", "-150", "-180"};
static void plot400() {
    Str nm = Str("ezSky400RI_") + P.inputS + ".png"; if (!gate(400, nm)) return;
    gridRadec(); if (!radecSpanOk(nm)) return;
    VD dm(P.decHalfDeg.n); for (i64 i = 0; i < dm.n; i++) dm[i] = P.decHalfDeg[i] - 180.;
    VD zi = griddataLinearLattice(P.raHalfDeg, dm, P.radecPower, 0., -180., 721, 361);
    prt("                         before filter np.nanmax(zi) = %s\n                         before filter np.nanmin(zi) = %s\n", pyFloat(nanMax(zi)).c(), pyFloat(nanMin(zi)).c());
    maskNan(zi);
    Figure* f = newFig(nm); Axes& a = f->ax; VD X, Y; latticeXY(721, 361, 0., -180., X, Y);
    addMesh(a, meshOf(721, 361, X, Y, zi, 100, false));
    addScatter(a, dots(P.raHalfDeg, dm, 0.5, 0., "black"));
    a.x0 = 600; a.x1 = 480; a.xSet = true; setTicksExpand(a, true, dseq(0, 60, 13), strs(RA_LBL, 13));
    a.ylabel = P.inputS.sub(2, P.inputS.len()) + " Interpolated in RaDec Coordinates";
    a.y0 = -180; a.y1 = 180; a.ySet = true; setTicksExpand(a, false, dseq(-180, 30, 13), strs(DEG90_LBL, 13));
    done(f);
    if (P.csv400) writeCsvLonLat(nm.sub(0, nm.len() - 3) + "csv", zi);
    if (P.ballCsv != -999.) writeBallCsv(nm.sub(0, nm.len() - 4) + "Ball.csv", zi, 361, 721);
}
static void plot405() {
    Str nm = Str("ezSky405RIL_") + P.inputS + ".png"; if (!gate(405, nm)) return;
    gridRadecBox();
    if (!P.radecRaBox.n) { outln(Str("\n============= WARNING: Can not create the ") + nm + " plot (no data inside ezSkyXYLimL).\n"); return; }
    double rbMin = vmin(P.radecRaBox), rbMax = vmax(P.radecRaBox), dbMin = vmin(P.radecDecBox), dbMax = vmax(P.radecDecBox);
    prt("                         radecRaBoxMin  = %s\n                         radecRaBoxMax  = %s\n                         radecDecBoxMin = %s\n                         radecDecBoxMax = %s\n", pyFloat(rbMin).c(), pyFloat(rbMax).c(), pyFloat(dbMin).c(), pyFloat(dbMax).c());
    if (rbMin == rbMax) { outln(Str("\n============= WARNING: Can not create the ") + nm + " plot.\n              All this data has only one Right Ascension value.\n"); return; }
    if (dbMin == dbMax) { outln(Str("\n============= WARNING: Can not create the ") + nm + " plot.\n              All this data has only one Declination value.\n"); return; }
    VD zi = griddataLinearLattice(P.radecRaBox, P.radecDecBox, P.radecPowerBox, 0., 0., 721, 361);
    Figure* f = newFig(nm); Axes& a = f->ax; VD X, Y; latticeXY(721, 361, 0., 0., X, Y);
    addMesh(a, meshOf(721, 361, X, Y, zi, 100, false));
    double* rm = P.raDegMinMax; double* dm = P.decDegMinMax; double crumb = P.xyLim[6];
    if (crumb != 0) {
        VD cx, cy;
        for (i64 i = 0; i < P.antLen; i++) { double ra = P.raH_[i] * 15., de = P.decDeg_[i]; if (rm[0] <= ra && ra <= rm[1] && dm[0] <= de && de <= dm[1]) { cx.push(0.5 * (ra - rm[0]) / P.raDegPerBox); cy.push(0.5 * (de - dm[0]) / P.decDegPerBox); } }
        if (crumb > 0) addScatter(a, dots(cx, cy, crumb * 40., 0., "black"));
        else { PLine L; L.x = cx; L.y = cy; L.c = RGB{0, 0, 0}; L.lw = ptPx(1.5); L.marker = 2; L.ms = ptPx(-crumb) * 2; a.lines.push(L); }
    }
    a.xlabel = "Right Ascension (Degrees)\nRight Ascension (Hours)";
    a.x0 = rm[1]; a.x1 = rm[0]; a.xSet = true;
    double rbMid = (rbMin + rbMax) / 2., rdMid = (rm[0] + rm[1]) / 2.;
    prt("                         radecRaDegMid  = %s\n", pyFloat(rdMid).c());
    Vec<Str> xl; xl.push(fmt("%.4f\n%.4f", rm[0], rm[0] / 15.)); xl.push(fmt("%.4f\n%.4f", rdMid, rdMid / 15.)); xl.push(fmt("%.4f\n%.4f", rm[1], rm[1] / 15.));
    VD xt; xt.push(rbMin); xt.push(rbMid); xt.push(rbMax); setTicksExpand(a, true, xt, xl);
    a.ylabel = P.inputS.sub(2, P.inputS.len()) + " Interpolated in RaDec Coordinates\nDeclination (Degrees)";
    a.y0 = dm[0]; a.y1 = dm[1]; a.ySet = true;
    double dbMid = (dbMin + dbMax) / 2., ddMid = (dm[0] + dm[1]) / 2.;
    prt("                         radecDecDegMid = %s\n", pyFloat(ddMid).c());
    Vec<Str> yl; yl.push(fmt("%.4f", dm[0])); yl.push(fmt("%.4f", ddMid)); yl.push(fmt("%.4f", dm[1]));
    VD yt; yt.push(dbMin); yt.push(dbMid); yt.push(dbMax); setTicksExpand(a, false, yt, yl);
    done(f);
}
static void plot410() {
    Str nm = Str("ezSky410RI_") + P.inputS + ".png"; if (!gate(410, nm)) return;
    gridRadec(); if (!radecSpanOk(nm)) return;
    VD dm(P.decHalfDeg.n); for (i64 i = 0; i < dm.n; i++) dm[i] = P.decHalfDeg[i] - 180.;
    VD zi = griddataLinearLattice(P.raHalfDeg, dm, P.radecPower, 0., -180., 721, 361);
    prt("                         before filter np.nanmax(zi) = %s\n                         before filter np.nanmin(zi) = %s\n", pyFloat(nanMax(zi)).c(), pyFloat(nanMin(zi)).c());
    maskNan(zi);
    Figure* f = newFig(nm); Axes& a = f->ax; VD X, Y; latticeXY(721, 361, 0., -180., X, Y);
    for (int d = 0; d < 180; d++) {
        double s = sin(d / 2. * PI_ / 180.);
        for (int r = 0; r < 721; r++) { X[(i64)d * 721 + r] = (X[(i64)d * 721 + r] - 360.) * s + 360.; X[(i64)(360 - d) * 721 + r] = (X[(i64)(360 - d) * 721 + r] - 360.) * s + 360.; }
    }
    addMesh(a, meshOf(721, 361, X, Y, zi, 20, true));    // V1-1: thin black contour lines, as in Ted Cline's fixed ezSky
    addMesh(a, meshOf(721, 361, X, Y, zi, 100, false));
    // V1-1 (171226) fix: ezSky250808a.py drew the data tracks and the sky border 90 degrees too high (y in 0..360
    // instead of -180..180) and the border as a single line at 12 h. Ted Cline fixed this in his later ezSky.
    // Data tracks: x = (ra - 360) * cos(dec) + 360, y = decHalfDeg - 180, as in ezSky260109a.py.
    VD sx(P.raHalfDeg.n), sy(P.raHalfDeg.n);
    for (i64 i = 0; i < sx.n; i++) { sx[i] = (P.raHalfDeg[i] - 360.) * cos(fabs(P.decHalfDeg[i] - 180.) * PI_ / 180. / 2.) + 360.; sy[i] = P.decHalfDeg[i] - 180.; }
    addScatter(a, dots(sx, sy, 0.5, 0., "black"));
    // Sky border of the Sinusoidal projection: x = 360 -/+ 360 cos(dec), thin black lines left and right.
    PLine bl, br; bl.c = br.c = RGB{0, 0, 0}; bl.lw = br.lw = ptPx(0.5);
    for (int d = 0; d <= 360; d++) { double c = cos((d - 180.) / 2. * PI_ / 180.); bl.x.push(360. - 360. * c); br.x.push(360. + 360. * c); bl.y.push(d - 180.); br.y.push(d - 180.); }
    a.lines.push(bl); a.lines.push(br);
    a.x0 = 600; a.x1 = 480; a.xSet = true; setTicksExpand(a, true, dseq(0, 60, 13), strs(RA_LBL, 13));
    a.ylabel = P.inputS.sub(2, P.inputS.len()) + " Interpolated in Sinusoidal RaDec Coordinates";
    a.y0 = -180; a.y1 = 180; a.ySet = true; setTicksExpand(a, false, dseq(-180, 30, 13), strs(DEG90_LBL, 13));
    done(f);
}
static void plot450() {
    Str nm = Str("ezSky450RIR_") + P.inputS + ".png"; if (!gate(450, nm)) return;
    gridRadec(); if (!radecSpanOk(nm)) return;
    const int NX = 781, NY = 361;
    VD X, Y; latticeXY(NX, NY, 0., -180., X, Y);
    VD dm(P.decHalfDeg.n); for (i64 i = 0; i < dm.n; i++) dm[i] = P.decHalfDeg[i] - 180;
    VD zi = griddataLinearLattice(P.raHalfDeg, dm, P.radecPower, 0., -180., NX, NY);
    for (int j = 0; j < NY; j++) for (int i = 720; i < 781; i++) zi[(i64)j * NX + i] = zi[(i64)j * NX + i - 720];
    auto XI = [&](int r, int c) -> double& { return X[(i64)r * NX + c]; };
    auto YI = [&](int r, int c) -> double& { return Y[(i64)r * NX + c]; };
    outln("                         Compare to Grote Reber's 1944 paper:\n                           https://adsabs.harvard.edu/pdf/1944ApJ...100..279R");
    const double pi = PI_, piD2 = pi / 2., piD360 = pi / 360.; const int showSize = 180;
    for (int yh = 1; yh < showSize; yh++) {
        int yP = yh + 180, yF = 180 - yh;
        double yRad = yh * piD360, v = yRad / piD2, c = cos(yRad), c2 = c * c, s = sin(yRad), q = (1. - v * v) / (2. * (s - v)), q2 = q * q;
        for (int xh = 1; xh < showSize; xh++) {
            double xr = xh * piD360, u = xr / piD2, p = (1 - u * u) / (2 * u), p2 = p * p;
            double A = 2 * p2 * q * (q - s) / (p2 + q2), B = 4 * p2 * q2 * c2 / (p2 + q2), delta = -A + sqrt(A * A + B);
            double xw = piD2 * (delta / (2 * p)) / piD360, yw = piD2 * (s - delta / (2 * q)) / piD360;
            if (0 <= xw) {
                int xP = xh + 180, xF = 180 - xh;
                XI(yP, xP) = 180. + xw; YI(yP, xP) = yw; XI(yF, xP) = 180. + xw; YI(yF, xP) = -yw;
                XI(yP, xF) = 180. - xw; YI(yP, xF) = yw; XI(yF, xF) = 180. - xw; YI(yF, xF) = -yw;
                int x6 = xh + 600, x6F = 600 - xh;
                XI(yP, x6) = 600. + xw; YI(yP, x6) = yw; XI(yF, x6) = 600. + xw; YI(yF, x6) = -yw;
                XI(yP, x6F) = 600. - xw; YI(yP, x6F) = yw; XI(yF, x6F) = 600. - xw; YI(yF, x6F) = -yw;
            }
        }
    }
    Vec<char> mask((i64)NX * NY, 0);
    auto M = [&](int r, int c) { if (r < 0) r += NY; mask[(i64)r * NX + c] = 1; };
    for (int x = 0; x < 182; x++) for (int y = 0; y < 182; y++) {
        double dx = XI(y, x) - 180, yw = YI(y, x);
        if (180. * 180. <= dx * dx + yw * yw) { M(y, x); M(-y, x); M(y, 360 - x); M(-y, 360 - x); M(y, 420 + x); M(-y, 420 + x); M(y, 780 - x); M(-y, 780 - x); }
        else break;
    }
    for (int c = 0; c < NX; c++) mask[(i64)360 * NX + c] = 1;
    for (int r = 0; r < NY; r++) for (int c = 360; c < 420; c++) mask[(i64)r * NX + c] = 1;
    for (i64 i = 0; i < zi.n; i++) if (mask[i]) zi[i] = RT_NAN;
    prt("                         before filter np.nanmax(zi) = %s\n                         before filter np.nanmin(zi) = %s\n", pyFloat(nanMax(zi)).c(), pyFloat(nanMin(zi)).c());
    maskNan(zi);
    Figure* f = newFig(nm); Axes& a = f->ax;
    addMesh(a, meshOf(NX, NY, X, Y, zi, 100, false));
    auto rowDots = [&](int r, int c0, int c1) { VD x, y; for (int c = c0; c < c1; c++) { x.push(XI(r, c)); y.push(YI(r, c)); } addScatter(a, dots(x, y, 0.5, 0., "black")); };
    auto colDots = [&](int c, int r0, int r1) { VD x, y; for (int r = r0; r < r1; r++) { x.push(XI(r, c)); y.push(YI(r, c)); } addScatter(a, dots(x, y, 0.5, 0., "black")); };
    for (int y = 20; y < 341; y += 20) { rowDots(y, 1, 360); rowDots(y, 421, 780); }
    int cols[6] = {1, 359, 421, 779, 180, 600}; for (int k = 0; k < 6; k++) colDots(cols[k], 0, 360);
    for (int x = 30; x < 360; x += 30) { colDots(x, 20, 340); colDots(x + 420, 20, 340); }
    a.xTicksSet = true; a.yTicksSet = true;   // ax.set_xticks([]), ax.set_yticks([])
    a.aspectEqual = true; a.x0 = 800; a.x1 = -20; a.xSet = true;
    a.ylabel = P.inputS.sub(2, P.inputS.len()) + " Interpolated Like Grote Reber 1944";
    a.y0 = -180; a.y1 = 180; a.ySet = true;
    done(f);
}

// ---------------------------------------------------------------- Galactic grids and mask
static void loadMakeMask() {
    if (!P.maskInL.n && !P.maskOutName.n) return;
    P.maskGalactic = Vec<char>((i64)361 * 721, 0); Vec<i64> sum((i64)361 * 721, 0);
    for (i64 k = 0; k < P.maskInL.n; k++) {
        outln(Str(" Loading maskGalactic from ") + P.maskInL[k] + " file ...");
        Vec<ZipItem> items; NpyArr arr;
        if (!readZip(P.maskInL[k].c(), items) || !npzGet(items, "maskGalactic", arr)) fatal(Str("Can not read maskGalactic from ") + P.maskInL[k]);
        if (arr.v.n != 361 * 721) fatal(Str("maskGalactic in ") + P.maskInL[k] + " is not 361 x 721");
        for (i64 i = 0; i < arr.v.n; i++) sum[i] += (i64)arr.v[i];
    }
    if (P.maskOutName.n) {
        double N = P.maskOutNS[0], S = P.maskOutNS[1];
        prt(" Modifying Galactic plot mask into %s.npz file ...\n", P.maskOutName[0].c());
        for (int lon = 0; lon < 721; lon++) {
            if (lon % 60 == 0) { prt("\r    maskPlotGalLonHDeg = %d     of 720       ", lon); outFlush(); }
            double l = (lon - 360) / 2. * D2R;
            for (int lat = 0; lat < 361; lat++) {
                double b = (lat - 180) / 2. * D2R;
                V3 e = mulT(ICRS2GAL, sph(l, b)); double ra, dec; unsph(e, ra, dec); dec *= R2D;
                if (S <= dec && dec <= N) sum[(i64)lat * 721 + lon] += 1;
            }
        }
        outln("");
        Str fn = P.maskOutName[0]; if (!fn.lower().endsWith(".npz")) fn += ".npz";
        outln(Str(" Saving maskGalactic to ") + fn + " file ...");
        Vec<u8> body((i64)361 * 721); for (i64 i = 0; i < body.n; i++) body[i] = sum[i] != 0;
        Vec<NpyEntry> items; NpyEntry e; e.name = "maskGalactic"; e.data = npyBytes("|b1", "(361, 721)", body.d, body.n); items.push(e);
        if (!writeNpz(fn.c(), items)) fatal(Str("Can not write ") + fn);
    }
    for (i64 i = 0; i < sum.n; i++) P.maskGalactic[i] = sum[i] != 0;
}
static void gridGalactic() {
    if (P.galDone) return; P.galDone = true;
    outln("\n  ezSkyGridGalactic ================================");
    const int NLAT = 361, NLON = 721; VD cnt((i64)NLAT * NLON, 0.), pw((i64)NLAT * NLON, 0.);
    for (i64 i = 0; i < P.antLen; i++) {
        i64 la = (i64)(P.gLatDeg[i] + P.gLatDeg[i] + 180.5), lo = (i64)(P.gLonDeg[i] + P.gLonDeg[i] + 360.5);
        if (720 <= lo) lo -= 720;
        if (la < 0 || la >= NLAT || lo < 0 || lo >= NLON) continue;
        cnt[la * NLON + lo] += 1; pw[la * NLON + lo] += P.power[i];
    }
    for (int la = 0; la < NLAT; la++) { cnt[(i64)la * NLON + 720] = cnt[(i64)la * NLON]; pw[(i64)la * NLON + 720] = pw[(i64)la * NLON]; }
    for (int la = 0; la < NLAT; la++) for (int lo = 0; lo < NLON; lo++) {
        double c = cnt[(i64)la * NLON + lo];
        if (c != 0) { P.galacticPower.push(pw[(i64)la * NLON + lo] / c); P.galacticGLatHalfDeg.push(la); P.galacticGLonHalfDeg.push(lo); }
    }
    prt("                         len(galacticPower) = %s\n", commas(P.galacticPower.n).c());
    loadMakeMask();
}
static void gridGalacticBox() {
    if (P.galBoxDone) return; P.galBoxDone = true;
    outln("\n  ezSkyGridGalacticBox ================================");
    double loMin = vmin(P.gLonDeg), loMax = vmax(P.gLonDeg), laMin = vmin(P.gLatDeg), laMax = vmax(P.gLatDeg);
    prt("                         gLonDegMin = %s\n                         gLonDegMax = %s\n                         gLatDegMin = %s\n                         gLatDegMax = %s\n", pyFloat(loMin).c(), pyFloat(loMax).c(), pyFloat(laMin).c(), pyFloat(laMax).c());
    double* L = P.xyLim; double* om = P.gLonDegMinMax; double* am = P.gLatDegMinMax;
    if (0. < L[0] && L[0] <= 360.) {
        P.gLonDegPerBox = L[0];
        om[0] = (-180. <= L[2] && L[2] <= 180.) ? L[2] : loMin;
        om[1] = (-180. <= L[3] && L[3] <= 180.) ? L[3] : rmin(loMax, rmin(om[0] + 720. * L[0], 360.));
    } else {
        om[0] = (-180. <= L[2] && L[2] <= 180.) ? L[2] : loMin;
        om[1] = (-180. <= L[3] && L[3] <= 180.) ? L[3] : loMax;
        P.gLonDegPerBox = (om[1] - om[0]) / 720.;
    }
    if (0. < L[1] && L[1] <= 180.) {
        P.gLatDegPerBox = L[1];
        am[0] = (-90. <= L[4] && L[4] <= 90.) ? L[4] : laMin;
        am[1] = (-90. <= L[5] && L[5] <= 90.) ? L[5] : rmin(laMax, rmin(am[0] + 360. * L[1], 180.));
    } else {
        am[0] = (-90. <= L[4] && L[4] <= 90.) ? L[4] : laMin;
        am[1] = (-90. <= L[5] && L[5] <= 90.) ? L[5] : laMax;
        P.gLatDegPerBox = (am[1] - am[0]) / 360.;
    }
    prt("                         gLonDegPerBox      = %s\n                         gLonDegMinMaxL     = [%s, %s]\n                         gLatDegPerBox      = %s\n                         gLatDegMinMaxL     = [%s, %s]\n",
        pyFloat(P.gLonDegPerBox).c(), pyFloat(om[0]).c(), pyFloat(om[1]).c(), pyFloat(P.gLatDegPerBox).c(), pyFloat(am[0]).c(), pyFloat(am[1]).c());
    const int NLON = 722, NLAT = 362; VD cnt((i64)NLAT * NLON, 0.), pw((i64)NLAT * NLON, 0.);
    for (i64 i = 0; i < P.antLen; i++) {
        double lo = P.gLonDeg[i];
        if (lo <= om[1]) {
            i64 xb = (i64)(0.5 * (lo - om[0]) / P.gLonDegPerBox + 0.5); double la = P.gLatDeg[i];
            if (la <= am[1]) {
                i64 yb = (i64)(0.5 * (la - am[0]) / P.gLatDegPerBox + 0.5);
                if (0 <= yb && yb < NLAT && 0 <= xb && xb < NLON) { cnt[yb * NLON + xb] += 1; pw[yb * NLON + xb] += P.power[i]; }
            }
        }
    }
    for (int y = 0; y < NLAT; y++) { cnt[(i64)y * NLON + 360] = cnt[(i64)y * NLON]; pw[(i64)y * NLON + 360] = pw[(i64)y * NLON]; }   // as ezSky250808a.py (column 360)
    for (int y = 0; y < NLAT; y++) for (int x = 0; x < NLON; x++) {
        double c = cnt[(i64)y * NLON + x];
        if (c != 0) { P.galacticPowerBox.push(pw[(i64)y * NLON + x] / c); P.gLatBox.push(y); P.gLonBox.push(x); }
    }
}
static bool galSpanOk(const Str& nm) {
    double a = vmin(P.galacticGLatHalfDeg), b = vmax(P.galacticGLatHalfDeg), c = vmin(P.galacticGLonHalfDeg), d = vmax(P.galacticGLonHalfDeg);
    prt("                         galacticGLatHalfDegMin = %s\n                         galacticGLatHalfDegMax = %s\n                         galacticGLonHalfDegMin = %s\n                         galacticGLonHalfDegMax = %s\n",
        pyFloat(a).c(), pyFloat(b).c(), pyFloat(c).c(), pyFloat(d).c());
    if (a == b) { outln(Str("\n============= WARNING: Can not create the ") + nm + " plot.\n              All this data has only one Galactic Latitude value.\n"); return false; }
    if (c == d) { outln(Str("\n============= WARNING: Can not create the ") + nm + " plot.\n              All this data has only one Galactic Longitude value.\n"); return false; }
    return true;
}
// griddata nearest at the given query points, then gaussian_filter(zi, 9.), then the Galactic mask
static VD galNearestSmooth(const VD& qx, const VD& qy) {
    KdTree kd; kd.build(P.galacticGLonHalfDeg, P.galacticGLatHalfDeg);
    VD zi(qx.n); for (i64 i = 0; i < qx.n; i++) zi[i] = P.galacticPower[kd.nearest(qx[i], qy[i])];
    prt("                         before filter np.nanmax(zi) = %s\n                         before filter np.nanmin(zi) = %s\n", pyFloat(nanMax(zi)).c(), pyFloat(nanMin(zi)).c());
    gaussianFilter2d(zi, 361, 721, 9.);
    double amin = nanMin(zi);
    prt("                         after  filter np.nanmax(zi) = %s\n                         after  filter np.nanmin(zi) = %s\n", pyFloat(nanMax(zi)).c(), pyFloat(amin).c());
    if (P.maskGalactic.n) {
        double v = P.maskValue == -999. ? RT_NAN : (P.maskValue == -998. ? amin : P.maskValue);
        for (i64 i = 0; i < zi.n; i++) if (P.maskGalactic[i]) zi[i] = v;
    }
    return zi;
}
static void galAxes(Axes& a, double xlo, double xhi, double ylo, double yhi, const Str& ylabel) {
    a.x0 = xlo; a.x1 = xhi; a.xSet = true; setTicksExpand(a, true, dseq(720, -60, 13), strs(LON180_LBL, 13));
    a.ylabel = ylabel;
    a.y0 = ylo; a.y1 = yhi; a.ySet = true; setTicksExpand(a, false, dseq(0, 30, 13), strs(DEG90_LBL, 13));
}
static void plot500() {
    Str nm = Str("ezSky500GMI_") + P.inputS + ".png"; if (!gate(500, nm)) return;
    gridGalactic(); if (!galSpanOk(nm)) return;
    VD X, Y; latticeXY(721, 361, 0., 0., X, Y);
    VD zi = galNearestSmooth(X, Y);
    Figure* f = newFig(nm); Axes& a = f->ax;
    addMesh(a, meshOf(721, 361, X, Y, zi, 20, true));
    addMesh(a, meshOf(721, 361, X, Y, zi, 100, false));
    addScatter(a, dots(P.galacticGLonHalfDeg, P.galacticGLatHalfDeg, 0.5, 0., "black"));
    galAxes(a, 720, 0, 0, 360, P.inputS.sub(2, P.inputS.len()) + " Interpolated in Mercator Galactic Coordinates");
    done(f);
    if (P.csv500) writeCsvLonLat(nm.sub(0, nm.len() - 3) + "csv", zi);
    if (P.ballCsv != -999.) writeBallCsv(nm.sub(0, nm.len() - 4) + "Ball.csv", zi, 361, 721);
}
static void plot504() {
    Str nm("ezSky504GMP.png"); if (!gate(504, nm)) return;
    gridGalactic(); if (!galSpanOk(nm)) return;
    Figure* f = newFig(nm); Axes& a = f->ax;
    addScatter(a, dots(P.galacticGLonHalfDeg, P.galacticGLatHalfDeg, 2.0, 0., "red"));
    galAxes(a, 720, 0, 0, 360, "Pointings in Mercator Galactic Coordinates");
    done(f);
}
static void plot505() {
    Str nm = Str("ezSky505GMIL_") + P.inputS + ".png"; if (!gate(505, nm)) return;
    gridGalacticBox();
    if (!P.gLonBox.n) { outln(Str("\n============= WARNING: Can not create the ") + nm + " plot (no data inside ezSkyXYLimL).\n"); return; }
    double xbMin = vmin(P.gLonBox), xbMax = vmax(P.gLonBox), ybMin = vmin(P.gLatBox), ybMax = vmax(P.gLatBox);
    prt("                         gLonBoxMin  = %s\n                         gLonBoxMax  = %s\n                         gLatBoxMin  = %s\n                         gLatBoxMax  = %s\n", pyFloat(xbMin).c(), pyFloat(xbMax).c(), pyFloat(ybMin).c(), pyFloat(ybMax).c());
    if (ybMin == ybMax) { outln(Str("\n============= WARNING: Can not create the ") + nm + " plot.\n              All this data has only one Galactic Latitude value.\n"); return; }
    if (xbMin == xbMax) { outln(Str("\n============= WARNING: Can not create the ") + nm + " plot.\n              All this data has only one Galactic Longitude  value.\n"); return; }
    VD zi = griddataLinearLattice(P.gLonBox, P.gLatBox, P.galacticPowerBox, 0., 0., 721, 361);
    Figure* f = newFig(nm); Axes& a = f->ax; VD X, Y; latticeXY(721, 361, 0., 0., X, Y);
    addMesh(a, meshOf(721, 361, X, Y, zi, 100, false));
    double* om = P.gLonDegMinMax; double* am = P.gLatDegMinMax; double crumb = P.xyLim[6];
    if (crumb != 0) {
        VD cx, cy;
        for (i64 i = 0; i < P.antLen; i++) { double lo = P.gLonDeg[i], la = P.gLatDeg[i]; if (am[0] <= la && la <= am[1] && om[0] <= lo && lo <= om[1]) { cx.push(0.5 * (lo - om[0]) / P.gLonDegPerBox); cy.push(0.5 * (la - am[0]) / P.gLatDegPerBox); } }
        if (crumb > 0) addScatter(a, dots(cx, cy, crumb * 40., 0., "black"));
        else { PLine L; L.x = cx; L.y = cy; L.c = RGB{0, 0, 0}; L.lw = ptPx(1.5); L.marker = 2; L.ms = ptPx(-crumb) * 2; a.lines.push(L); }
    }
    a.xlabel = "Galactic Longitude (Degrees)";
    a.x0 = xbMax; a.x1 = xbMin; a.xSet = true;
    double xMid = (om[0] + om[1]) / 2.; Vec<Str> xl; xl.push(fmt("%.4f", om[0])); xl.push(fmt("%.4f", xMid)); xl.push(fmt("%.4f", om[1]));
    VD xt; xt.push(xbMin); xt.push((xbMin + xbMax) / 2.); xt.push(xbMax); setTicksExpand(a, true, xt, xl);
    a.ylabel = P.inputS.sub(2, P.inputS.len()) + " Interpolated in Galactic Coordinates\nGalactic Latitude (Degrees)";
    a.y0 = ybMin; a.y1 = ybMax; a.ySet = true;
    double yMid = (am[0] + am[1]) / 2.; Vec<Str> yl; yl.push(fmt("%.4f", am[0])); yl.push(fmt("%.4f", yMid)); yl.push(fmt("%.4f", am[1]));
    VD yt; yt.push(ybMin); yt.push((ybMin + ybMax) / 2.); yt.push(ybMax); setTicksExpand(a, false, yt, yl);
    done(f);
}
static void plot510() {
    Str nm = Str("ezSky510GSI_") + P.inputS + ".png"; if (!gate(510, nm)) return;
    gridGalactic(); if (!galSpanOk(nm)) return;
    VD X, Y; latticeXY(721, 361, 0., 0., X, Y);
    VD zi = galNearestSmooth(X, Y);
    for (int la = 0; la < 180; la++) {
        double s = sin(la / 2. * PI_ / 180.);
        for (int lo = 0; lo < 721; lo++) { X[(i64)la * 721 + lo] = (X[(i64)la * 721 + lo] - 360.) * s + 360.; X[(i64)(360 - la) * 721 + lo] = (X[(i64)(360 - la) * 721 + lo] - 360.) * s + 360.; }
    }
    Figure* f = newFig(nm); Axes& a = f->ax;
    addMesh(a, meshOf(721, 361, X, Y, zi, 20, true));
    addMesh(a, meshOf(721, 361, X, Y, zi, 100, false));
    VD sx(P.galacticGLonHalfDeg.n); for (i64 i = 0; i < sx.n; i++) sx[i] = (P.galacticGLonHalfDeg[i] - 360.) * cos(fabs(P.galacticGLatHalfDeg[i] - 180.) * PI_ / 180. / 2.) + 360.;
    addScatter(a, dots(sx, P.galacticGLatHalfDeg, 0.5, 0., "black"));
    galAxes(a, 725, -5, -5, 365, P.inputS.sub(2, P.inputS.len()) + " Interpolated in Sinusoidal Galactic Coordinates");
    done(f);
}
static void plotMollweide(int num) {
    Str nm = num == 520 ? Str("ezSky520GOI_") + P.inputS + ".png" : (num == 522 ? Str("ezSky522GOLat.png") : Str("ezSky523GOLon.png"));
    if (!gate(num, nm)) return;
    if (num == 522 && P.gLatNear == 0.) { outln("   ezSkyGalCrossingGLatNear = 0, no plot"); return; }
    if (num == 523 && P.gLonNear == 0.) { outln("   ezSkyGalCrossingGLonNear = 0, no plot"); return; }
    gridGalactic();
    if (num == 520 && !galSpanOk(nm)) return;
    VD X, Y; latticeXY(721, 361, 0., 0., X, Y);
    const double pie = PI_, piD360 = pie / 360.;
    double theta[181];
    for (int g = 0; g < 181; g++) {
        double gr = g * piD360, t0 = gr, t1 = gr;
        for (int i = 0; i < 50; i++) { t1 = t0 - ((2 * t0 + sin(2 * t0) - pie * sin(gr)) / (4 * cos(t0) * cos(t0))); t0 = t1; }
        theta[g] = t1;
    }
    const double R = 127.3, RS2 = R * sqrt(2.), K = (RS2 + RS2) / pie * piD360;
    auto XI = [&](int r, int c) -> double& { return X[(i64)r * 721 + c]; };
    auto YI = [&](int r, int c) -> double& { return Y[(i64)r * 721 + c]; };
    for (int g = 0; g < 181; g++) {
        double yw = RS2 * sin(theta[g]);
        for (int l = 0; l < 361; l++) {
            double xw = K * l * cos(theta[g]);
            XI(180 + g, 360 + l) = 360 + xw; YI(180 + g, 360 + l) = 180 + yw;
            XI(180 + g, 360 - l) = 360 - xw; YI(180 + g, 360 - l) = 180 + yw;
            XI(180 - g, 360 + l) = 360 + xw; YI(180 - g, 360 + l) = 180 - yw;
            XI(180 - g, 360 - l) = 360 - xw; YI(180 - g, l) = 180 - yw;
        }
    }
    Figure* f = newFig(nm); Axes& a = f->ax; Str ylabel;
    Str in2 = P.inputS.sub(2, P.inputS.len());
    if (num == 520) {
        VD zi = galNearestSmooth(X, Y);
        addMesh(a, meshOf(721, 361, X, Y, zi, 20, true));
        addMesh(a, meshOf(721, 361, X, Y, zi, 100, false));
        if (P.csv520) {
            Str cn = nm.sub(0, nm.len() - 3) + "csv"; OutFile o; if (!o.open(cn.c())) fatal(Str("Can not open ") + cn);
            Str buf; i64 n = X.n;
            for (i64 i = 0; i < n; i++) {
                buf += sci18(-(X[n - 1 - i] / 2. - 180.)); buf += ","; buf += sci18(Y[i] / 2. - 90.); buf += ","; buf += sci18(zi[i]); buf += "\n";
                if (buf.len() > 1 << 20) { o.w(buf); buf = Str(""); }
            }
            o.w(buf); o.close();
        }
        VD sx, sy; for (i64 i = 0; i < P.galacticGLatHalfDeg.n; i++) { int la = (int)P.galacticGLatHalfDeg[i], lo = (int)P.galacticGLonHalfDeg[i]; sx.push(XI(la, lo)); sy.push(YI(la, lo)); }
        addScatter(a, dots(sx, sy, 0.5, 0., "black"));
        ylabel = in2 + " Interpolated in Mollweide Galactic Coordinates";
    } else {
        double cen = num == 522 ? P.gLatCenter : P.gLonCenter, nr = num == 522 ? P.gLatNear : P.gLonNear, base = num == 522 ? 180 : 360;
        i64 hMax = (i64)(base + cen + cen + nr + nr), hMin = (i64)(base + cen + cen - nr - nr);
        VD sx, sy;
        for (i64 i = 0; i < P.galacticGLatHalfDeg.n; i++) {
            int la = (int)P.galacticGLatHalfDeg[i], lo = (int)P.galacticGLonHalfDeg[i]; double v = num == 522 ? la : lo;
            if (hMin <= v && v <= hMax) { sx.push(XI(la, lo)); sy.push(YI(la, lo)); }
        }
        addScatter(a, dots(sx, sy, 10, 0., "red"));
        for (int side = 0; side < 2; side++) { PLine L; L.c = RGB{0, 0, 0}; L.lw = ptPx(0.5); int c = side ? 720 : 0; for (int r = 0; r < 361; r++) { L.x.push(XI(r, c)); L.y.push(YI(r, c)); } a.lines.push(L); }
        ylabel = in2 + " Galactic Crossings\n" + (num == 522 ? Str("ezSkyGalCrossingGLatNear = ") : Str("ezSkyGalCrossingGLonNear = ")) + pyFloat(nr);
    }
    galAxes(a, 725, -5, -5, 365, ylabel);
    done(f);
}

// ---------------------------------------------------------------- main
static int appMain(Vec<Str>& args, const Str& progPath) {
    double startTime = wallSeconds();
    outln("\n         For help, run\n            ezSky -help\n\n=================================================");
    { Str c = ctimeStr(); outln(Str(" Local time = ") + c); }
    outln(Str(" programRevision = ") + PROGRAM_REVISION);
    outln(" BETA software - no guarantees, use at your own risk.  Problems: contact@astronomy.me.uk\n");
    arguments(args, progPath);
    outln(Str(" This C++ command = ") + P.commandString);
    if (P.threads > 0) g_maxThreads = (int)P.threads;
    readDataDir();
    plotPrep();
    plotSamples();
    plot600();
    plotRadecMaps();
    plot400(); plot405(); plot410(); plot450();
    plot500(); plot504(); plot505(); plot510();
    plotMollweide(520); plotMollweide(522); plotMollweide(523);
    saveJoinAll();
    prt("\n ezSkyInput = %lld\n ezSkyPlotRangeL = [%lld, %lld]\n", P.input, P.plotRange[0], P.plotRange[1]);
    double el = wallSeconds() - startTime;
    Str O = Str("\n       Last sample = ") + commas(P.antLen - 1) + "\n\nThat C++ command\n  " + P.commandString + "\n";
    O += fmt(" took %lld seconds = %1.1f minutes\n", (i64)el, el / 60.);
    { Str c = ctimeStr(); O += Str(" Now = ") + c.sub(0, c.len() - 5) + "\n"; }
    O += Str("\n programRevision = ") + PROGRAM_REVISION + "\n";
    outln(O);
    outln("\n\n\n\n\n       The Society of Amateur Radio Astronomers (SARA)\n                    radio-astronomy.org\n\n\n\n\n");
    outFlush(); return 0;
}
#include "../common/app.h"
