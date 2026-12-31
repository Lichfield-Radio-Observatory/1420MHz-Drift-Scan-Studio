// ezc_plots.h - every ezCon plot, drawn with the built-in plot engine (plot.h)
#pragma once
#include "ezc_proc.h"

static bool gate(i64 n) { G.plotCountdown--; return wants(n); }
static void announce(const Str& name) { prt("\n  %s  %lld plotting %s ================================\n", G.fileNameLast.c(), G.plotCountdown, name.c()); }
static Figure* newFig(const Str& name) { Figure* f = new Figure(); f->fileName = name; f->ax.title = G.titleS; f->ax.grid = G.ezConDispGrid != 0; return f; }
static void done(Figure* f) { renderFigure(*f); delete f; }
static PLine mkLine(const VD& x, const VD& y, const char* color, double lw = 1.5) { PLine L; L.x = x; L.y = y; L.c = colorByName(color); L.lw = lw * PT; return L; }
static PLine mkLineY(const VD& y, const char* color, double lw = 1.5) { PLine L; L.y = y; L.c = colorByName(color); L.lw = lw * PT; return L; }
static Str hhmm(i64 i) { if (i < 0) i += G.dataTimeUtc.n; if (i < 0 || i >= G.dataTimeUtc.n) return Str("??:??"); return G.dataTimeUtc[i].iso().sub(11, 16); }

// ---------------------------------------------------------------- x ticks for plots against antenna sample number
static void ant1dTicks() {
    if (G.ant1dTicksValid) return;
    G.ant1dTicksValid = true;
    double lo, hi; autoXForIndex(G.antLen, lo, hi);
    VD t = maxNTicks(lo, hi, 9); Vec<Str> lab; for (i64 i = 0; i < t.n; i++) lab.push(Str(""));
    for (i64 i = t.n - 2; i >= 0; i--) {
        i64 k = (i64)t[i];
        if (0 <= k && k <= G.antLenM1) {
            if (G.ezConRawDispIndex) lab[i] = commas(G.rawIndex[rmin(k, G.rawIndex.n - 1)]) + "  " + commas(k) + "  " + hhmm(k);
            else lab[i] = commas(k) + "  " + hhmm(k);
        } else { t.erase(i); lab.erase(i); }
    }
    if (t.n) {
        t[t.n - 1] = (double)G.antLenM1;
        if (t.n >= 2 && G.antLenM1 > 0 && 0.975 < t[t.n - 2] / (double)G.antLenM1) lab[lab.n - 1] = "";
        else if (G.ezConRawDispIndex) lab[lab.n - 1] = commas(G.rawIndex.back()) + "  " + commas(G.antLenM1) + "  " + hhmm(-1);
        else lab[lab.n - 1] = commas(G.antLenM1) + "  " + hhmm(-1);
    }
    G.xTickLocsAnt = t; G.xTickLabelsAnt = lab;
    if (G.ezConRawDispIndex) G.xLabelSAnt = Str("Raw Sample Number + Ant Sample Number (last=") + commas(G.antLenM1) + ") with UTC Hour:Min (last=" + hhmm(-1) + ")";
    else G.xLabelSAnt = Str("Ant Sample Number (last=") + commas(G.antLenM1) + ") with UTC Hour:Min (last=" + hhmm(-1) + ")";
}
static void applyAntXTicks(Axes& a) {
    ant1dTicks(); a.xTicksSet = true; a.xt = G.xTickLocsAnt; a.xtl = G.xTickLabelsAnt; a.xRot = 45; a.xAnchor = true;
    a.xlabel = G.xLabelSAnt; a.x0 = 0; a.x1 = (double)rmax<i64>(G.antLenM1, 1); a.xSet = true;
}

// ---------------------------------------------------------------- generic plot shapes
static void plot1dSamplesAnt(const Str& name, const VD& y, const VD& ylim, const char* color, const Str& ylabel) {
    announce(name);
    prt("                         Max = %s\n                         Avg = %s\n                         Min = %s\n", pyFloat(vmax(y)).c(), pyFloat(vmean(y)).c(), pyFloat(vmin(y)).c());
    Figure* f = newFig(name); f->ax.lines.push(mkLineY(y, color)); applyAntXTicks(f->ax); f->ax.ylabel = ylabel;
    if (ylim.n == 2) { f->ax.y0 = ylim[0]; f->ax.y1 = ylim[1]; f->ax.ySet = true; }
    done(f);
}
static void plot1dByFreqBin(const Str& name, const VD& y, const char* color, const Str& ylabel, bool freqRaw, int number) {
    announce(name);
    Figure* f = newFig(name);
    if (freqRaw) { f->ax.lines.push(mkLine(G.byFreqBinRawX, y, color)); f->ax.xlabel = Str("Doppler MHz from ") + fmt("%.3f", G.freqCenterRaw) + " MHz"; f->ax.x0 = -G.dopplerSpanRawD2; f->ax.x1 = G.dopplerSpanRawD2; }
    else {
        VD x = G.byFreqBinX; if (x.n != y.n) { x.resize(y.n); for (i64 i = 0; i < y.n; i++) x[i] = (double)i * G.freqStep - G.dopplerSpanD2; }
        f->ax.lines.push(mkLine(x, y, color));
        f->ax.xlabel = Str("Doppler MHz from ") + fmt("%.3f", (number == 327 || number == 337) ? G.freqCenterRef : G.freqCenter) + " MHz";
        f->ax.x0 = -G.dopplerSpanD2; f->ax.x1 = G.dopplerSpanD2;
    }
    f->ax.xSet = true; f->ax.ylabel = ylabel;
    if (number == 3012) {
        auto vl = [&](double x, const char* c) { f->ax.axl.push(PAxLine{false, x, colorByName(c), 0.5 * PT}); };
        vl(1420.405 - G.freqCenterRaw, "green");
        double xRefMin = G.freqCenterRef - G.dopplerSpanD2 - G.freqCenterRaw, xRefMax = G.freqCenterRef + G.dopplerSpanD2 - G.freqCenterRaw;
        double xAntMin = G.freqCenter - G.dopplerSpanD2 - G.freqCenterRaw, xAntMax = G.freqCenter + G.dopplerSpanD2 - G.freqCenterRaw;
        vl(xRefMin, "violet"); vl(xRefMax, "violet"); vl(xAntMin, "blue"); vl(xAntMax, "blue");
        double ymn = vmin(y), ymx = vmax(y), yR = 0.01 * (ymx - ymn) + ymn, yA = 0.03 * (ymx - ymn) + ymn;
        VD a, b; a.push(xRefMin); a.push(xRefMax); b.push(yR); b.push(yR); f->ax.lines.push(mkLine(a, b, "violet", 0.5));
        VD c, d; c.push(xAntMin); c.push(xAntMax); d.push(yA); d.push(yA); f->ax.lines.push(mkLine(c, d, "blue", 0.5));
    }
    done(f);
}
// seaborn-style heat map of a (freq bin x sample) array
static void plot2dSamples(const Str& name, const Mat& m, const Str& xLabelKind, i64 xLast, const Str& ylabel, bool plotMax, bool freqRaw) {
    announce(name);
    Figure* f = newFig(name); Axes& a = f->ax;
    PImage im; im.nx = (int)m.N; im.ny = (int)m.F; im.x0 = 0; im.x1 = (double)m.N; im.y0 = 0; im.y1 = (double)m.F;
    im.v.resize(m.N * m.F); double dmin = __builtin_inf(), dmax = -__builtin_inf();
    for (i64 fb = 0; fb < m.F; fb++) for (i64 n = 0; n < m.N; n++) { double v = m.at(fb, n); im.v[fb * m.N + n] = v; if (!isNan(v)) { if (v < dmin) dmin = v; if (v > dmax) dmax = v; } }
    double vmn = G.ezConHeatVMinMaxL[0] > 0 ? G.ezConHeatVMinMaxL[0] : dmin, vmx = G.ezConHeatVMinMaxL[1] > 0 ? G.ezConHeatVMinMaxL[1] : dmax;
    im.vmin = vmn; im.vmax = vmx; a.images.push(im);
    a.cbar = true; a.cbMin = vmn; a.cbMax = vmx; a.spines = false; a.grid = false;
    a.x0 = 0; a.x1 = (double)m.N; a.y0 = 0; a.y1 = (double)m.F; a.xSet = a.ySet = true;
    // seaborn "auto" x tick spacing
    i64 maxTicks = (i64)(6.4 * 0.775 * 0.8 / (10.0 / 72.0)); i64 every = m.N / maxTicks + 1;
    a.xTicksSet = true; a.xRot = 90;
    for (i64 i = 0; i < m.N; i += every) {
        a.xt.push((double)i + 0.5);
        if (name.contains("IRa.png")) a.xtl.push(fmt("%0.1f", (double)i / 30.));
        else if (name.contains("IGLon.png")) a.xtl.push(fmt("%lld", (i64)((double)i / 2.)));
        else a.xtl.push(commas(i) + "  " + hhmm(i));
    }
    if (name.contains("IRa.png")) a.xlabel = "Right Ascension (Hours)";
    else if (name.contains("IGLon.png")) a.xlabel = "Galactic Longitude (Degrees)";
    else if (G.ezConRawDispIndex && !(xLabelKind == "Raw")) a.xlabel = Str("Raw Sample Number + Ant Sample Number (last=") + commas(xLast) + ") with UTC Hour:Min (last=" + hhmm(-1) + ")";
    else a.xlabel = xLabelKind + " Sample Number (last=" + commas(xLast) + ") with UTC Hour:Min (last=" + hhmm(-1) + ")";
    i64 Q = freqRaw ? G.fileFreqBinQty : G.freqBinQty; const Vec<Str>& yl = freqRaw ? G.yTickHeatRawL : G.yTickHeatL;
    a.yTicksSet = true;
    if (G.ezConDispFreqBin == 1) { a.ylabel = ylabel + ":  Frequency Bin"; for (double y = 0; y <= (double)m.F + 1e-9; y += 32) { a.yt.push(y); a.ytl.push(fmt("%0.0f", y)); } }
    else if (G.ezConDispFreqBin == 2) { a.ylabel = ylabel + ":  Frequency Bandwidth Fraction"; for (double y = 0; y <= (double)m.F + 1e-9; y += 32) { a.yt.push(y); a.ytl.push(fmt("%0.2f", y / (double)Q)); } }
    else { a.ylabel = ylabel; double st = (double)Q / 24.; for (int k = 0; k <= 25; k++) { a.yt.push(k * st); a.ytl.push(k < yl.n ? yl[k] : Str("")); } }
    if (plotMax) {
        VI am = m.argmaxAxis0(); PLine g; g.c = colorByName("g"); g.line = false; g.marker = 1; g.ms = 2 * PT; for (i64 n = 0; n < m.N; n++) g.y.push((double)am[n]); a.lines.push(g);
        double mx = m.maxAll(); PLine yv; yv.c = colorByName("y"); yv.line = false; yv.marker = 1; yv.ms = 10 * PT;
        for (i64 n = 0; n < m.N; n++) for (i64 fb = 0; fb < m.F; fb++) if (m.at(fb, n) == mx) { yv.x.push((double)n); yv.y.push((double)fb); }
        a.lines.push(yv);
    }
    if (ylabel.endsWith("TV")) a.axl.push(PAxLine{true, (double)Q / 2., RGB{0, 0, 0}, 0.5 * PT});
    done(f);
}

// ---------------------------------------------------------------- raw plots (sample axis = raw samples)
static void rawXTicks(Axes& a, const char* kind) {
    VD t = maxNTicks(0, (double)rmax<i64>(G.rawLenM1, 1), 9); Vec<Str> L;
    i64 off = G.ezConRawSamplesUseL.n ? G.ezConRawSamplesUseL[0] : 0;
    for (i64 i = 0; i < t.n; i++) L.push(Str(""));
    for (i64 i = 0; i + 1 < t.n; i++) { i64 k = (i64)t[i]; L[i] = commas(k + off) + "  " + hhmm(rmin<i64>(k, G.rawLenM1)); }
    if (t.n) {
        t[t.n - 1] = (double)G.rawLenM1;
        if (t.n >= 2 && G.rawLenM1 > 0 && 0.975 < t[t.n - 2] / (double)G.rawLenM1) L[L.n - 1] = "";
        else L[L.n - 1] = commas(G.rawLenM1 + off) + "  " + hhmm(-1);
    }
    a.xTicksSet = true; a.xt = t; a.xtl = L; a.xRot = 45; a.xAnchor = true;
    a.xlabel = Str(kind) + " Sample Number (last=" + commas(G.rawLenM1 + off) + ") with UTC Hour:Min (last=" + hhmm(-1) + ")";
    a.x0 = 0; a.x1 = (double)rmax<i64>(G.rawLenM1, 1); a.xSet = true;
}
static void plotRawAvg(i64 number, const char* name, const char* kind, const char* ylab) {
    if (!gate(number)) return;
    announce(Str(name)); VD avg = G.raw.meanAxis0();
    Figure* f = newFig(Str(name)); PLine L = mkLineY(avg, "g"); L.marker = 1; L.ms = 6 * PT; f->ax.lines.push(L);
    rawXTicks(f->ax, kind); f->ax.ylabel = Str(ylab) + "\n\n ezConRawSamplesUseL = " + pyListI(G.ezConRawSamplesUseL);
    done(f);
}
void plotEzCon201GrawAntRef() {
    G.plotCountdown--;
    if (!wants(201)) return;
    Str name("ezCon201GrawAntRef.png"); announce(name);
    VD avg = G.raw.meanAxis0(); VD a = avg, r = avg;
    for (i64 n = 0; n < G.rawLen; n++) { if (!G.maskRawAnt[n]) a[n] = RT_NAN; if (!G.maskRawRef[n]) r[n] = RT_NAN; }
    auto noGap = [](VD v) { if (v.n > 1 && isNan(v[0])) v[0] = v[1]; for (i64 i = 1; i < v.n; i++) if (isNan(v[i])) v[i] = v[i - 1]; return v; };
    Figure* f = newFig(name);
    PLine g = mkLineY(avg, "g"); g.marker = 1; g.ms = 6 * PT; f->ax.lines.push(g);
    PLine v = mkLineY(noGap(r), "violet"); v.marker = 1; v.ms = 6 * PT; f->ax.lines.push(v);
    PLine b = mkLineY(noGap(a), "b"); b.marker = 1; b.ms = 6 * PT; f->ax.lines.push(b);
    rawXTicks(f->ax, "Raw"); f->ax.ylabel = Str("Last Raw Spectrum Average   (Ant = blue, Ref = violet)\n\n ezConRawSamplesUseL = ") + pyListI(G.ezConRawSamplesUseL);
    done(f);
}
static VD diffSeconds(const Vec<char>* mask) {
    VD t; for (i64 n = 0; n < G.rawLen; n++) if (!mask || (*mask)[n]) t.push(G.dataTimeUtc[n].mjd());
    VD d; for (i64 i = 0; i + 1 < t.n; i++) d.push((t[i + 1] - t[i]) * 86400.); return d;
}
static void plotTimeBetween(const char* name, const Vec<char>* mask, const char* color, const char* what, i64 qty) {
    announce(Str(name));
    Figure* f = newFig(Str(name)); VD d = diffSeconds(mask);
    if (d.n < 1) { f->ax.texts.push(PText{0, 0.5, Str("      Warning: Can not create this plot with less than 2 samples")}); f->ax.x0 = 0; f->ax.x1 = 1; f->ax.y0 = 0; f->ax.y1 = 1; f->ax.xSet = f->ax.ySet = true; f->ax.ylabel = fmt("Seconds Between %lld %s Samples\n\n", qty, what); done(f); return; }
    PLine L = mkLineY(d, color); L.marker = 1; L.ms = 6 * PT; f->ax.lines.push(L);
    double mean = vmean(d); i64 avg = (i64)(mean + 0.5), span = (i64)((vmax(d) - vmin(d)) + 0.5);
    f->ax.ylabel = fmt("Seconds Between %lld %s Samples\n\nMedian=%lld  Mean=%lld  Span=%lld", qty, what, (i64)(median(d) + 0.5), avg, span);
    f->ax.x0 = 0; f->ax.x1 = (double)rmax<i64>(d.n - 1, 1); f->ax.xSet = true;
    autoscaleAxes(f->ax); if (400 < f->ax.y1 - f->ax.y0 && Str(what) == "Raw") { f->ax.y0 = 0; f->ax.y1 = 400; f->ax.ySet = true; }
    done(f);
}
void plotEzCon201HtimeUtcMjdDBetweenRaw() { G.plotCountdown--; if (wants(201)) plotTimeBetween("ezCon201HtimeUtcMjdDBetweenRaw.png", nullptr, "g", "Raw", G.rawLen); }
void plotEzCon201ItimeUtcMjdDBetweenAntRaw() { G.plotCountdown--; if (wants(201)) { i64 q = 0; for (i64 n = 0; n < G.rawLen; n++) q += G.maskRawAnt[n]; plotTimeBetween("ezCon201ItimeUtcMjdDBetweenAntRaw.png", &G.maskRawAnt, "b", "AntRaw", q); } }
void plotEzCon201JtimeUtcMjdDBetweenRefRaw() { G.plotCountdown--; if (wants(201)) { i64 q = 0; for (i64 n = 0; n < G.rawLen; n++) q += G.maskRawRef[n]; plotTimeBetween("ezCon201JtimeUtcMjdDBetweenRefRaw.png", &G.maskRawRef, "violet", "RefRaw", q); } }

// ---------------------------------------------------------------- frequency study text (307, 317, 327, 382)
static Str freqStudy(const VD& v, const Str& title, const Str& label, const Str& valName, const char* hideArg, bool flatMessage) {
    Str O = Str("\n  ") + G.fileNameLast + "  " + title + "\n";
    double mn = vmin(v), mx = vmax(v), sp = (mx - mn) / 100.;
    if (flatMessage && sp == 0) { O += Str("\n The frequency of ") + label + " did not change."; return O; }
    if (sp == 0) sp = 1e-30;
    VI as = argsort(v); i64 L = rmin<i64>(20, v.n);
    O += Str("\n FreqBin indexes of 20 highest-values of ") + label + ":\n";
    for (i64 i = 0; i < L; i++) {
        i64 k = as[as.n - 1 - i]; double pc = (v[k] - mn) / sp;
        O += fmt(" i = %lld       FreqBin = %lld       ", i, k) + valName + " = " + pyFloat(v[k]) + "       " + pyFloat(pc) + " %";
        O += pc < 95 ? "  <=========== < 95%\n" : "\n";
    }
    O += fmt("                 Maybe try arguments like    %s %lld\n", hideArg, as[as.n - 1]);
    for (i64 i = 1; i < L; i++) O += fmt("                                             %s %lld\n", hideArg, as[as.n - 1 - i]);
    O += Str("\n FreqBin indexes of 5 lowest-values of ") + label + ":\n";
    for (i64 i = 0; i < rmin<i64>(5, v.n); i++) { i64 k = as[i]; O += fmt(" i = %lld       FreqBin = %lld       ", i, k) + valName + " = " + pyFloat(v[k]) + "       " + pyFloat((v[k] - mn) / sp) + " %\n"; }
    O += fmt("                 Maybe try arguments like    %s %lld\n", hideArg, as[0]);
    O += Str("\n FreqBin indexes of 5 largest change values of ") + label + ":\n";
    VD dd(rmax<i64>(0, v.n - 1)); for (i64 i = 0; i + 1 < v.n; i++) dd[i] = fabs(v[i + 1] - v[i]);
    VI ad = argsort(dd);
    for (i64 i = 0; i < rmin<i64>(5, dd.n); i++) { i64 k = ad[ad.n - 1 - i]; double dv = v[k + 1] - v[k]; O += fmt(" i = %lld       FreqBin = %lld       ", i, k + 1) + valName + "Delta = " + pyFloat(dv) + "       " + pyFloat(dv / sp) + " %\n"; }
    if (dd.n) O += fmt("                 Maybe try arguments like    %s %lld", hideArg, ad[ad.n - 1] + 1);
    return O;
}

// ---------------------------------------------------------------- 088 / 098 falling spectra and 388 / 398 all spectra
static Mat downsample(const Mat& m, bool useMax, i64& step) {
    i64 dl = rmin<i64>(m.N, 100); step = m.N / dl; Mat r; r.init(m.F, dl);
    for (i64 n = 0; n < dl; n++) for (i64 fb = 0; fb < m.F; fb++) {
        i64 i0 = n * step; double acc = useMax ? -__builtin_inf() : 0; i64 c = 0;
        for (i64 j = i0; j < i0 + step && j < m.N; j++) { double v = m.at(fb, j); if (useMax) acc = rmax(acc, v); else acc += v; c++; }
        r.at(fb, n) = useMax ? acc : (c ? acc / (double)c : RT_NAN);
    }
    return r;
}
static const char* PENS[9] = {"black", "brown", "red", "orange", "yellow", "green", "blue", "violet", "grey"};
static void plotFall(const Str& name, bool useMax) {
    announce(name); i64 step; Mat d = downsample(G.antXTVT, useMax, step);
    Figure* f = newFig(name);
    for (i64 n = 0; n < d.N; n++) { VD y(d.F); for (i64 fb = 0; fb < d.F; fb++) y[fb] = d.at(fb, n) - (double)n * 0.1; f->ax.lines.push(mkLine(G.byFreqBinX, y, PENS[n % 9], 0.5)); }
    f->ax.xlabel = Str("Doppler MHz from ") + fmt("%.3f", G.freqCenter) + " MHz"; f->ax.x0 = -G.dopplerSpanD2; f->ax.x1 = G.dopplerSpanD2; f->ax.xSet = true;
    f->ax.noYTicks = true;
    f->ax.ylabel = G.antXNameL[1] + (useMax ? "TVTMax Spectra, Downsampled by Maximizing" : "TVT Spectra, Downsampled by Averaging") + "\nTime Increasing Down, downsamplingStep=" + fmt("%lld", step);
    done(f);
}
static void plotAll(const Str& name, bool useMax) {
    announce(name); i64 step; Mat d = downsample(G.antXTVT, useMax, step);
    Figure* f = newFig(name);
    for (i64 n = 0; n < d.N; n++) { VD y(d.F); for (i64 fb = 0; fb < d.F; fb++) y[fb] = d.at(fb, n); f->ax.lines.push(mkLine(G.byFreqBinX, y, PENS[n % 9], 0.5)); }
    f->ax.xlabel = Str("Doppler MHz from ") + fmt("%.3f", G.freqCenter) + " MHz"; f->ax.x0 = -G.dopplerSpanD2; f->ax.x1 = G.dopplerSpanD2; f->ax.xSet = true;
    f->ax.ylabel = G.antXNameL[1] + (useMax ? "TVTMax Spectra, Downsampled by Maximizing" : "TVT Spectra, Downsampled by Averaging");
    done(f);
}

// ---------------------------------------------------------------- 382
static void plot382() {
    Str name = Str("ezCon382") + G.antXNameL[0] + "TByFreqAvgRfi.png"; announce(name);
    const VD& v = G.antXTByFreqBinSumAvg; double mn = vmin(v), mx = vmax(v), sp = (mx - mn) / 100.;
    Figure* f = newFig(name); VD y(v.n); for (i64 i = 0; i < v.n; i++) y[i] = (double)i;
    f->ax.lines.push(mkLine(v, y, "green")); f->ax.grid = true;
    f->ax.xlabel = G.antXNameL[1] + "T Average Spectrum  (Doppler MHz from " + fmt("%.3f", G.freqCenter) + " MHz)";
    if (sp) { f->ax.x0 = mx + 2 * sp; f->ax.x1 = mn - 2 * sp; } else { f->ax.x0 = -0.05; f->ax.x1 = 0.05; }
    f->ax.xSet = true;
    // matplotlib draws a reversed x axis: emulate by mirroring the data
    if (f->ax.x0 > f->ax.x1) { for (i64 i = 0; i < f->ax.lines[0].x.n; i++) f->ax.lines[0].x[i] = -f->ax.lines[0].x[i]; double a = -f->ax.x0, b = -f->ax.x1; f->ax.x0 = a; f->ax.x1 = b;
        VD t = maxNTicks(a, b, 9); TickFmt tf = scalarFormat(t, -b, -a); f->ax.xTicksSet = true; for (i64 i = 0; i < t.n; i++) { f->ax.xt.push(t[i]); f->ax.xtl.push(fmtTick(-t[i], tf)); } }
    double dsp = G.freqAntMax - G.freqAntMin, d2 = dsp / 2.;
    f->ax.yTicksSet = true;
    for (int i = 0; i < 21; i++) {
        i64 loc = (i64)((double)G.freqBinQty * i / 20.); double dop = dsp * i / 20. - d2; f->ax.yt.push((double)loc);
        f->ax.ytl.push(dop < 0 ? fmt("%0.2f  %0.2f  %04lld", dop, i / 20., loc) : fmt(" %0.2f  %0.2f  %04lld", dop, i / 20., loc));
    }
    f->ax.ylabel = "Doppler,  Spectrum Fraction,  and Frequency Bin"; f->ax.y0 = 0; f->ax.y1 = (double)G.freqBinQty * 1.001; f->ax.ySet = true;
    f->ax.yTicksRight = true; f->ax.yLabelRight = true;
    done(f);
}

// ---------------------------------------------------------------- 391 / 392 normalised overlays
static void plotOverlay(const Str& name, const VD* sets[6], const Str& ylab) {
    announce(name); Figure* f = newFig(name); const char* cols[6] = {"blue", "violet", "red", "orange", "green", "grey"};
    for (int k = 0; k < 6; k++) {
        const VD& s = *sets[k]; if (!s.n) continue; double mn = vmin(s); VD y(s.n); double mx = -__builtin_inf();
        for (i64 i = 0; i < s.n; i++) { y[i] = s[i] - mn; mx = rmax(mx, y[i]); } if (mx == 0) mx = 1e-20;
        for (i64 i = 0; i < s.n; i++) y[i] /= mx;
        VD x(s.n); for (i64 i = 0; i < s.n; i++) x[i] = i < G.byFreqBinX.n ? G.byFreqBinX[i] : (double)i * G.freqStep - G.dopplerSpanD2;
        f->ax.lines.push(mkLine(x, y, cols[k]));
    }
    f->ax.xlabel = Str("Doppler MHz from ") + fmt("%.3f", G.freqCenter) + " MHz"; f->ax.x0 = -G.dopplerSpanD2; f->ax.x1 = G.dopplerSpanD2; f->ax.xSet = true;
    f->ax.ylabel = ylab; done(f);
}

// ---------------------------------------------------------------- 191 signal progression
static void sigTrace(Axes& a, const VD& v, double offset, const char* color) {
    double mx = vmax(v), mn = vmin(v), av = vmean(v), gain;
    if (mx == mn) gain = 0.; else if (av - mn < mx - av) gain = 93. / (mx - av); else gain = 93. / (av - mn);
    VD y(v.n); for (i64 i = 0; i < v.n; i++) y[i] = gain * (v[i] - av) + offset;
    a.lines.push(mkLineY(y, color));
}
static VD ezCol(i64 c) { VD r(G.antLen); for (i64 n = 0; n < G.antLen; n++) r[n] = G.ezConOut.at(c, n); return r; }
static void plot191() {
    Str name("ezCon191sigProg.png"); announce(name); Figure* f = newFig(name); Axes& a = f->ax;
    VD gl = ezCol(3); double mx = vmax(gl), mn = vmin(gl), av = 0., gain;
    if (mx == mn) gain = 0.; else if (av - mn < mx - av) gain = 93. / (mx - av); else gain = 93. / (av - mn);
    VD gy(gl.n); for (i64 i = 0; i < gl.n; i++) gy[i] = gain * (gl[i] - av);
    a.axl.push(PAxLine{true, 0., RGB{0, 0, 0}, 0.5 * PT});
    VI vlines; for (i64 x = 0; (i64)vlines.n <= 19 && x < G.antLenM1; x++) if ((0. < gy[x]) != (0. < gy[x + 1])) vlines.push(x);
    if (vlines.n && vlines.n <= 19) for (i64 i = 0; i < vlines.n; i++) a.axl.push(PAxLine{false, (double)vlines[i], RGB{0, 0, 0}, 0.5 * PT});
    a.lines.push(mkLineY(gy, "red"));
    sigTrace(a, G.antRawAvg, 200., "blue"); sigTrace(a, ezCol(10), 400., "blue"); sigTrace(a, ezCol(11), 600., "blue");
    sigTrace(a, G.antBaseline, 800., "red"); sigTrace(a, ezCol(14), 1000., "red"); sigTrace(a, ezCol(15), 1200., "red");
    sigTrace(a, G.refRawAvg, 1400., "violet"); sigTrace(a, ezCol(12), 1600., "violet"); sigTrace(a, ezCol(13), 1800., "violet");
    sigTrace(a, G.antRAAvg, 2000., "orange"); sigTrace(a, G.antRABaseline, 2200., "orange"); sigTrace(a, ezCol(16), 2400., "orange"); sigTrace(a, ezCol(17), 2600., "orange");
    sigTrace(a, G.antXTVAvg, 2800., "green"); sigTrace(a, ezCol(18), 3000., "green"); sigTrace(a, ezCol(19), 3200., "green");
    applyAntXTicks(a);
    a.ylabel = Str("Signal Computation Progression\nfrom AntRaw to ") + G.antXNameL[1] + "TVTMax"; a.y0 = -150; a.y1 = 3350; a.ySet = true;
    const char* nm[] = {"AntRaw", "Ant", "AntMax", "AntBas", "AntB", "AntBMax", "RefRaw", "Ref", "RefMax", "AntRA", "AntRABas", "AntRB", "AntRBMax"};
    a.yTicksSet = true; for (int k = 0; k < 13; k++) { a.yt.push(200. * (k + 1)); a.ytl.push(Str(nm[k])); }
    a.yt.push(2800.); a.ytl.push(G.antXNameL[1] + "TV"); a.yt.push(3000.); a.ytl.push(G.antXNameL[1] + "TVT"); a.yt.push(3200.); a.ytl.push(G.antXNameL[1] + "TVTMax");
    a.yt.push(0.); a.ytl.push(Str("GLat"));
    done(f);
}

// ---------------------------------------------------------------- 089 / 099 integration over RA or GLon
static void ezConAntXTVTIntegrateDo() {
    if (!wants(89) && !wants(99)) return;
    outln("\n   ezConAntXTVTIntegrateDo ===============");
    Mat integ; integ.init(G.antXTVT.F, 721, 0.0); VD cnt(721, 0.0);
    bool ra = G.ezConAntXTVTIntegrate == 1;
    for (i64 n = 0; n < G.antLen; n++) {
        double v = G.ezConOut.at(G.ezConAntXTVTIntegrate, n); i64 h = (i64)(v * (ra ? 30. : 2.) + 0.5);
        if (h < 0 || h > 720) continue;
        for (i64 fb = 0; fb < integ.F; fb++) integ.at(fb, h) += G.antXTVT.at(fb, n); cnt[h] += 1;
    }
    double mn = __builtin_inf();
    for (i64 h = 0; h < 721; h++) if (cnt[h]) for (i64 fb = 0; fb < integ.F; fb++) { integ.at(fb, h) /= cnt[h]; mn = rmin(mn, integ.at(fb, h)); }
    for (i64 h = 0; h < 721; h++) if (!cnt[h]) for (i64 fb = 0; fb < integ.F; fb++) integ.at(fb, h) = mn;
    Str e1 = ra ? "TVTIRa" : "TVTIGLon", e2 = ra ? "TVTMaxIRa" : "TVTMaxIGLon";
    if (wants(89)) plot2dSamples(Str("ezCon089") + G.antXNameL[0] + e1 + ".png", integ, "Ant", G.antLenM1, G.antXNameL[1] + e1 + ":  Doppler MHz from " + fmt("%.3f", G.freqCenter) + " MHz", false, false);
    if (wants(99)) plot2dSamples(Str("ezCon099") + G.antXNameL[0] + e2 + ".png", integ, "Ant", G.antLenM1, G.antXNameL[1] + e2 + ":  Doppler MHz from " + fmt("%.3f", G.freqCenter) + " MHz", true, false);
}

// ---------------------------------------------------------------- 087 with CSV / ifAvg outputs
static void ezCon087CsvDo(const Str& plotName) {
    Mat c = G.antXTVT; i64 yLen = c.F, L = c.N;
    if (G.ezCon087Csv < 4) {
        i64 lmax = L / 4;
        if (lmax > 0 && lmax < L) {
            i64 grp = (L / lmax) + 1, idx = 0, n = 0;
            for (n = 0; n < L; n += grp) { for (i64 fb = 0; fb < yLen; fb++) { double s = 0; i64 k = 0; for (i64 j = n; j < n + grp && j < L; j++) { s += c.at(fb, j); k++; } c.at(fb, idx) = s / (double)k; } idx++; }
            n -= grp;
            for (i64 fb = 0; fb < yLen; fb++) { double s = 0; i64 k = 0; for (i64 j = n; j < L; j++) { s += c.at(fb, j); k++; } c.at(fb, idx) = s / (double)k; }
            Vec<char> keep(L, 0); for (i64 j = 0; j <= idx && j < L; j++) keep[j] = 1; c = c.keepCols(keep);
        }
    }
    L = c.N;
    Str csvName = plotName.sub(0, plotName.len() - 4) + "Msh.csv";
    outln(Str("                         writing     ") + csvName);
    OutFile o; if (!o.open(csvName.c())) fatal(Str("Can not open ") + csvName);
    if (G.ezCon087Csv != 4) {
        Str h;
        if (G.ezCon087Csv == 5) { for (i64 i = 0; i < G.freqBinQty; i++) { double fq = G.freqBinQty > 1 ? G.freqAntMin + (G.freqAntMax - G.freqAntMin) * (double)i / (double)(G.freqBinQty - 1) : G.freqAntMin; h += Str(",") + pyFloat(fq); } }
        else for (i64 i = 0; i < yLen; i++) h += fmt(",%lld", i);
        o.w(h + "\n");
    }
    for (i64 n = 0; n < L; n++) {
        Str s;
        if (G.ezCon087Csv == 4) { for (i64 fb = 0; fb < yLen; fb++) { if (fb) s += ","; s += fmt("%.3g", c.at(fb, n)); } }
        else { s = G.ezCon087Csv == 5 ? (n < G.dataTimeUtc.n ? G.dataTimeUtc[n].iso() : Str("")) + ".," : fmt("%lld.,", n); for (i64 fb = 0; fb < yLen; fb++) { if (fb) s += ","; s += fmt("%.3g", c.at(fb, n)); } }
        o.w(s + "\n");
    }
    o.w("\n"); o.close();
    if (G.ezCon087Csv == 2) {
        Str azel = fmt("%04lld_%04lld_", (i64)(G.ezConOut.at(7, 0) * 10.), (i64)(G.ezConOut.at(8, 0) * 10.));
        Mat& a = G.antXTVT; Str dirOut = splitWs(G.titleS.c())[0]; dirOut = dirOut.sub(0, dirOut.len() - 4);
        Str base;
        for (i64 n = 0; n < a.N; n++) {
            Str iso = UtcTime::fromMjd(G.ezConOut.at(0, n)).iso();
            Str yymmdd_ = iso.sub(2, 4) + iso.sub(5, 7) + iso.sub(8, 10) + "_"; Str hhmmss = iso.sub(11, 13) + iso.sub(14, 16) + iso.sub(17, 19);
            if (!n) { base = azel + yymmdd_; outln(Str("\n   dirOut = ") + dirOut); if (!isDir(dirOut.c())) { makeDir(dirOut.c()); outln(Str("   Created new    ") + dirOut + "    output directory"); } }
            Str fn = dirOut + Str(PATHSEP == '\\' ? "\\" : "/") + base + fmt("%04lld.txt", n);
            OutFile w; if (!w.open(fn.c())) fatal(Str("Can not open ") + fn);
            i64 hh = strtol(hhmmss.sub(0, 2).c(), nullptr, 10);
            Str top = fmt("%lld/%lld/", strtol(yymmdd_.sub(2, 4).c(), nullptr, 10), strtol(yymmdd_.sub(4, 6).c(), nullptr, 10)) + iso.sub(0, 4) + fmt(" %lld:", hh) + hhmmss.sub(2, 4) + ":" + hhmmss.sub(4, 6);
            top += hh <= 12 ? " AM  Counts:451000\n" : " PM  Counts:451000\n";
            w.w(top);
            for (i64 fb = 0; fb < G.freqBinQty && fb < a.F; fb++) { double fq = G.freqBinQty > 1 ? G.freqAntMin + (G.freqAntMax - G.freqAntMin) * (double)fb / (double)(G.freqBinQty - 1) : G.freqAntMin; w.w(fmt("%0.9f  %0.9f\n", fq, a.at(fb, n) / 1e7)); }
            w.w("\n"); w.close();
        }
    }
}

// ---------------------------------------------------------------- Galactic plots (510 .. 550, 690, 800)
static void plotGalactic() {
    const Mat& vel = G.velGLonP180; const VI& cnt = G.velGLonP180Count; i64 F = vel.F;
    if (!G.velGLonP180CountSum || !F) return;
    i64 nonzero = 0; for (i64 i = 0; i < cnt.n; i++) nonzero += cnt[i] != 0;
    double vMax = vel.maxAll(), vMin = vel.minAll();
    double velSpanMax = G.dopplerSpanD2 * (299792458. / G.freqCenter) / 1000.;
    // reversed galactic longitude axis helper: x data are mirrored (-gLon) and labels re-written
    auto gLonAxis = [](Axes& a) { a.x0 = -180; a.x1 = 180; a.xSet = true; a.xTicksSet = true; double t[5] = {-180, -90, 0, 90, 180}; const char* l[5] = {"180", "90", "0", "-90", "-180"}; for (int k = 0; k < 5; k++) { a.xt.push(t[k]); a.xtl.push(Str(l[k])); } a.xlabel = "Galactic Longitude (degrees)"; };
    if (wants(510)) {
        Str name("ezCon510velGLon.png"); announce(name);
        Str vpm = G.fileWriteNameEzb.sub(0, G.fileWriteNameEzb.len() - 4) + (vMax < 0 ? Str("_n") + fmt("%06f", vMax) : Str("_p") + fmt("%06f", vMax)) + ".velPowerMax";
        OutFile o; if (o.open(vpm.c())) { o.w("\n"); o.close(); }
        Figure* f = newFig(name); f->ax.grid = false; PImage im; im.nx = 361; im.ny = (int)F; im.centers = true; im.levels = 100;
        im.v.resize(361 * F); for (i64 fb = 0; fb < F; fb++) for (i64 g = 0; g < 361; g++) im.v[fb * 361 + (360 - g)] = vel.at(fb, g);   // mirrored for 180 .. -180 axis
        im.x0 = -180; im.x1 = 180; im.y0 = -velSpanMax; im.y1 = velSpanMax; im.vmin = vMin; im.vmax = vMax; f->ax.images.push(im);
        f->ax.cbar = true; f->ax.cbMin = vMin; f->ax.cbMax = vMax; f->ax.cbLevels = 100; f->ax.cbPad = 0.06;
        f->ax.axl.push(PAxLine{true, 0, RGB{0, 0, 0}, 0.5 * PT}); for (int x = 90; x >= -90; x -= 90) f->ax.axl.push(PAxLine{false, (double)x, RGB{0, 0, 0}, 0.5 * PT});
        gLonAxis(f->ax); f->ax.y0 = -velSpanMax; f->ax.y1 = velSpanMax; f->ax.ySet = true;
        f->ax.ylabel = Str("Interpolated Velocity (km/s) by Galactic Longitude\nVelocity Count: Sum=") + commas(G.velGLonP180CountSum) + fmt(" Nonzero = %lld of %lld", nonzero, cnt.n);
        done(f);
    }
    if (wants(519)) {
        Str name("ezCon519velGLonCount.png"); announce(name);
        Figure* f = newFig(name); f->ax.grid = false; VD x, y; for (i64 g = 0; g < 361; g++) { x.push((double)(180 - g)); y.push((double)cnt[g]); }
        f->ax.lines.push(mkLine(x, y, "C0")); gLonAxis(f->ax);
        f->ax.ylabel = Str("Velocity Data Counts by Galactic Longitude\nVelocity Count: Sum=") + commas(G.velGLonP180CountSum) + fmt(" Nonzero=%lld of %lld", nonzero, cnt.n);
        done(f);
        OutFile o; if (!o.open("ezCon519velGLonCount.txt")) fatal("Can not open ezCon519velGLonCount.txt");
        Str hash; for (int k = 0; k < 80; k++) hash += '#';
        o.w("\ngLonDeg   velGLonCount   gLonDegForHaystackSrt.cmd        (RtoL)\n\n");
        for (i64 g = 0; g < 180; g++) o.w(fmt("%4lld  %5lld  %4lld  ", g - 180, cnt[g], g + 180) + hash.sub(0, rmin<i64>(cnt[g], 80)) + "\n");
        o.w(fmt("0000  %5lld  0000  ", cnt[180]) + hash.sub(0, rmin<i64>(cnt[180], 80)) + "\n");
        for (i64 g = 181; g < 361; g++) o.w(fmt("%4lld  %5lld  %4lld  ", g - 180, cnt[g], g - 180) + hash.sub(0, rmin<i64>(cnt[g], 80)) + "\n");
        o.w("\n\n\n\n\n* velGLonCount Things-To-Do for Haystack srt.cmd command file    (RtoL)");
        o.w("\n* velGLonCountTrigger = 15"); o.w("\n\n:5              * short pause of 5 seconds"); o.w("\n: record");
        o.w("\n* later, do not forget at the end,       : roff\n\n"); o.w("\n* 600 + 240 + 060 = 900 seconds = 10 + 4 + 1 minutes = 15 min data collection\n\n");
        for (i64 g = 0; g < 180; g++) if (cnt[g] <= 15) o.w(fmt(": G%03lld    * have %5lld\n:600\n:240\n:060\n*\n", g + 180, cnt[g]));
        for (i64 g = 180; g < 361; g++) if (cnt[g] <= 15) o.w(fmt(": G%03lld    * have %5lld\n:600\n:240\n:060\n*\n", g - 180, cnt[g]));
        o.close();
    }
    auto polar = [&](const Str& name, bool counts) {
        announce(name); Figure* f = newFig(name); f->polar = true; f->polNR = (int)F; f->polNT = 361; f->polV.resize(361 * F);
        double mn = __builtin_inf(), mx = -__builtin_inf();
        for (i64 g = 0; g < 361; g++) for (i64 fb = 0; fb < F; fb++) { double v = counts ? (double)cnt[g] : vel.at(fb, g); f->polV[g * F + fb] = v; mn = rmin(mn, v); mx = rmax(mx, v); }
        f->polVmin = mn; f->polVmax = mx;
        f->polThetaLbl.push(Str("-90")); f->polThetaLbl.push(Str("0")); f->polThetaLbl.push(Str("90")); f->polThetaLbl.push(Str("180 and -180"));
        f->polXlabel = "Galactic Longitude (degrees) of Spectra";
        f->polYlabel = counts ? Str("Velocity Data Counts by Galactic Longitude\nVelocity Count: Sum=") + commas(G.velGLonP180CountSum) + fmt(" Nonzero=%lld of %lld\n\n", nonzero, cnt.n)
                              : Str("Radius Is Increasing \"Velocity\",\n\nRadius Is Increasing Receding,\n\nRadius Is Decreasing Doppler\n\n");
        renderPolar(*f); delete f;
    };
    if (wants(520)) polar(Str("ezCon520velGLonPolar.png"), false);
    if (wants(529)) polar(Str("ezCon529velGLonPolarCount.png"), true);
    if (wants(530)) {
        Str name("ezCon530galDecGLon.png"); announce(name); Figure* f = newFig(name); f->ax.grid = false;
        PImage im; im.nx = 361; im.ny = 181; im.centers = true; im.levels = 20; im.v.resize(361 * 181); double mx = 0;
        for (i64 d = 0; d < 181; d++) for (i64 g = 0; g < 361; g++) { double v = (double)G.galDecP90GLonP180Count[d * 361 + g]; im.v[d * 361 + (360 - g)] = v; mx = rmax(mx, v); }
        im.x0 = -180; im.x1 = 180; im.y0 = 0; im.y1 = 180; im.vmin = 0; im.vmax = mx > 0 ? mx : 1; f->ax.images.push(im);
        f->ax.cbar = true; f->ax.cbMin = 0; f->ax.cbMax = im.vmax; f->ax.cbLevels = 20; f->ax.cbPad = 0.06;
        f->ax.axl.push(PAxLine{true, 90, RGB{0, 0, 0}, 0.5 * PT}); for (int x = 90; x >= -90; x -= 90) f->ax.axl.push(PAxLine{false, (double)x, RGB{0, 0, 0}, 0.5 * PT});
        gLonAxis(f->ax); f->ax.y0 = 0; f->ax.y1 = 180; f->ax.ySet = true; f->ax.yTicksSet = true;
        const char* yl[7] = {"-90", "-60", "-30", "0", "30", "60", "90"}; for (int k = 0; k < 7; k++) { f->ax.yt.push(30. * k); f->ax.ytl.push(Str(yl[k])); }
        f->ax.ylabel = Str("Velocity Counts on Declination by Galactic Longitude\nVelocity Count Sum = ") + commas(G.velGLonP180CountSum);
        done(f);
    }
    double level = G.ezConVelGLonEdgeLevel ? G.ezConVelGLonEdgeLevel : G.ezConVelGLonEdgeFrac * (vMax - vMin) + vMin;
    VD uEdge(361, RT_NAN), lEdge(361, RT_NAN);
    for (i64 g = 0; g < 361; g++) if (cnt[g]) {
        i64 first = -1, last = -1; for (i64 fb = 0; fb < F; fb++) if (level <= vel.at(fb, g)) { if (first < 0) first = fb; last = fb; }
        if (first > 0 || (first == 0 && last > 0)) { uEdge[g] = (double)last; lEdge[g] = (double)first; }   // numpy .any() is False when the only index is 0
    }
    double vStep = G.freqStep * (299792458. / G.freqCenter) / 1000.; i64 half = (i64)((double)F / 2.);
    VD uVel(361), lVel(361); for (i64 g = 0; g < 361; g++) { uVel[g] = (uEdge[g] - (double)half) * vStep; lVel[g] = (lEdge[g] - (double)half) * vStep; }
    Str lev = G.ezConVelGLonEdgeLevel ? fmt("\nezConVelGLonEdgeLevel = %0.4f", G.ezConVelGLonEdgeLevel) : fmt("\nezConVelGLonEdge: Frac=%0.4f Level=%0.4f", G.ezConVelGLonEdgeFrac, level);
    if (wants(541)) {
        Str name("ezCon541velGLonEdges.png"); announce(name);
        Figure* f = newFig(name); f->ax.grid = false; VD x; for (i64 g = 0; g < 361; g++) x.push((double)(180 - g));
        PLine r = mkLine(x, uVel, "r"); r.line = false; r.marker = 2; r.ms = 6 * PT; PLine b = mkLine(x, lVel, "b"); b.line = false; b.marker = 2; b.ms = 6 * PT;
        f->ax.lines.push(r); f->ax.lines.push(b); gLonAxis(f->ax);
        f->ax.ylabel = Str("Velocity Edge: Upper (Red) and Lower (Blue) (km/s)") + lev; f->ax.y0 = -270; f->ax.y1 = 270; f->ax.ySet = true;
        done(f);
    }
    if (wants(550)) {
        Str name("ezCon550galRot.png"); announce(name); Figure* f = newFig(name);
        VD x, y; for (int k = 0; k <= 90; k++) { x.push(26000. * sin(k * D2R)); y.push(uVel[180 + k] + 218. * sin(k * D2R)); }
        PLine g = mkLine(x, y, "g"); g.line = false; g.marker = 2; g.ms = 6 * PT; f->ax.lines.push(g);
        f->ax.xlabel = "Gas Radius from Galactic Center (Light Years)"; f->ax.x0 = 0; f->ax.x1 = 26000; f->ax.xSet = true; f->ax.xTicksSet = true;
        const char* xl[6] = {"0", "5,000", "10,000", "15,000", "20,000", "25,000"}; for (int k = 0; k < 6; k++) { f->ax.xt.push(5000. * k); f->ax.xtl.push(Str(xl[k])); }
        f->ax.ylabel = Str("Gas Max Velocity around Galactic Center (km/s)") + lev; done(f);
    }
    if (wants(690)) {
        double yMin = 0.95 * vMin, yMax = 1.05 * vMax;
        for (i64 g = 0; g < 361; g++) if (cnt[g]) {
            Str gs = g < 180 ? fmt("-%03lld", 180 - g) : fmt("+%03lld", g - 180);
            Str name = g < 180 ? fmt("ezCon690_%03lldgLonDegM%sByFreqAvg.png", g, gs.sub(1, 4).c()) : fmt("ezCon690_%03lldgLonDegP%sByFreqAvg.png", g, gs.sub(1, 4).c());
            announce(name); Figure* f = newFig(name);
            VD x(F), y(F); for (i64 fb = 0; fb < F; fb++) { x[fb] = fb < G.byFreqBinX.n ? -G.byFreqBinX[fb] : 0; y[fb] = vel.at(fb, g); }
            f->ax.lines.push(mkLine(x, y, "C0"));
            f->ax.xlabel = Str("Doppler MHz from ") + fmt("%.3f", G.freqCenter) + " MHz"; f->ax.x0 = -G.dopplerSpanD2; f->ax.x1 = G.dopplerSpanD2; f->ax.xSet = true;
            if (!isNan(yMin) && !isNan(yMax)) { f->ax.y0 = yMin; f->ax.y1 = yMax; f->ax.ySet = true; }
            f->ax.ylabel = Str("Average ") + G.antXNameL[1] + "TV Spectrum\n\nGalactic Longitude = " + gs + " degrees";
            done(f);
        }
    }
}
static void plot800() {
    Str name = Str("ezCon800") + G.antXNameL[0] + "TVTMaxIdxGLon.png"; announce(name);
    VI am = G.antXTVT.argmaxAxis0(); Figure* f = newFig(name); f->ax.grid = false;
    PLine g; g.c = colorByName("green"); g.line = false; g.marker = 3; g.ms = 1.0 * PT * 2; PLine r = g; r.c = colorByName("red");
    for (i64 n = 0; n < G.antLen; n++) { g.x.push(G.ezConOut.at(4, n)); g.y.push((double)am[n]); r.x.push(G.ezConOut.at(4, n) + 360.); r.y.push((double)am[n]); }
    f->ax.lines.push(g); f->ax.lines.push(r);
    f->ax.xlabel = "Galactic Longitude (degrees)"; f->ax.x0 = 0; f->ax.x1 = 360; f->ax.xSet = true;
    f->ax.ylabel = Str("Index of ") + G.antXNameL[1] + "TVT Spectrum Maximum (increasing freq)"; f->ax.y0 = 0; f->ax.y1 = 400; f->ax.ySet = true;
    done(f);
}
