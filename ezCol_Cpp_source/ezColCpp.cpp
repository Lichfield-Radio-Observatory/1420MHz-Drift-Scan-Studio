// ezCol251226aCpp241226V1-2  -  C++ port of Ted Cline's ezCol251226a.py (ezRA - Easy Radio Astronomy data collector)
// https://github.com/tedcline/ezRA   Copyright (c) 2025 Ted Cline (original Python), GPL-3.0-or-later.
// C++ port (c) 2026 Andrew Thornett, astronomy.me.uk, for 1420MHz Drift Scan Studio. GPL-3.0-or-later. BETA.
//
// Same arguments, same ezDefaults.txt handling and the same ezRA .txt data files as ezCol251226a.py:
//   rmsSpectrum[k] = sqrt( mean over ezColIntegQty readings of |FFT(readings of freqBinQty IQ samples)|^2 ),
//   fftshifted, IQ = (byte - 127.5) / 127.5 as pyrtlsdr gives them, no window - so values match the Python program.
// Faster because the samples are read from the SDR in large blocks (not 256 at a time) and summed in C++.
// No matplotlib dashboard: a status line per sample is printed instead (and a spectrum line for the GUI).
// Extra arguments (not in the Python program):
//   -ezColDriver rtlsdr|soapy|test   receiver library (default rtlsdr; soapy = SoapySDR, e.g. SDRplay)
//   -ezColSoapyArgs driver=sdrplay   SoapySDR device arguments
//   -ezColDeviceIndex 0              RTL-SDR device index
//   -ezColIntegSec 120               integrate for this many seconds per sample instead of ezColIntegQty readings
//   -ezColGuiSpec 1                  print "@SPEC" lines (for the GUI live spectrum)
//   -ezColTimeStampMid 1             time stamps mark the MIDDLE of each spectrum's integration (default 0: the
//                                    end, as ezCol251226a.py)
//   -ezColLegacyFreqMax 1            freqMin / freqMax exactly as ezCol251226a.py writes them (centre -+
//                                    bandwidth/2, 6 significant figures) instead of the first and last channel centres
//   -ezColTestTone 0.3               test driver only: add a steady tone this many MHz above the antenna centre
//                                    frequency (to check the frequency axis)
// Commands on standard input (one per line): stop, newfile, idle, tofile, integ N, integsec S, coord T C0 C1.
//
// V1-1 (9 Dec 2026, 1420MHz Drift Scan Studio V7.0 - independent audit findings A05, A12, A13):
//   - ends at once after "@DONE" even when standard input is still open (A05): no static clean-up can wait for
//     the thread reading the commands; Ctrl+C, closing the window and "stop" all end through the same clean-up
//   - every way out (normal end, stop, fatal error) closes the data file, switches the bias tee off if it was
//     switched on, and closes the receiver; "@STOPPING" acknowledges a stop command (A12)
//   - the receiver's sample rate, frequency, gain mode and gain are checked, and the actual sample rate and
//     frequency read back where the library can; a failed relay command stops the program (the data would be
//     labelled antenna / reference wrongly); a failed write (disk full) stops it with a message (A12)
//   - the frequency axis (A13): freqMin / freqMax are now the centres of the first and last FFT channels, to 1 Hz,
//     as the Studio's own ezColGR-AMT capture writes them (centre - rate/2 and centre + rate/2 - rate/N).
//     ezCol251226a.py writes centre -+ bandwidth/2 with 6 significant figures (1419.205 MHz as 1419.2), so a
//     program spreading the N channels evenly between them puts them up to a channel width out.
//     -ezColLegacyFreqMax 1 writes them as before; either way "# freqBinCentres first last" gives the centres.
//   - the data files also say the actual sample rate, the FFT length and scaling, whether a time stamp marks the
//     end (as ezCol) or the middle of the integration and how long it was; test-signal files say they are not a
//     real observation

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <string>
#include <vector>
#include <complex>
#include <chrono>
#include <thread>
#include <mutex>
#include <atomic>
#include <ctime>
#include <algorithm>
#include <iostream>
#include <sys/stat.h>
#include <csignal>
static const double PI_ = 3.14159265358979323846;
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#define DLHANDLE HMODULE
#else
#include <dlfcn.h>
#include <unistd.h>
#define DLHANDLE void *
#endif

static const char *PROGRAM_REVISION = "ezCol251226aCpp241226V1-2";

// ------------------------------------------------------------------ arguments (as in ezCol251226a.py)
struct Args {
    std::string commandString;
    double obsLat = 39.8282, obsLon = -98.5696, obsAmsl = 563.88;
    std::string obsName = "defaultKS", fileNamePrefix;
    double centerFreqAnt = 1420.405, centerFreqRef = 0, bandWidth = 2.400;
    int freqBinQtyBits = 8;
    double gain = 999.9;
    int biasTeeOn = -1, antBtwnRef = 1;
    double azDeg = 180.0, elDeg = 45.0, raH = 11.3, decDeg = 40.0, gLatDeg = 0.0, gLonDeg = 30.0;
    int coordType = 0;
    int verbose = 0, dashboard = 1, dispGrid = 0, usbRelay = 0;
    long long integQty = 31000;
    int textFontSize = 10;
    long long sampleMax = 9223372036854775807LL;
    double secMax = 9.223372036854775807e18;
    int refAction = 0;
    double yLim0 = 0.0, yLim1 = 1.0;
    // extras
    std::string driver = "rtlsdr", soapyArgs = "";
    int deviceIndex = 0, guiSpec = 0;
    double integSec = 0.0;
    int timeStampMid = 0;                 // V1-1
    int legacyFreqMax = 0;                // V1-1: 1 = freqMin / freqMax exactly as ezCol251226a.py writes them
    double testTone = 0.0;                // V1-1 (MHz above the antenna centre, test driver)
};
static Args A;

static std::string lower(std::string s) { for (auto &c : s) c = (char)tolower((unsigned char)c); return s; }
static void cleanup(const char *why);        // V1-1: closes the file, bias tee off, receiver closed
static void ring_exit(const std::string &msg) {
    printf("\n\n\n\n\n ========== FATAL ERROR: %s\n\n\n\n\n\a\n", msg.c_str());
    fflush(stdout);
    cleanup("after the error");
    printf("@DONE error\n");
    fflush(stdout);
    std::_Exit(1);                      // V1-1 (A05): no static clean-up that could wait for the input thread
}

static void printUsage() {
    printf("\n\n##############################################################################################\n\n");
    printf("USAGE:\n  %s [optional arguments]\n\n", PROGRAM_REVISION);
    printf("  C++ version of the ezRA project ezCol data Collector (ezCol251226a.py),\n");
    printf("  to record radio to \"data\" directory frequency spectrum data ezRA .txt files.\n\n");
    printf("  Same arguments as ezCol.py (-ezRAObsLat -ezRAObsLon -ezRAObsAmsl -ezRAObsName -ezColFileNamePrefix\n");
    printf("  -ezColCenterFreqAnt -ezColCenterFreqRef -ezColBandWidth -ezColFreqBinQtyBits -ezColGain -ezColBiasTeeOn\n");
    printf("  -ezColAntBtwnRef -ezColAzDeg -ezColElDeg -ezColRaH -ezColDecDeg -ezColGLatDeg -ezColGLonDeg -ezColVerbose\n");
    printf("  -ezColDashboard -ezColDispGrid -ezColUsbRelay -ezColIntegQty -ezColTextFontSize -ezColSampleMax\n");
    printf("  -ezColSecMax -ezColRefAction -ezColYLimL -ezDefaultsFile -eX...), plus:\n");
    printf("    -ezColDriver rtlsdr|soapy|test   -ezColSoapyArgs driver=sdrplay   -ezColDeviceIndex 0\n");
    printf("    -ezColIntegSec 120 (seconds per sample instead of ezColIntegQty)   -ezColGuiSpec 1\n");
    printf("    -ezColTimeStampMid 1 (time stamps at the middle of each integration)   -ezColTestTone 0.3 (test driver)\n");
    printf("    -ezColLegacyFreqMax 1 (freqMin / freqMax as ezCol251226a.py: centre -+ bandwidth/2)\n\n");
    printf("       The Society of Amateur Radio Astronomers (SARA)\n                    radio-astronomy.org\n\n");
    exit(0);
}

// one argument word (lower-case key) with its values; returns how many values were used, -1 if unknown ezCol
static int apply_arg(const std::string &key0, const std::vector<std::string> &v, const std::string &where) {
    std::string k = lower(key0);
    auto need = [&](size_t n) { if (v.size() < n) ring_exit(where + " argument " + key0 + " needs a value"); };
    auto addcs = [&](size_t n) { A.commandString += " " + key0; for (size_t i = 0; i < n; i++) A.commandString += " " + v[i]; };
    auto F = [&](int i) { return atof(v[i].c_str()); };
    auto I = [&](int i) { return atoll(v[i].c_str()); };
#define S1(name, stmt) if (k == lower(name)) { need(1); stmt; addcs(1); return 1; }
    S1("-ezRAObsName", A.obsName = v[0])
    S1("-ezRAObsLat", A.obsLat = F(0))
    S1("-ezRAObsLon", A.obsLon = F(0))
    S1("-ezRAObsAmsl", A.obsAmsl = F(0))
    S1("-ezColFileNamePrefix", A.fileNamePrefix = v[0])
    S1("-ezColFreqBinQtyBits", A.freqBinQtyBits = (int)I(0))
    S1("-ezColBiasTeeOn", A.biasTeeOn = (int)I(0))
    S1("-ezColAntBtwnRef", A.antBtwnRef = (int)I(0))
    S1("-ezColVerbose", A.verbose = (int)I(0))
    S1("-ezColDashboard", A.dashboard = (int)I(0))
    S1("-ezColDispGrid", A.dispGrid = (int)I(0))
    S1("-ezColUsbRelay", A.usbRelay = (int)I(0))
    S1("-ezColIntegQty", A.integQty = I(0))
    S1("-ezColTextFontSize", A.textFontSize = (int)I(0))
    S1("-ezColSampleMax", A.sampleMax = I(0))
    S1("-ezColSecMax", A.secMax = F(0))
    S1("-ezColRefAction", A.refAction = (int)I(0))
    S1("-ezColCenterFreqAnt", A.centerFreqAnt = F(0))
    S1("-ezColCenterFreqRef", A.centerFreqRef = F(0))
    S1("-ezColBandWidth", A.bandWidth = F(0))
    S1("-ezColAzimuth", (A.azDeg = F(0), A.coordType = 0))
    S1("-ezColAzDeg", (A.azDeg = F(0), A.coordType = 0))
    S1("-ezColElevation", (A.elDeg = F(0), A.coordType = 0))
    S1("-ezColElDeg", (A.elDeg = F(0), A.coordType = 0))
    S1("-ezColRaH", (A.raH = F(0), A.coordType = 1))
    S1("-ezColDecDeg", (A.decDeg = F(0), A.coordType = 1))
    S1("-ezColGLatDeg", (A.gLatDeg = F(0), A.coordType = 2))
    S1("-ezColGLonDeg", (A.gLonDeg = F(0), A.coordType = 2))
    S1("-ezColGain", A.gain = F(0))
    S1("-ezColDriver", A.driver = lower(v[0]))
    S1("-ezColSoapyArgs", A.soapyArgs = v[0])
    S1("-ezColDeviceIndex", A.deviceIndex = (int)I(0))
    S1("-ezColIntegSec", A.integSec = F(0))
    S1("-ezColGuiSpec", A.guiSpec = (int)I(0))
    S1("-ezColTimeStampMid", A.timeStampMid = (int)I(0))
    S1("-ezColTestTone", A.testTone = F(0))
    S1("-ezColLegacyFreqMax", A.legacyFreqMax = (int)I(0))
#undef S1
    if (k == lower("-ezColYLimL")) { need(2); A.yLim0 = F(0); A.yLim1 = F(1); addcs(2); return 2; }
    if (k.size() >= 6 && k.substr(0, 6) == "-ezcol") return -1;
    return 0;
}

static void argumentsFile(const std::string &fn) {
    printf("\n   ezColArgumentsFile(%s) ===============\n", fn.c_str());
    FILE *f = fopen(fn.c_str(), "r");
    if (!f) return;
    printf("      success opening %s\n", fn.c_str());
    char buf[8192];
    while (fgets(buf, sizeof buf, f)) {
        std::vector<std::string> w;
        std::string cur;
        for (char *c = buf; *c; c++) {
            if (*c == ' ' || *c == '\t' || *c == '\r' || *c == '\n') { if (!cur.empty()) w.push_back(cur); cur.clear(); }
            else cur += *c;
        }
        if (!cur.empty()) w.push_back(cur);
        if (w.empty() || w[0][0] == '#') continue;
        std::string k = lower(w[0]);
        if (k == "-ezdefaultsend") break;
        std::vector<std::string> vals(w.begin() + 1, w.end());
        if (apply_arg(w[0], vals, "Defaults file ( " + fn + " )") < 0)
            ring_exit("Defaults file ( " + fn + " )\n has this line's unrecognized first word:\n" + w[0]);
    }
    fclose(f);
}

static std::string exe_dir(const char *argv0) {
#ifdef _WIN32
    (void)argv0;
    char p[MAX_PATH]; GetModuleFileNameA(NULL, p, MAX_PATH); std::string s(p);
    size_t i = s.find_last_of("\\/"); return i == std::string::npos ? "." : s.substr(0, i);
#else
    char p[4096]; ssize_t n = readlink("/proc/self/exe", p, sizeof p - 1);
    std::string s = n > 0 ? std::string(p, n) : std::string(argv0);
    size_t i = s.find_last_of('/'); return i == std::string::npos ? "." : s.substr(0, i);
#endif
}
#ifdef _WIN32
static const char SEP = '\\';
#else
static const char SEP = '/';
#endif

static void arguments(int argc, char **argv) {
    A.commandString = argv[0];
    argumentsFile(exe_dir(argv[0]) + SEP + "ezDefaults.txt");
    argumentsFile("ezDefaults.txt");
    printf("\n   ezColArgumentsCommandLine ===============\n");
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i], al = lower(a);
        if (al == "-help" || al == "--help" || al == "-h" || al == "--h") printUsage();
        if (al.size() >= 2 && al.substr(0, 2) == "-e") {
            if (al == "-ezdefaultsfile") {
                if (i + 1 >= argc) ring_exit("-ezDefaultsFile needs a file name");
                argumentsFile(argv[i + 1]);
                A.commandString += " " + a + " " + argv[i + 1];
                i++;
                continue;
            }
            if ((al.size() >= 3 && al.substr(0, 3) == "-ex") || (al.size() >= 5 && al.substr(0, 5) == "-ezez")) {
                A.commandString += " " + a;
                continue;
            }
            std::vector<std::string> vals;
            for (int j = i + 1; j < argc && j < i + 3; j++) vals.push_back(argv[j]);
            int used = apply_arg(a, vals, "Command line");
            if (used < 0) ring_exit(std::string("Command line has this unrecognized word:\n") + a);
            i += used;
        }
    }
    if (A.biasTeeOn < -1 || A.biasTeeOn > 1) ring_exit(std::to_string(A.biasTeeOn) + " is an unrecognized value for ezColBiasTeeOn");
    int okr[] = {0, 11, 15, 21, 22, 29};
    if (std::find(std::begin(okr), std::end(okr), A.usbRelay) == std::end(okr))
        ring_exit(std::to_string(A.usbRelay) + " is an unrecognized value for ezColUsbRelay");
    if (A.antBtwnRef < 1) ring_exit(std::to_string(A.antBtwnRef) + " is an invalid value for ezColAntBtwnRef");
    if (A.secMax < 0) ring_exit("ezColSecMax is invalid");
    if (A.refAction < 0 || A.refAction > 2) ring_exit("ezColRefAction is unrecognized");
    if (A.freqBinQtyBits < 4 || A.freqBinQtyBits > 16) ring_exit("ezColFreqBinQtyBits must be 4 to 16");
    if (A.fileNamePrefix.empty()) {
        std::string n = A.obsName; size_t s = n.find_first_of(" \t"); A.fileNamePrefix = n.substr(0, s);
    }
    if (A.centerFreqRef == 0 && A.usbRelay) A.centerFreqRef = A.centerFreqAnt;
}

// Python's repr() of a float (shortest round-trip), as ezCol writes str(float)
static std::string pyrepr(double x) {
    char b[64];
    for (int p = 1; p <= 17; p++) {
        snprintf(b, sizeof b, "%.*g", p, x);
        if (atof(b) == x) break;
    }
    std::string s(b);
    size_t e = s.find('e');
    if (e != std::string::npos) {           // Python: 1e+20 -> '1e+20', 1.5e-05 -> '1.5e-05'
        std::string m = s.substr(0, e), ex = s.substr(e + 1);
        char sg = ex[0]; std::string d = ex.substr(1);
        while (d.size() > 1 && d[0] == '0') d.erase(0, 1);
        if (d.size() < 2) d = "0" + d;
        return m + "e" + sg + d;
    }
    if (s.find('.') == std::string::npos && s.find("inf") == std::string::npos && s.find("nan") == std::string::npos) s += ".0";
    return s;
}
static std::string fmt_g(double x) { char b[64]; snprintf(b, sizeof b, "%g", x); return b; }
static std::string fmt_9g(double x) {      // Python f'{x:.9g}'
    char b[64]; snprintf(b, sizeof b, "%.9g", x);
    std::string s(b);
    size_t e = s.find('e');
    if (e != std::string::npos) {
        std::string m = s.substr(0, e), ex = s.substr(e + 1);
        char sg = ex[0]; std::string d = ex.substr(1);
        while (d.size() > 2 && d[0] == '0') d.erase(0, 1);
        s = m + "e" + sg + d;
    }
    return s;
}

// ------------------------------------------------------------------ dynamic library loading
static DLHANDLE dl_open(const std::vector<std::string> &names, std::string &tried) {
    for (auto &n : names) {
#ifdef _WIN32
        DLHANDLE h = LoadLibraryA(n.c_str());
#else
        DLHANDLE h = dlopen(n.c_str(), RTLD_NOW);
#endif
        tried += "\n   " + n + (h ? "  (loaded)" : "");
        if (h) return h;
    }
    return nullptr;
}
static void *dl_sym(DLHANDLE h, const char *s) {
#ifdef _WIN32
    return (void *)GetProcAddress(h, s);
#else
    return dlsym(h, s);
#endif
}
static std::vector<std::string> lib_names(const std::string &win, const std::vector<std::string> &nix) {
    std::vector<std::string> out;
#ifdef _WIN32
    (void)nix;                          // V1-1: the Linux library names are not used here
    std::string ed = exe_dir("");
    out.push_back(ed + "\\" + win);
    const char *cp = getenv("CONDA_PREFIX");
    if (cp) out.push_back(std::string(cp) + "\\Library\\bin\\" + win);
    for (const char *d : {"C:\\ProgramData\\radioconda\\Library\\bin\\", "C:\\radioconda\\Library\\bin\\"}) out.push_back(std::string(d) + win);
    const char *up = getenv("USERPROFILE");
    if (up) out.push_back(std::string(up) + "\\radioconda\\Library\\bin\\" + win);
    out.push_back(win);
#else
    (void)win;                          // V1-1: the Windows library name is not used here
    const char *cp = getenv("CONDA_PREFIX");
    for (auto &n : nix) { if (cp) out.push_back(std::string(cp) + "/lib/" + n); out.push_back(n); }
#endif
    return out;
}

// ------------------------------------------------------------------ receivers
struct Receiver {
    virtual ~Receiver() {}
    virtual void set_freq(double hz) = 0;
    // fill out with n complex samples scaled like pyrtlsdr ((b - 127.5) / 127.5)
    virtual void read(std::complex<float> *out, size_t n) = 0;
    double gain_db = 0;
    double actual_rate = 0;             // V1-1: as read back from the receiver (0 = not known)
    virtual void bias_tee(int on) { (void)on; }
    virtual void close() {}
};

static Receiver *g_rx = nullptr;       // V1-1: the open receiver, for the clean-up (set once it is open)
static bool g_bias_on = false;          // V1-1: the bias tee was switched on
struct RtlReceiver : Receiver {
    typedef void rtlsdr_dev_t;
    uint32_t (*get_device_count)();
    const char *(*get_device_name)(uint32_t);
    int (*open_)(rtlsdr_dev_t **, uint32_t);
    int (*close_)(rtlsdr_dev_t *);
    int (*set_sample_rate)(rtlsdr_dev_t *, uint32_t);
    int (*set_center_freq)(rtlsdr_dev_t *, uint32_t);
    int (*set_tuner_gain_mode)(rtlsdr_dev_t *, int);
    int (*get_tuner_gains)(rtlsdr_dev_t *, int *);
    int (*set_tuner_gain)(rtlsdr_dev_t *, int);
    int (*get_tuner_gain)(rtlsdr_dev_t *);
    int (*reset_buffer)(rtlsdr_dev_t *);
    int (*read_sync)(rtlsdr_dev_t *, void *, int, int *);
    int (*set_bias_tee)(rtlsdr_dev_t *, int);
    uint32_t (*get_center_freq)(rtlsdr_dev_t *) = nullptr;     // V1-1: read back where the library has them
    uint32_t (*get_sample_rate)(rtlsdr_dev_t *) = nullptr;
    rtlsdr_dev_t *dev = nullptr;
    std::vector<uint8_t> buf;
    float lut[256];
    template <class T> void need(DLHANDLE h, T &f, const char *n) {
        f = (T)dl_sym(h, n);
        if (!f) ring_exit(std::string("rtlsdr library has no ") + n);
    }
    RtlReceiver(uint32_t rate, double freq, double gain, int idx) {
        std::string tried;
        DLHANDLE h = dl_open(lib_names("rtlsdr.dll", {"librtlsdr.so.0", "librtlsdr.so", "librtlsdr.so.2"}), tried);
        if (!h) ring_exit("could not load the RTL-SDR library (rtlsdr.dll / librtlsdr.so). Tried:" + tried +
                          "\n Run from the radioconda prompt, or put rtlsdr.dll next to this program.");
        need(h, get_device_count, "rtlsdr_get_device_count"); need(h, get_device_name, "rtlsdr_get_device_name");
        need(h, open_, "rtlsdr_open"); need(h, close_, "rtlsdr_close");
        need(h, set_sample_rate, "rtlsdr_set_sample_rate"); need(h, set_center_freq, "rtlsdr_set_center_freq");
        need(h, set_tuner_gain_mode, "rtlsdr_set_tuner_gain_mode"); need(h, get_tuner_gains, "rtlsdr_get_tuner_gains");
        need(h, set_tuner_gain, "rtlsdr_set_tuner_gain"); need(h, get_tuner_gain, "rtlsdr_get_tuner_gain");
        need(h, reset_buffer, "rtlsdr_reset_buffer"); need(h, read_sync, "rtlsdr_read_sync");
        set_bias_tee = (int (*)(rtlsdr_dev_t *, int))dl_sym(h, "rtlsdr_set_bias_tee");
        get_center_freq = (uint32_t (*)(rtlsdr_dev_t *))dl_sym(h, "rtlsdr_get_center_freq");
        get_sample_rate = (uint32_t (*)(rtlsdr_dev_t *))dl_sym(h, "rtlsdr_get_sample_rate");
        uint32_t n = get_device_count();
        if (n == 0) ring_exit("no RTL-SDR found. Is it plugged in, with the WinUSB driver (Zadig), and not in use by another program?");
        if ((uint32_t)idx >= n) ring_exit("RTL-SDR device index too large");
        printf("RTL-SDR %d: %s\n", idx, get_device_name(idx));
        if (open_(&dev, idx) < 0) ring_exit("could not open the RTL-SDR (in use by another program?)");
        g_rx = this;
        // V1-1 (A12): every setting is checked
        if (set_sample_rate(dev, rate) < 0) ring_exit("the RTL-SDR refused the sample rate " + std::to_string(rate) + " Hz");
        if (set_center_freq(dev, (uint32_t)freq) < 0) ring_exit("the RTL-SDR refused the frequency " + fmt_g(freq) + " Hz");
        if (get_sample_rate) {
            double got = get_sample_rate(dev);
            actual_rate = got;
            if (fabs(got - rate) > 0.005 * rate)
                ring_exit("the RTL-SDR runs at " + fmt_g(got) + " samples/s, not " + std::to_string(rate) +
                          " - the frequency axis would be wrong; choose another bandwidth");
            if (got != rate) printf("RTL-SDR sample rate is %s samples/s (asked for %u)\n", fmt_g(got).c_str(), rate);
        }
        check_freq(freq);
        // as pyrtlsdr set_gain(): manual gain, nearest valid gain to 10*gain
        int ng = get_tuner_gains(dev, nullptr);
        std::vector<int> gs(std::max(ng, 1));
        if (ng > 0) get_tuner_gains(dev, gs.data());
        int best = ng > 0 ? gs[0] : 0;
        for (int i = 0; i < ng; i++) if (fabs(10 * gain - gs[i]) < fabs(10 * gain - best)) best = gs[i];
        if (set_tuner_gain_mode(dev, 1) < 0) ring_exit("the RTL-SDR refused manual gain");
        if (set_tuner_gain(dev, best) < 0) ring_exit("the RTL-SDR refused the gain " + fmt_g(best / 10.0) + " dB");
        gain_db = get_tuner_gain(dev) / 10.0;
        printf("sdr.valid_gains_db = [");
        for (int i = 0; i < ng; i++) printf("%s%g", i ? ", " : "", gs[i] / 10.0);
        printf("]\nsdr.gain = %s\n", pyrepr(gain_db).c_str());
        if (reset_buffer(dev) < 0) ring_exit("the RTL-SDR buffer could not be reset");
        for (int i = 0; i < 256; i++) lut[i] = (float)((i - 127.5) / 127.5);
    }
    void check_freq(double hz) {
        if (!get_center_freq) return;
        double got = get_center_freq(dev);
        if (fabs(got - hz) > 1000.0) printf("============ RTL-SDR tuned to %s Hz, not %s Hz\n", fmt_g(got).c_str(), fmt_g(hz).c_str());
    }
    void set_freq(double hz) override {
        if (set_center_freq(dev, (uint32_t)hz) < 0) ring_exit("the RTL-SDR refused the frequency " + fmt_g(hz) + " Hz");
        // throw away what was buffered at the old frequency
        std::vector<uint8_t> junk(16384); int got = 0;
        read_sync(dev, junk.data(), (int)junk.size(), &got);
    }
    void read(std::complex<float> *out, size_t n) override {
        size_t want = 2 * n, done = 0;
        if (buf.size() < want) buf.resize(want);
        while (done < want) {
            int chunk = (int)std::min<size_t>(want - done, 262144);
            chunk = std::max(512, (chunk + 511) / 512 * 512);
            if ((size_t)chunk > want - done && buf.size() < done + chunk) buf.resize(done + chunk);
            int got = 0;
            if (read_sync(dev, buf.data() + done, chunk, &got) < 0 || got <= 0) ring_exit("RTL-SDR read failed (unplugged?)");
            done += got;
        }
        for (size_t i = 0; i < n; i++) out[i] = std::complex<float>(lut[buf[2 * i]], lut[buf[2 * i + 1]]);
    }
    void bias_tee(int on) override {
        if (!set_bias_tee || set_bias_tee(dev, on) < 0) printf("============ Could not set SDR BiasTee voltage\n");
        else printf("SDR BiasTee voltage %s\n", on ? "ON" : "OFF");
    }
    void close() override { if (dev) close_(dev); dev = nullptr; }
};

struct SoapyReceiver : Receiver {
    typedef void Dev; typedef void Stream;
    struct Kwargs { size_t size; char **keys; char **vals; };
    Dev *(*makeStrArgs)(const char *);
    int (*unmake)(Dev *);
    int (*setSampleRate)(Dev *, int, size_t, double);
    int (*setFrequency)(Dev *, int, size_t, double, const Kwargs *);
    int (*setGain)(Dev *, int, size_t, double);
    double (*getGain)(Dev *, int, size_t);
    Stream *(*setupStream08)(Dev *, int, const char *, const size_t *, size_t, const Kwargs *);
    int (*setupStream07)(Dev *, Stream **, int, const char *, const size_t *, size_t, const Kwargs *);
    int (*activateStream)(Dev *, Stream *, int, long long, size_t);
    int (*readStream)(Dev *, Stream *, void *const *, size_t, int *, long long *, long);
    int (*deactivateStream)(Dev *, Stream *, int, long long);
    int (*closeStream)(Dev *, Stream *);
    const char *(*lastError)();
    const char *(*abi)();
    int (*writeSetting)(Dev *, const char *, const char *);
    double (*getSampleRate)(Dev *, int, size_t) = nullptr;            // V1-1: read back
    double (*getFrequency)(Dev *, int, size_t) = nullptr;
    Dev *dev = nullptr; Stream *st = nullptr;
    SoapyReceiver(double rate, double freq, double gain, const std::string &args) {
        std::string tried;
        DLHANDLE h = dl_open(lib_names("SoapySDR.dll", {"libSoapySDR.so.0.8", "libSoapySDR.so"}), tried);
        if (!h) ring_exit("could not load the SoapySDR library. Tried:" + tried);
        makeStrArgs = (Dev * (*)(const char *)) dl_sym(h, "SoapySDRDevice_makeStrArgs");
        unmake = (int (*)(Dev *))dl_sym(h, "SoapySDRDevice_unmake");
        setSampleRate = (int (*)(Dev *, int, size_t, double))dl_sym(h, "SoapySDRDevice_setSampleRate");
        setFrequency = (int (*)(Dev *, int, size_t, double, const Kwargs *))dl_sym(h, "SoapySDRDevice_setFrequency");
        setGain = (int (*)(Dev *, int, size_t, double))dl_sym(h, "SoapySDRDevice_setGain");
        getGain = (double (*)(Dev *, int, size_t))dl_sym(h, "SoapySDRDevice_getGain");
        activateStream = (int (*)(Dev *, Stream *, int, long long, size_t))dl_sym(h, "SoapySDRDevice_activateStream");
        readStream = (int (*)(Dev *, Stream *, void *const *, size_t, int *, long long *, long))dl_sym(h, "SoapySDRDevice_readStream");
        deactivateStream = (int (*)(Dev *, Stream *, int, long long))dl_sym(h, "SoapySDRDevice_deactivateStream");
        closeStream = (int (*)(Dev *, Stream *))dl_sym(h, "SoapySDRDevice_closeStream");
        lastError = (const char *(*)())dl_sym(h, "SoapySDRDevice_lastError");
        abi = (const char *(*)())dl_sym(h, "SoapySDR_getABIVersion");
        writeSetting = (int (*)(Dev *, const char *, const char *))dl_sym(h, "SoapySDRDevice_writeSetting");
        getSampleRate = (double (*)(Dev *, int, size_t))dl_sym(h, "SoapySDRDevice_getSampleRate");
        getFrequency = (double (*)(Dev *, int, size_t))dl_sym(h, "SoapySDRDevice_getFrequency");
        void *ss = dl_sym(h, "SoapySDRDevice_setupStream");
        if (!makeStrArgs || !setSampleRate || !setFrequency || !ss || !readStream) ring_exit("SoapySDR library is incomplete");
        std::string ver = abi ? abi() : "0.8";
        printf("SoapySDR ABI %s, device args \"%s\"\n", ver.c_str(), args.c_str());
        dev = makeStrArgs(args.c_str());
        if (!dev) ring_exit(std::string("SoapySDR could not open the device: ") + (lastError ? lastError() : ""));
        g_rx = this;
        // V1-1 (A12): every setting is checked, the rate and frequency read back
        auto err = [&]() { return std::string(lastError ? lastError() : ""); };
        if (setSampleRate(dev, 1, 0, rate) != 0) ring_exit("SoapySDR refused the sample rate " + fmt_g(rate) + ": " + err());
        if (setFrequency(dev, 1, 0, freq, nullptr) != 0) ring_exit("SoapySDR refused the frequency " + fmt_g(freq) + ": " + err());
        if (gain < 900 && setGain && setGain(dev, 1, 0, gain) != 0) ring_exit("SoapySDR refused the gain " + fmt_g(gain) + ": " + err());
        if (getSampleRate) {
            double got = getSampleRate(dev, 1, 0);
            actual_rate = got;
            if (got > 0 && fabs(got - rate) > 0.005 * rate)
                ring_exit("the receiver runs at " + fmt_g(got) + " samples/s, not " + fmt_g(rate) +
                          " - the frequency axis would be wrong; choose another bandwidth");
        }
        if (getFrequency) {
            double got = getFrequency(dev, 1, 0);
            if (fabs(got - freq) > 1000.0) printf("============ receiver tuned to %s Hz, not %s Hz\n", fmt_g(got).c_str(), fmt_g(freq).c_str());
        }
        gain_db = getGain ? getGain(dev, 1, 0) : gain;
        size_t ch = 0;
        if (ver.rfind("0.7", 0) == 0) {
            setupStream07 = (int (*)(Dev *, Stream **, int, const char *, const size_t *, size_t, const Kwargs *))ss;
            if (setupStream07(dev, &st, 1, "CF32", &ch, 1, nullptr) != 0) st = nullptr;
        } else {
            setupStream08 = (Stream * (*)(Dev *, int, const char *, const size_t *, size_t, const Kwargs *)) ss;
            st = setupStream08(dev, 1, "CF32", &ch, 1, nullptr);
        }
        if (!st) ring_exit(std::string("SoapySDR stream failed: ") + (lastError ? lastError() : ""));
        if (activateStream(dev, st, 0, 0, 0) != 0) ring_exit("SoapySDR could not start the stream: " + err());
        printf("sdr.gain = %s\n", pyrepr(gain_db).c_str());
    }
    void set_freq(double hz) override {
        if (setFrequency(dev, 1, 0, hz, nullptr) != 0) ring_exit("SoapySDR refused the frequency " + fmt_g(hz) + " Hz");
        std::vector<std::complex<float>> junk(16384);
        read(junk.data(), junk.size());
    }
    void read(std::complex<float> *out, size_t n) override {
        size_t done = 0;
        int fails = 0;
        while (done < n) {
            void *b[1] = {out + done}; int flags = 0; long long t = 0;
            int r = readStream(dev, st, b, n - done, &flags, &t, 1000000);
            if (r < 0) { if (++fails > 50) ring_exit("SoapySDR read failed repeatedly"); continue; }
            done += r;
        }
    }
    void bias_tee(int on) override {
        if (writeSetting && writeSetting(dev, "biastee", on ? "true" : "false") == 0) printf("SDR BiasTee voltage %s\n", on ? "ON" : "OFF");
        else printf("============ Could not set SDR BiasTee voltage\n");
    }
    void close() override {
        if (st) { deactivateStream(dev, st, 0, 0); closeStream(dev, st); st = nullptr; }
        if (dev) { unmake(dev); dev = nullptr; }
    }
};

// test receiver (no SDR): noise plus a broad "hydrogen" hump about 150 kHz above the antenna centre frequency
struct TestReceiver : Receiver {
    uint32_t s = 12345; double freq = 0; double rate; std::complex<double> z = 0;
    TestReceiver(double r) : rate(r) { gain_db = 49.6; actual_rate = r; }
    double ph = 0;                                               // V1-1: the test tone's phase
    void bias_tee(int on) override { printf("TEST receiver: bias tee %s (no hardware)\n", on ? "ON" : "OFF"); }
    void set_freq(double hz) override { freq = hz; }
    double u() { s = s * 1664525u + 1013904223u; return ((s >> 8) & 0xFFFF) / 65536.0 - 0.5; }
    void read(std::complex<float> *out, size_t n) override {
        bool hyd = freq > 1.42e9 && freq < 1.421e9;          // only on the antenna frequency, not the reference
        const std::complex<double> rot = std::polar(0.85, 2 * PI_ * 150e3 / rate);
        const double dph = 2 * PI_ * A.testTone * 1e6 / rate;
        for (size_t i = 0; i < n; i++) {
            z = z * rot + std::complex<double>(u(), u()) * 9.0;
            double ti = 0, tq = 0;
            if (A.testTone != 0 && hyd) { ph += dph; if (ph > 2 * PI_) ph -= 2 * PI_; ti = 30 * cos(ph); tq = 30 * sin(ph); }
            double ii = 127.5 + 40 * u() + (hyd ? z.real() : 0) + ti, qq = 127.5 + 40 * u() + (hyd ? z.imag() : 0) + tq;
            int bi = std::min(255, std::max(0, (int)lround(ii))), bq = std::min(255, std::max(0, (int)lround(qq)));
            out[i] = std::complex<float>((float)((bi - 127.5) / 127.5), (float)((bq - 127.5) / 127.5));
        }
        std::this_thread::sleep_for(std::chrono::microseconds((long long)(n * 1e6 / rate)));
    }
};

// ------------------------------------------------------------------ FFT (radix 2, in place)
struct FFT {
    int n, bits; std::vector<std::complex<float>> tw; std::vector<int> rev;
    FFT(int b) : n(1 << b), bits(b), tw(n / 2), rev(n) {
        for (int i = 0; i < n / 2; i++) tw[i] = std::polar(1.0f, (float)(-2 * PI_ * i / n));
        for (int i = 0; i < n; i++) { int r = 0; for (int j = 0; j < b; j++) if (i & (1 << j)) r |= 1 << (b - 1 - j); rev[i] = r; }
    }
    void run(std::complex<float> *x) const {
        for (int i = 0; i < n; i++) if (i < rev[i]) std::swap(x[i], x[rev[i]]);
        for (int len = 2; len <= n; len <<= 1) {
            int half = len >> 1, step = n / len;
            for (int i = 0; i < n; i += len)
                for (int j = 0; j < half; j++) {
                    std::complex<float> u = x[i + j], v = x[i + j + half] * tw[j * step];
                    x[i + j] = u + v; x[i + j + half] = u - v;
                }
        }
    }
};

// ------------------------------------------------------------------ relays (as ezCol251226a.py)
struct Relays {
    std::string off0, on0, off1, on1; int kind;
    static void sys(const std::string &c) {
        if (c.empty()) return;
        int r = system(c.c_str());
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        if (r != 0)                       // V1-1 (A12): the feed was not switched - stop rather than mislabel the data
            ring_exit("the relay command failed (code " + std::to_string(r) + "):\n " + c +
                      "\n The antenna / reference switching cannot be trusted, so ezCol stops.");
    }
    Relays(int k, const std::string &dir) : kind(k) {
        if (!k) return;
#ifdef _WIN32
        std::string hid = "\"\"" + dir + "\\hidusb-relay-cmd.exe\" ";
        if (k == 11 || k == 21) { off0 = hid + "off 1\""; on0 = hid + "on 1\""; }
        if (k == 22) { off0 = hid + "off 2\""; on0 = hid + "on 2\""; }
        if (k == 15) {
            off0 = "\"\"" + dir + "\\serialSend.exe\" /devnum 11 /noscan /baudrate 9600 /hex \"\\xA0\\x01\\x00\\xA1\"\"";
            on0 = "\"\"" + dir + "\\serialSend.exe\" /devnum 11 /noscan /baudrate 9600 /hex \"\\xA0\\x01\\x01\\xA2\"\"";
        }
        if (k == 29) { off0 = hid + "off 1\""; off1 = hid + "off 2\""; on0 = hid + "on 1\""; on1 = hid + "on 2\""; }
#else
        std::string q = A.verbose ? "" : " -q";
        if (k == 11) { off0 = "sudo usbrelay" + q + " HW348_1=0"; on0 = "sudo usbrelay" + q + " HW348_1=1"; }
        if (k == 15) { off0 = "sudo python3 " + dir + "/ezSerRelay.py /dev/ttyUSB0 9600 0"; on0 = "sudo python3 " + dir + "/ezSerRelay.py /dev/ttyUSB0 9600 1"; }
        if (k == 21) { off0 = "sudo usbrelay" + q + " BITFT_1=0 BITFT_2=0"; on0 = "sudo usbrelay" + q + " BITFT_1=1 BITFT_2=0"; }
        if (k == 22) { off0 = "sudo usbrelay" + q + " BITFT_1=0 BITFT_2=0"; on0 = "sudo usbrelay" + q + " BITFT_1=0 BITFT_2=1"; }
        if (k == 29) { off0 = off1 = "sudo usbrelay" + q + " BITFT_1=0 BITFT_2=0"; on0 = "sudo usbrelay" + q + " BITFT_1=1 BITFT_2=0"; on1 = "sudo usbrelay" + q + " BITFT_1=0 BITFT_2=1"; }
#endif
        sys(off0);
#ifdef _WIN32
        if (k == 29) sys(off1);
#endif
        if (k == 29) { sys(on0); sys(off0); }
    }
    void feed_off() { if (!kind) return; if (kind == 29) { sys(on0); sys(off0); } else sys(off0); }
    void feed_on() { if (!kind) return; if (kind == 29) { sys(on1); sys(off1); } else sys(on0); }
};

// ------------------------------------------------------------------ commands from standard input
static std::mutex cmd_mu;
static std::vector<std::string> cmds;
static std::atomic<bool> g_stop(false);
static void stdin_thread() {
    std::string line;
    while (std::getline(std::cin, line)) {
        std::string l = lower(line);
        while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back();
        if (l == "stop" || l == "exit" || l == "q") g_stop = true;
        std::lock_guard<std::mutex> g(cmd_mu); cmds.push_back(l);
    }
}

static bool file_exists(const std::string &p) { struct stat s; return stat(p.c_str(), &s) == 0; }

// V1-1 (A05, A12): one clean-up for every way out
static FILE *g_fw = nullptr;
static std::string g_file;
static std::atomic<int> g_cleaned(0);
static void cleanup(const char *why) {
    if (g_cleaned.exchange(1)) return;
    if (g_fw) {
        if (fclose(g_fw) != 0) printf("============ could not close %s properly\n", g_file.c_str());
        g_fw = nullptr;
    }
    if (g_rx) {
        if (g_bias_on) { printf("Switching the bias tee off %s\n", why); g_rx->bias_tee(0); g_bias_on = false; }
        g_rx->close();
        g_rx = nullptr;
    }
    fflush(stdout);
}
#ifdef _WIN32
static BOOL WINAPI on_console(DWORD) { g_stop = true; return TRUE; }   // Ctrl+C, Ctrl+Break, window closed
#else
static void on_signal(int) { g_stop = true; }
#endif
static void write_ok(int r) {
    if (r < 0 || (g_fw && ferror(g_fw)))
        ring_exit("cannot write to " + g_file + " - is the disk full, or the file in use?");
}

int main(int argc, char **argv) {
    setvbuf(stdout, nullptr, _IOLBF, 1 << 16);
#ifdef _WIN32
    SetConsoleCtrlHandler(on_console, TRUE);
#else
    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
    signal(SIGPIPE, SIG_IGN);
#endif
    printf("\n         For help, run\n            %s -help\n\n=================================================\n", PROGRAM_REVISION);
    time_t now0 = time(nullptr);
    printf(" Local time = %s programRevision = %s (C++ port of ezRA program ezCol251226a.py)\n", ctime(&now0), PROGRAM_REVISION);
    std::string cl; for (int i = 0; i < argc; i++) cl += (i ? "  " : "") + std::string(argv[i]);
    printf(" This command = %s\n", cl.c_str());
    arguments(argc, argv);
    printf("\n   ezRAObsName = %s\n   ezRAObsLat  = %s\n   ezRAObsLon  = %s\n   ezRAObsAmsl = %s\n   ezColFileNamePrefix = %s\n",
           A.obsName.c_str(), pyrepr(A.obsLat).c_str(), pyrepr(A.obsLon).c_str(), pyrepr(A.obsAmsl).c_str(), A.fileNamePrefix.c_str());
    printf("\n   ezColCenterFreqRef  = %s\n   ezColCenterFreqAnt  = %s\n   ezColBandWidth      = %s\n",
           pyrepr(A.centerFreqRef).c_str(), pyrepr(A.centerFreqAnt).c_str(), pyrepr(A.bandWidth).c_str());
    printf("\n   ezColFreqBinQtyBits = %d\n   ezColGain           = %s\n   ezColBiasTeeOn      = %d\n   ezColAntBtwnRef     = %d\n",
           A.freqBinQtyBits, pyrepr(A.gain).c_str(), A.biasTeeOn, A.antBtwnRef);
    printf("   coordType = %d\n   ezColUsbRelay = %d\n   ezColIntegQty = %lld\n   ezColIntegSec = %g\n   ezColDriver = %s\n",
           A.coordType, A.usbRelay, A.integQty, A.integSec, A.driver.c_str());
    if (A.dashboard) printf("   (ezColDashboard: the C++ version has no graphics window - status lines are printed instead)\n");
    fflush(stdout);

    const int freqBinQty = 1 << A.freqBinQtyBits;
    const char *coordName[3][2] = {{"azDeg", "elDeg"}, {"raH", "decDeg"}, {"gLatDeg", "gLonDeg"}};
    double coord0 = A.coordType == 0 ? A.azDeg : A.coordType == 1 ? A.raH : A.gLatDeg;
    double coord1 = A.coordType == 0 ? A.elDeg : A.coordType == 1 ? A.decDeg : A.gLonDeg;
    int coordType = A.coordType; bool coordMayBeNew = true;
    double freqMinAnt = A.centerFreqAnt - A.bandWidth / 2.0, freqMaxAnt = freqMinAnt + A.bandWidth;
    double centerFreqAntHz = (double)(long long)(A.centerFreqAnt * 1e6), centerFreqRefHz = (double)(long long)(A.centerFreqRef * 1e6);
    double bandWidthHz = A.bandWidth * 1e6;
    std::string commandStringEnd;
    { size_t sp = A.commandString.find(' '); commandStringEnd = sp == std::string::npos ? "" : A.commandString.substr(sp + 1);
      while (!commandStringEnd.empty() && commandStringEnd[0] == ' ') commandStringEnd.erase(0, 1);
      std::string o; bool lastsp = false;           // Python ' '.join(s.split()): single spaces
      for (char c : commandStringEnd) { if (c == ' ') { if (!lastsp) o += c; lastsp = true; } else { o += c; lastsp = false; } }
      commandStringEnd = o; }

#ifdef _WIN32
    if (!file_exists("data")) { _mkdir("data"); printf(" Created new \"data\" directory\n"); }
#else
    if (!file_exists("data")) { mkdir("data", 0777); printf(" Created new \"data\" directory\n"); }
#endif

    Receiver *rx = nullptr;
    if (A.driver == "soapy" || A.driver == "soapysdr") rx = new SoapyReceiver(bandWidthHz, centerFreqAntHz, A.gain, A.soapyArgs);
    else if (A.driver == "test") rx = new TestReceiver(bandWidthHz);
    else rx = new RtlReceiver((uint32_t)bandWidthHz, centerFreqAntHz, A.gain, A.deviceIndex);
    g_rx = rx;
    if (A.driver == "test") rx->set_freq(centerFreqAntHz);
    if (A.biasTeeOn >= 0) { g_bias_on = A.biasTeeOn == 1; rx->bias_tee(A.biasTeeOn); std::this_thread::sleep_for(std::chrono::milliseconds(200)); }
    Relays relays(A.usbRelay, exe_dir(argv[0]));
    std::thread(stdin_thread).detach();

    FFT fft(A.freqBinQtyBits);
    const int BLOCK = std::max(1, 65536 / freqBinQty);        // readings per SDR read
    std::vector<std::complex<float>> iq((size_t)BLOCK * freqBinQty);
    std::vector<double> sum(freqBinQty);
    std::vector<double> rms(freqBinQty);

    auto t_zero = std::chrono::system_clock::now();
    int programState = 0;                    // 0 To File, 1 Idle, 2 Exit
    bool feedRef = false; int antB4Ref = 0; std::string dataFlagsS = " ";
    std::string dateDayLastS, fileNameS, fileNameDashS; FILE *fw = nullptr;
    long long sampleNumber = 0, fileSample = 0;
    double tRelThis = -1, tRelLast = 0;
    long long integQty = A.integQty; double integSec = A.integSec;
    const char *post = "bcdefghijklmnopqrstuvwxyz";
    double readingsTotal = 0, secTotal = 0;

    while (sampleNumber < A.sampleMax && tRelThis < A.secMax) {
        // commands
        {
            std::lock_guard<std::mutex> g(cmd_mu);
            for (auto &c : cmds) {
                std::string l = c;
                if (l == "stop" || l == "exit" || l == "q") { programState = 2; printf("@STOPPING\n"); fflush(stdout); }
                else if (l == "newfile") dateDayLastS = "newFileButton";
                else if (l == "idle") programState = 1;
                else if (l == "tofile") programState = 0;
                else if (l.rfind("integsec ", 0) == 0) integSec = atof(l.c_str() + 9);
                else if (l.rfind("integ ", 0) == 0) integQty = atoll(l.c_str() + 6);
                else if (l.rfind("coord ", 0) == 0) {
                    int t; double a, b;
                    if (sscanf(l.c_str() + 6, "%d %lf %lf", &t, &a, &b) == 3) { coordType = t; coord0 = a; coord1 = b; coordMayBeNew = true; }
                }
            }
            cmds.clear();
        }
        if (programState == 2 || g_stop) break;

        // feed reference switching (as sdrTask)
        if (centerFreqRefHz != 0) {
            if (feedRef) {
                relays.feed_off();
                antB4Ref = A.antBtwnRef - 1;
                rx->set_freq(centerFreqAntHz);
                feedRef = false; dataFlagsS = " ";
            } else if (antB4Ref > 0) {
                antB4Ref--;
            } else {
                relays.feed_on();
                rx->set_freq(centerFreqRefHz);
                feedRef = true; dataFlagsS = " R";
            }
        }

        // integrate
        std::fill(sum.begin(), sum.end(), 0.0);
        long long n = 0;
        auto t0 = std::chrono::steady_clock::now();
        auto elapsed = [&]() { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
        while (true) {
            long long left = integSec > 0 ? BLOCK : integQty - n;
            if (left <= 0) break;
            int k = (int)std::min<long long>(left, BLOCK);
            rx->read(iq.data(), (size_t)k * freqBinQty);
            for (int r = 0; r < k; r++) {
                std::complex<float> *x = iq.data() + (size_t)r * freqBinQty;
                fft.run(x);
                const int h = freqBinQty / 2;          // fftshift
                for (int j = 0; j < freqBinQty; j++) {
                    sum[(j + h) & (freqBinQty - 1)] += (double)std::norm(x[j]);   // psd*psd with psd = |X|
                }
            }
            n += k;
            if (integSec > 0 && elapsed() >= integSec) break;
            if (g_stop) break;
        }
        if (g_stop) { printf("@STOPPING\n\nStopped (the spectrum being integrated was not written).\n"); break; }
        double secs = elapsed();
        readingsTotal += n; secTotal += secs;
        for (int j = 0; j < freqBinQty; j++) rms[j] = std::sqrt(sum[j] / (double)n);

        auto tsUtc = std::chrono::system_clock::now();
        if (A.timeStampMid) tsUtc -= std::chrono::duration_cast<std::chrono::system_clock::duration>(
            std::chrono::duration<double>(secs / 2.0));                  // V1-1 (A13): the middle of the integration
        time_t tt = std::chrono::system_clock::to_time_t(tsUtc);
        struct tm g;
#ifdef _WIN32
        gmtime_s(&g, &tt);
#else
        gmtime_r(&tt, &g);
#endif
        char tsS[40]; strftime(tsS, sizeof tsS, "%Y-%m-%dT%H:%M:%S ", &g);
        std::string timeStampUtcS = tsS, dateDayThisS = timeStampUtcS.substr(8, 2);
        tRelThis = std::chrono::duration<double>(tsUtc - t_zero).count();

        if (programState != 1) {
            if (dateDayLastS != dateDayThisS) {
                if (fw) { write_ok(fclose(fw) == 0 ? 0 : -1); fw = g_fw = nullptr; }
                std::string hourS = timeStampUtcS.substr(2, 2) + timeStampUtcS.substr(5, 2) + dateDayThisS + "_" + timeStampUtcS.substr(11, 2);
                std::string mid = std::string("data") + SEP + A.fileNamePrefix + hourS;
                fileNameS = mid + ".txt"; fileNameDashS = A.fileNamePrefix + hourS + ".txt";
                if (file_exists(fileNameS)) {
                    fileNameS = "";
                    for (int i = 0; i < 25; i++) {
                        std::string t = mid + post[i] + ".txt";
                        if (!file_exists(t)) { fileNameS = t; fileNameDashS = A.fileNamePrefix + hourS + post[i] + ".txt"; break; }
                    }
                    if (fileNameS.empty()) { printf("\nERROR: already too many files with same fileName base on this UTC date\n"); break; }
                }
                printf("\nStarting new output file: %s ===============\n", fileNameS.c_str());
                fw = fopen(fileNameS.c_str(), "w");
                if (!fw) ring_exit("cannot write " + fileNameS);
                g_fw = fw; g_file = fileNameS;
                std::string fMinS = fmt_g(freqMinAnt), fMaxS = fmt_g(freqMaxAnt);
                if (!A.legacyFreqMax) {           // V1-1 (A13): the first and last channel centres, to 1 Hz
                    double fs0 = rx->actual_rate > 0 ? rx->actual_rate : bandWidthHz;
                    char b0[40], b1[40];
                    snprintf(b0, sizeof b0, "%.6f", A.centerFreqAnt - fs0 / 2e6);
                    snprintf(b1, sizeof b1, "%.6f", A.centerFreqAnt + fs0 / 2e6 - fs0 / 1e6 / freqBinQty);
                    fMinS = b0; fMaxS = b1;
                }
                write_ok(fprintf(fw, "from %s %s\nlat %s long %s amsl %s name %s\nfreqMin %s freqMax %s freqBinQty %d\n%s %s %s %s\n"
                            "# times are in UTC\n# gain %s\n# frequency spectrums of RMS power = sqrt(mean of sum of squares)\n",
                        PROGRAM_REVISION, commandStringEnd.c_str(), fmt_g(A.obsLat).c_str(), fmt_g(A.obsLon).c_str(),
                        pyrepr(A.obsAmsl).c_str(), A.obsName.c_str(), fMinS.c_str(), fMaxS.c_str(),
                        freqBinQty, coordName[coordType][0], fmt_g(coord0).c_str(), coordName[coordType][1], fmt_g(coord1).c_str(),
                        pyrepr(rx->gain_db).c_str()));
                {   // V1-1 (A13): how to read the frequency axis, the values and the time stamps
                    double fs = rx->actual_rate > 0 ? rx->actual_rate : bandWidthHz;
                    double c0 = A.centerFreqAnt - fs / 2e6, c1 = A.centerFreqAnt + fs / 2e6 - fs / 1e6 / freqBinQty;
                    char cb0[40], cb1[40];                  // to 1 Hz, as freqMin / freqMax
                    snprintf(cb0, sizeof cb0, "%.6f", c0);
                    snprintf(cb1, sizeof cb1, "%.6f", c1);
                    write_ok(fprintf(fw, "# freqBinCentres %s %s\n# frequency axis: the FFT channel centres run from freqBinCentres "
                                         "first to last (centre - rate/2 to centre + rate/2 - rate/%d); %s\n"
                                         "# sample rate %s samples/s, FFT %d points, no window, value = sqrt(mean |FFT|^2) "
                                         "of IQ scaled (b - 127.5) / 127.5\n"
                                         "# time stamps mark the %s of each spectrum's integration (the first took %.3f s)\n",
                                     cb0, cb1, freqBinQty,
                                     A.legacyFreqMax ? "freqMin / freqMax as ezCol251226a.py writes them (centre -+ bandwidth/2)"
                                                     : "freqMin / freqMax are the first and last channel centres",
                                     fmt_9g(fs).c_str(), freqBinQty,
                                     A.timeStampMid ? "MIDDLE" : "END (as ezCol)", secs));
                    if (A.driver == "test")
                        write_ok(fprintf(fw, "# TEST SIGNAL (ezColDriver test) - not a real observation\n"));
                }
                coordMayBeNew = false; dateDayLastS = dateDayThisS; fileSample = 0;
            } else if (coordMayBeNew) {
                write_ok(fprintf(fw, "%s %s %s %s\n", coordName[coordType][0], fmt_g(coord0).c_str(), coordName[coordType][1], fmt_g(coord1).c_str()));
                coordMayBeNew = false;
            }
            std::string line = timeStampUtcS;
            for (int j = 0; j < freqBinQty; j++) { if (j) line += ' '; line += fmt_9g(rms[j]); }
            line += dataFlagsS + "\n";
            write_ok(fputs(line.c_str(), fw) < 0 ? -1 : 0);
            write_ok(fflush(fw) == 0 ? 0 : -1);
        }
        double rate = secs > 0 ? n / secs : 0;
        double avg = 0; for (double v : rms) avg += v; avg /= freqBinQty;
        printf("\n%sUTC    %s   %lld   %s MHz  %s\n", timeStampUtcS.c_str(), programState == 1 ? ("(" + fileNameS + " idle)").c_str() : fileNameS.c_str(),
               fileSample, fmt_9g(feedRef ? A.centerFreqRef : A.centerFreqAnt).c_str(), dataFlagsS.c_str());
        printf("@STAT sample=%lld file_sample=%lld readings=%lld seconds=%.3f readings_per_sec=%.1f avg=%.6g ref=%d gain=%s integration=%.1f\n",
               sampleNumber, fileSample, n, secs, rate, avg, feedRef ? 1 : 0, pyrepr(rx->gain_db).c_str(), tRelThis - tRelLast);
        if (A.guiSpec) {
            std::string s = "@SPEC " + std::string(feedRef ? "R" : "A");
            for (int j = 0; j < freqBinQty; j++) s += " " + fmt_9g(rms[j]);
            puts(s.c_str());
        }
        if (A.verbose) printf("Receiving %lld readings, each with %d frequencies ...\n", integSec > 0 ? (long long)(rate * integSec) : integQty, freqBinQty);
        fflush(stdout);
        tRelLast = tRelThis;
        sampleNumber++; fileSample++;
    }
    if (A.biasTeeOn == 0 && g_rx) g_rx->bias_tee(0);    // as before: off at the end when it was asked to be off
    cleanup("at the end");
    printf("\n@DONE samples=%lld mean_readings_per_sec=%.1f file=%s\n", sampleNumber, secTotal > 0 ? readingsTotal / secTotal : 0.0, fileNameS.c_str());
    printf("\n ezCol C++ finished.\n");
    fflush(stdout);
    std::_Exit(0);                      // V1-1 (A05): ends now, even with standard input still open
}
