// plot.h - small native plotting engine for ezCon260906aCpp241226V1.4.
// Imitates the matplotlib / seaborn figures that the Python ezCon makes (6.4 x 4.8 inch at 300 dpi,
// DejaVu Sans text, 'gnuplot' colour map, tight bounding box) and writes PNG files directly.
#pragma once
#include "rt.h"
#include "deflate.h"
#include "font_data.h"

struct RGB { float r, g, b; };
static RGB rgb255(int r, int g, int b) { return RGB{r / 255.f, g / 255.f, b / 255.f}; }
static RGB colorByName(const char* s) {
    Str n(s);
    if (n == "g" || n == "green") return n == "g" ? RGB{0, 0.5f, 0} : rgb255(0, 128, 0);
    if (n == "b" || n == "blue") return RGB{0, 0, 1};
    if (n == "r" || n == "red") return RGB{1, 0, 0};
    if (n == "y") return RGB{0.75f, 0.75f, 0};
    if (n == "yellow") return RGB{1, 1, 0};
    if (n == "violet") return rgb255(238, 130, 238);
    if (n == "orange") return rgb255(255, 165, 0);
    if (n == "grey" || n == "gray") return rgb255(128, 128, 128);
    if (n == "brown") return rgb255(165, 42, 42);
    if (n == "black" || n == "k") return RGB{0, 0, 0};
    if (n == "white") return RGB{1, 1, 1};
    if (n == "C0") return rgb255(31, 119, 180);
    return RGB{0, 0, 0};
}
static RGB cmapGnuplot(double x) {
    if (isNan(x)) return RGB{1, 1, 1};
    if (x < 0) x = 0; if (x > 1) x = 1;
    x = floor(x * 255.0 + 0.5) / 255.0;          // matplotlib uses a 256 entry lookup table
    double r = sqrt(x), g = x * x * x, b = sin(2 * 3.14159265358979323846 * x); if (b < 0) b = 0;
    return RGB{(float)r, (float)g, (float)b};
}

// ------------------------------------------------------------------ fonts
struct Font { int px, asc, desc; const int (*glyph)[5]; const float* adv; Vec<u8> bits; };
static Font g_font[2];
static void fontInit() {
    static bool done = false; if (done) return; done = true;
    const char* hex[2] = {FONT0_HEX, FONT1_HEX};
    g_font[0].px = FONT0_PX; g_font[0].asc = FONT0_ASC; g_font[0].desc = FONT0_DESC; g_font[0].glyph = FONT0_GLYPH; g_font[0].adv = FONT0_ADV;
    g_font[1].px = FONT1_PX; g_font[1].asc = FONT1_ASC; g_font[1].desc = FONT1_DESC; g_font[1].glyph = FONT1_GLYPH; g_font[1].adv = FONT1_ADV;
    for (int k = 0; k < 2; k++) {
        const char* h = hex[k]; i64 L = (i64)strlen(h); g_font[k].bits.resize(L / 2);
        for (i64 i = 0; i < L / 2; i++) {
            auto hv = [](char c) { return c <= '9' ? c - '0' : c - 'a' + 10; };
            g_font[k].bits[i] = (u8)(hv(h[2 * i]) * 16 + hv(h[2 * i + 1]));
        }
    }
}
// decode UTF-8 into glyph indices
static Vec<int> glyphIdx(const char* s) {
    Vec<int> r; const u8* p = (const u8*)s;
    while (*p) {
        u32 c = *p++;
        if (c >= 0xC0) { int k = c >= 0xF0 ? 3 : (c >= 0xE0 ? 2 : 1); c &= (0x3F >> k); while (k-- && *p) c = (c << 6) | (*p++ & 0x3F); }
        int g = 0;
        if (c >= 32 && c < 127) g = (int)c - 32; else if (c == 0x2212) g = 95; else if (c == 0xB0) g = 96; else g = '?' - 32;
        r.push(g);
    }
    return r;
}
// minus sign as matplotlib draws it
static Str uminus(const Str& s) { Str r; for (i64 i = 0; i < s.len(); i++) { if (s[i] == '-') r += "\xE2\x88\x92"; else r += s[i]; } return r; }

// ------------------------------------------------------------------ canvas
struct Canvas {
    int w = 0, h = 0; Vec<float> px;   // rgb
    Vec<float> mask; int mx0, my0, mx1, my1;  // coverage accumulation for one primitive group
    int dx0 = 0, dy0 = 0, dx1 = -1, dy1 = -1;   // dirty rectangle (pixels written since init)
    // the canvas is reused between figures: only the dirty part is cleared again (saves ~120 MB of memory writes per plot)
    void init(int W, int H) {
        if (W == w && H == h && px.n == (i64)W * H * 3) {
            for (int y = dy0; y <= dy1; y++) { float* p = &px[((i64)y * w + dx0) * 3]; for (i64 k = 0; k < (i64)(dx1 - dx0 + 1) * 3; k++) p[k] = 1.f; }
        } else { w = W; h = H; px.resize((i64)W * H * 3); px.fill(1.f); mask.resize((i64)W * H); mask.fill(0.f); }
        mx0 = W; my0 = H; mx1 = my1 = -1; dx0 = W; dy0 = H; dx1 = dy1 = -1;
    }
    inline void dirty(int x, int y) { if (x < dx0) dx0 = x; if (x > dx1) dx1 = x; if (y < dy0) dy0 = y; if (y > dy1) dy1 = y; }
    inline void blend(int x, int y, RGB c, float a) {
        if (x < 0 || y < 0 || x >= w || y >= h || a <= 0) return; if (a > 1) a = 1;
        float* p = &px[((i64)y * w + x) * 3]; p[0] += (c.r - p[0]) * a; p[1] += (c.g - p[1]) * a; p[2] += (c.b - p[2]) * a; dirty(x, y);
    }
    inline void setPx(int x, int y, RGB c) { if (x < 0 || y < 0 || x >= w || y >= h) return; float* p = &px[((i64)y * w + x) * 3]; p[0] = c.r; p[1] = c.g; p[2] = c.b; dirty(x, y); }
    inline void cover(int x, int y, float a) {
        if (x < 0 || y < 0 || x >= w || y >= h || a <= 0) return;
        float& m = mask[(i64)y * w + x]; if (a > m) m = a;
        if (x < mx0) mx0 = x; if (x > mx1) mx1 = x; if (y < my0) my0 = y; if (y > my1) my1 = y;
    }
    void flushMask(RGB c, int cx0 = -1, int cy0 = -1, int cx1 = 1 << 30, int cy1 = 1 << 30) {
        if (mx1 < 0) return;
        for (int y = my0; y <= my1; y++) for (int x = mx0; x <= mx1; x++) {
            float& m = mask[(i64)y * w + x];
            if (m > 0) { if (x >= cx0 && x <= cx1 && y >= cy0 && y <= cy1) blend(x, y, c, m); m = 0; }
        }
        mx0 = w; my0 = h; mx1 = my1 = -1;
    }
    void fillRect(double x0, double y0, double x1, double y1, RGB c) {
        if (x1 < x0) rswap(x0, x1); if (y1 < y0) rswap(y0, y1);
        int ix0 = (int)floor(x0), ix1 = (int)ceil(x1), iy0 = (int)floor(y0), iy1 = (int)ceil(y1);
        for (int y = iy0; y < iy1; y++) {
            float cy = (float)(rmin(y + 1.0, y1) - rmax((double)y, y0)); if (cy <= 0) continue;
            for (int x = ix0; x < ix1; x++) { float cx = (float)(rmin(x + 1.0, x1) - rmax((double)x, x0)); if (cx > 0) blend(x, y, c, cx * cy); }
        }
    }
    // thick anti-aliased segment into the coverage mask
    void segMask(double ax, double ay, double bx, double by, double lw) {
        double r = lw * 0.5; double dx = bx - ax, dy = by - ay, L2 = dx * dx + dy * dy;
        int x0 = (int)floor(rmin(ax, bx) - r - 1), x1 = (int)ceil(rmax(ax, bx) + r + 1), y0 = (int)floor(rmin(ay, by) - r - 1), y1 = (int)ceil(rmax(ay, by) + r + 1);
        if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 >= w) x1 = w - 1; if (y1 >= h) y1 = h - 1;
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            double px_ = x + 0.5, py_ = y + 0.5, t = L2 > 0 ? ((px_ - ax) * dx + (py_ - ay) * dy) / L2 : 0;
            if (t < 0) t = 0; if (t > 1) t = 1;
            double ex = ax + t * dx - px_, ey = ay + t * dy - py_; double d = sqrt(ex * ex + ey * ey);
            double a = r + 0.5 - d; if (a > 0) cover(x, y, (float)(a > 1 ? 1 : a));
        }
    }
    void discMask(double cx, double cy, double rad) {
        int x0 = (int)floor(cx - rad - 1), x1 = (int)ceil(cx + rad + 1), y0 = (int)floor(cy - rad - 1), y1 = (int)ceil(cy + rad + 1);
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            double d = sqrt((x + 0.5 - cx) * (x + 0.5 - cx) + (y + 0.5 - cy) * (y + 0.5 - cy)); double a = rad + 0.5 - d;
            if (a > 0) cover(x, y, (float)(a > 1 ? 1 : a));
        }
    }
    void line(double ax, double ay, double bx, double by, double lw, RGB c) { segMask(ax, ay, bx, by, lw); flushMask(c); }
};

// text metrics: width of a single line in pixels
static double textWidth(const char* s, int fi) { Vec<int> g = glyphIdx(s); double wsum = 0; for (i64 i = 0; i < g.n; i++) wsum += g_font[fi].adv[g[i]]; return wsum; }
static Vec<Str> splitLines(const Str& s) { Vec<Str> r; i64 a = 0; for (i64 i = 0; i <= s.len(); i++) if (i == s.len() || s[i] == '\n') { r.push(s.sub(a, i)); a = i + 1; } return r; }
struct TextBox { double w, h; };
static TextBox textBox(const Str& s, int fi) {
    Vec<Str> L = splitLines(s); double wmax = 0; for (i64 i = 0; i < L.n; i++) wmax = rmax(wmax, textWidth(L[i].c(), fi));
    double lineH = g_font[fi].px * 1.2; return TextBox{wmax, (L.n - 1) * lineH + (g_font[fi].asc + g_font[fi].desc)};
}
// ha: 0 left 1 center 2 right ; va: 0 top 1 center 2 bottom 3 baseline ; angle degrees counter-clockwise ;
// multialign: 0 left 1 center
static void drawText(Canvas& cv, double x, double y, const Str& s, int fi, RGB col, double angle = 0, int ha = 0, int va = 3, int malign = 0) {
    fontInit();
    const Font& F = g_font[fi];
    Vec<Str> L = splitLines(s); TextBox tb = textBox(s, fi);
    int W = (int)ceil(tb.w) + 4, H = (int)ceil(tb.h) + 4; if (W <= 4 && H <= 4) return;
    Vec<float> a((i64)W * H, 0.f);
    double lineH = F.px * 1.2;
    for (i64 li = 0; li < L.n; li++) {
        double lw = textWidth(L[li].c(), fi); double pen = 2 + (malign == 1 ? (tb.w - lw) / 2 : (malign == 2 ? tb.w - lw : 0));
        double base = 2 + F.asc + li * lineH;
        Vec<int> g = glyphIdx(L[li].c());
        for (i64 k = 0; k < g.n; k++) {
            const int* gr = F.glyph[g[k]]; int gw = gr[1], gh = gr[2], ox = gr[3], oy = gr[4];
            int px0 = (int)floor(pen + ox + 0.5), py0 = (int)floor(base + oy + 0.5);
            for (int yy = 0; yy < gh; yy++) for (int xx = 0; xx < gw; xx++) {
                int X = px0 + xx, Y = py0 + yy; if (X < 0 || Y < 0 || X >= W || Y >= H) continue;
                float v = F.bits[gr[0] + yy * gw + xx] / 255.f; float& t = a[(i64)Y * W + X]; t = t + v - t * v;
            }
            pen += F.adv[g[k]];
        }
    }
    // anchor point inside the unrotated box
    double axp = 2 + (ha == 0 ? 0 : (ha == 1 ? tb.w / 2 : tb.w));
    double ayp = va == 0 ? 2 : (va == 1 ? 2 + tb.h / 2 : (va == 2 ? 2 + tb.h : 2 + F.asc + (L.n - 1) * lineH));
    double th = angle * 3.14159265358979323846 / 180.0, ca = cos(th), sa = sin(th);
    if (angle == 0) {
        int ox = (int)floor(x - axp + 0.5), oy = (int)floor(y - ayp + 0.5);
        for (int yy = 0; yy < H; yy++) for (int xx = 0; xx < W; xx++) { float v = a[(i64)yy * W + xx]; if (v > 0) cv.blend(ox + xx, oy + yy, col, v); }
        return;
    }
    // rotated: destination pixel -> source via inverse rotation (screen y is down, so CCW angle)
    double corners[4][2] = {{0, 0}, {(double)W, 0}, {0, (double)H}, {(double)W, (double)H}};
    double mnx = 1e30, mny = 1e30, mxx = -1e30, mxy = -1e30;
    for (auto& c : corners) { double dx = c[0] - axp, dy = c[1] - ayp; double rx = x + dx * ca + dy * sa, ry = y - dx * sa + dy * ca; mnx = rmin(mnx, rx); mxx = rmax(mxx, rx); mny = rmin(mny, ry); mxy = rmax(mxy, ry); }
    for (int Y = (int)floor(mny); Y <= (int)ceil(mxy); Y++) for (int X = (int)floor(mnx); X <= (int)ceil(mxx); X++) {
        double dx = X + 0.5 - x, dy = Y + 0.5 - y;
        double sx = dx * ca - dy * sa + axp - 0.5, sy = dx * sa + dy * ca + ayp - 0.5;
        int ix = (int)floor(sx), iy = (int)floor(sy); double fx = sx - ix, fy = sy - iy;
        if (ix < -1 || iy < -1 || ix >= W || iy >= H) continue;
        auto at = [&](int u, int v) -> double { return (u < 0 || v < 0 || u >= W || v >= H) ? 0.0 : a[(i64)v * W + u]; };
        double v = at(ix, iy) * (1 - fx) * (1 - fy) + at(ix + 1, iy) * fx * (1 - fy) + at(ix, iy + 1) * (1 - fx) * fy + at(ix + 1, iy + 1) * fx * fy;
        if (v > 0.002) cv.blend(X, Y, col, (float)v);
    }
}

// ------------------------------------------------------------------ ticks (matplotlib MaxNLocator + ScalarFormatter)
static VD maxNTicks(double vmin, double vmax, int nbins = 9) {
    VD out; if (!(vmax > vmin)) { out.push(vmin); return out; }
    const double steps[] = {1, 2, 2.5, 5, 10};
    double dv = vmax - vmin, raw = dv / nbins, scale = pow(10.0, floor(log10(raw)));
    double offset = 0;  // matplotlib also removes a large offset first; not needed for our ranges
    double ext[8]; int ne = 0; ext[ne++] = 0.1 * steps[3]; for (int i = 0; i < 5; i++) ext[ne++] = steps[i]; ext[ne++] = 10 * steps[1];
    // extended steps: [0.5? ...] -> use [0.5,1,2,2.5,5,10,20] like matplotlib's _extended_steps
    double cand[7] = {0.5, 1, 2, 2.5, 5, 10, 20};
    int istep = 6; for (int i = 0; i < 7; i++) if (cand[i] * scale >= raw * (1 - 1e-12)) { istep = i; break; }
    for (int k = istep; k >= 0; k--) {
        double step = cand[k] * scale;
        double best = floor(vmin / step) * step;
        double lowE = (vmin - best) / step, highE = (vmax - best) / step;
        // _Edge_integer.le / ge with tolerance
        auto closeTo = [&](double ms, double edge) { double tol = rmax(1e-10, 1e-10 * fabs(offset / step)); (void)tol; return fabs(ms - edge) < 1e-10 * rmax(1.0, fabs(best / step)); };
        double lo = floor(lowE); if (closeTo(lowE, lo + 1)) lo += 1;
        double hi = ceil(highE); if (closeTo(highE, hi - 1)) hi -= 1;
        VD t; for (double i = lo; i <= hi + 0.5; i++) t.push(i * step + best);
        int nt = 0; for (i64 i = 0; i < t.n; i++) if (t[i] <= vmax + 1e-12 * dv && t[i] >= vmin - 1e-12 * dv) nt++;
        out = t; if (nt >= 2) break;
    }
    (void)ext; (void)ne;
    return out;
}
struct TickFmt { double offset = 0; int oom = 0; int decimals = 0; };
static TickFmt scalarFormat(const VD& visible, double vmin, double vmax) {
    TickFmt f; if (visible.n == 0) return f;
    double lmin = vmin, lmax = vmax; (void)lmin;
    // offset (matplotlib _compute_offset, offset threshold 4)
    double lo = visible[0], hi = visible[0]; for (i64 i = 0; i < visible.n; i++) { lo = rmin(lo, visible[i]); hi = rmax(hi, visible[i]); }
    lo = rmin(lo, vmin); hi = rmax(hi, vmax); (void)lmax;
    lo = vmin; hi = vmax;
    if (!(lo == hi || (lo <= 0 && 0 <= hi))) {
        double amin = rmin(fabs(lo), fabs(hi)), amax = rmax(fabs(lo), fabs(hi)); double sign = lo < 0 ? -1 : 1;
        int oomMax = (int)ceil(log10(amax)); int oom = oomMax;
        while (oom > -400 && floor(amin / pow(10.0, oom)) == floor(amax / pow(10.0, oom))) oom--;
        oom += 1;
        if ((amax - amin) / pow(10.0, oom) <= 1e-2) { oom = oomMax; while (oom > -400 && !(floor(amax / pow(10.0, oom)) - floor(amin / pow(10.0, oom)) > 1)) oom--; oom += 1; }
        if (floor(amax / pow(10.0, oom)) >= 1000) f.offset = sign * floor(amax / pow(10.0, oom)) * pow(10.0, oom);
    }
    // order of magnitude (power limits -5, 6)
    double m = 0; for (i64 i = 0; i < visible.n; i++) m = rmax(m, fabs(visible[i] - f.offset));
    if (m > 0) { int o = (int)floor(log10(m)); if (o <= -5 || o >= 6) f.oom = o; }
    // decimals
    VD ll; for (i64 i = 0; i < visible.n; i++) ll.push((visible[i] - f.offset) / pow(10.0, f.oom));
    if (ll.n >= 2) {
        double mn = ll[0], mx = ll[0]; for (i64 i = 0; i < ll.n; i++) { mn = rmin(mn, ll[i]); mx = rmax(mx, ll[i]); }
        double rng = mx - mn; if (rng <= 0) rng = fabs(mx) > 0 ? fabs(mx) : 1;
        int rngOom = (int)floor(log10(rng)); int sig = rmax(0, 3 - rngOom); double thresh = 1e-3 * pow(10.0, rngOom);
        while (sig >= 0) {
            bool ok = true; double p = pow(10.0, sig);
            for (i64 i = 0; i < ll.n; i++) if (fabs(ll[i] - round(ll[i] * p) / p) >= thresh) { ok = false; break; }
            if (ok) sig--; else break;
        }
        f.decimals = sig + 1;
    }
    return f;
}
static Str fmtTick(double v, const TickFmt& f) {
    double x = (v - f.offset) / pow(10.0, f.oom); if (fabs(x) < 1e-12 * pow(10.0, f.decimals)) x = 0;
    Str s = fmt("%.*f", f.decimals, x); if (s == "-0" || s.startsWith("-0.") ) { bool allz = true; for (i64 i = 1; i < s.len(); i++) if (s[i] != '0' && s[i] != '.') allz = false; if (allz) s = s.sub(1, s.len()); }
    return uminus(s);
}
static Str offsetText(const TickFmt& f) {
    Str r;
    if (f.oom) r += uminus(fmt("1e%d", f.oom));
    if (f.offset != 0) {
        Str o = fmt("%.10e", f.offset); // mantissa trimming
        i64 e = 0; while (e < o.len() && o[e] != 'e') e++;
        Str man = o.sub(0, e), ex = o.sub(e + 1, o.len());
        while (man.contains(".") && (man.endsWith("0"))) man = man.sub(0, man.len() - 1);
        if (man.endsWith(".")) man = man.sub(0, man.len() - 1);
        int exv = (int)strtol(ex.c(), nullptr, 10);
        Str t = (f.offset > 0 ? Str("+") : Str("")) + man + (exv ? fmt("e%d", exv) : Str(""));
        r += uminus(t);
    }
    return r;
}

// ------------------------------------------------------------------ figure model
struct PLine { VD x, y; RGB c; double lw = 6.25; int marker = 0; double ms = 25; bool line = true; };
// marker: 0 none, 1 'o', 2 '.', 3 '|'
struct PImage {             // pcolormesh / heatmap / contourf on a regular grid of cells
    int nx = 0, ny = 0; VD v;  // v[iy*nx+ix]
    double x0 = 0, x1 = 1, y0 = 0, y1 = 1;  // data extent of the whole grid (cell edges)
    double vmin = 0, vmax = 1; int levels = 0;  // levels>0: contourf-like bilinear + quantised
    bool centers = false;   // contourf: values are at grid points (x0..x1 are point coordinates)
};
struct PAxLine { bool horiz; double v; RGB c; double lw; };
struct PText { double x, y; Str s; };
struct Axes {
    double x0 = 0, x1 = 1, y0 = 0, y1 = 1; bool xSet = false, ySet = false;
    bool xTicksSet = false, yTicksSet = false; VD xt, yt; Vec<Str> xtl, ytl;
    double xRot = 0; int xHa = 1; bool xAnchor = false; double yRot = 0;
    bool yTicksRight = false, yLabelRight = false, noYTicks = false, noXTicks = false;
    Str xlabel, ylabel, title; bool grid = false; bool spines = true; bool tickMarks = true;
    Vec<PLine> lines; Vec<PImage> images; Vec<PAxLine> axl; Vec<PText> texts;
    bool cbar = false; double cbMin = 0, cbMax = 1; int cbLevels = 0; double cbPad = 0.05;
    int yFmtMode = 0; // 0 auto
};

static void autoscaleAxes(Axes& a) {
    double xmn = 1e300, xmx = -1e300, ymn = 1e300, ymx = -1e300; bool any = false;
    for (i64 k = 0; k < a.lines.n; k++) {
        const PLine& L = a.lines[k];
        for (i64 i = 0; i < L.y.n; i++) {
            double xv = L.x.n ? L.x[i] : (double)i, yv = L.y[i]; if (isNan(xv) || isNan(yv)) continue;
            xmn = rmin(xmn, xv); xmx = rmax(xmx, xv); ymn = rmin(ymn, yv); ymx = rmax(ymx, yv); any = true;
        }
    }
    for (i64 k = 0; k < a.images.n; k++) { xmn = rmin(xmn, rmin(a.images[k].x0, a.images[k].x1)); xmx = rmax(xmx, rmax(a.images[k].x0, a.images[k].x1)); ymn = rmin(ymn, rmin(a.images[k].y0, a.images[k].y1)); ymx = rmax(ymx, rmax(a.images[k].y0, a.images[k].y1)); any = true; }
    if (!any) { xmn = 0; xmx = 1; ymn = 0; ymx = 1; }
    if (!a.xSet) {
        if (xmx == xmn) { xmn -= 0.05 * (fabs(xmn) > 0 ? fabs(xmn) : 1); xmx += 0.05 * (fabs(xmx) > 0 ? fabs(xmx) : 1); if (xmn == xmx) { xmn -= 1; xmx += 1; } }
        double m = 0.05 * (xmx - xmn); a.x0 = xmn - (a.images.n ? 0 : m); a.x1 = xmx + (a.images.n ? 0 : m);
    }
    if (!a.ySet) {
        if (ymx == ymn) { double d = fabs(ymn) > 0 ? 0.05 * fabs(ymn) : 0.055; ymn -= d; ymx += d; }
        double m = 0.05 * (ymx - ymn); a.y0 = ymn - (a.images.n ? 0 : m); a.y1 = ymx + (a.images.n ? 0 : m);
    }
}
// x view limits after plotting y against index 0..n-1 (what plt.xticks() sees before xlim is set)
static void autoXForIndex(i64 n, double& lo, double& hi) { double mx = (double)(n - 1); if (mx <= 0) { lo = -0.055; hi = 0.055; return; } lo = -0.05 * mx; hi = 1.05 * mx; }

struct Figure {
    int W = 1920, H = 1440;                       // 6.4 x 4.8 inch at 300 dpi
    double axL = 0.125, axB = 0.11, axR = 0.9, axT = 0.88;
    Axes ax; Str fileName;
    bool polar = false;
    // polar specific
    int polNR = 0, polNT = 0; VD polV; double polVmin = 0, polVmax = 1; Vec<Str> polThetaLbl; Str polXlabel, polYlabel;
};

// ------------------------------------------------------------------ asynchronous PNG saving
struct SaveJob { Vec<u8> rgb; int w, h; Str name; };
static Vec<Thread> g_saveThreads; static Vec<SaveJob*> g_saveJobs; static int g_maxThreads = 0; static i64 g_pngCount = 0;
static void saveWorker(void* p) { SaveJob* j = (SaveJob*)p; writePng(j->name.c(), j->rgb.d, j->w, j->h); j->rgb.release(); }
static void saveJoinOldest() { if (!g_saveThreads.n) return; threadJoin(g_saveThreads[0]); delete g_saveJobs[0]; g_saveThreads.erase(0); g_saveJobs.erase(0); }
static void saveJoinAll() { while (g_saveThreads.n) saveJoinOldest(); }
static void saveAsync(SaveJob* j) {
    crcInit();
    if (!g_maxThreads) g_maxThreads = rmax(1, cpuCount() - 1);
    while (g_saveThreads.n >= g_maxThreads) saveJoinOldest();
    Thread t; if (threadStart(t, saveWorker, j)) { g_saveThreads.push(t); g_saveJobs.push(j); }
    else { saveWorker(j); delete j; }
    g_pngCount++;
}

// ------------------------------------------------------------------ rendering
static const double PT = 300.0 / 72.0;       // pixels per point
static const double ORGX = 700, ORGY = 400;  // figure origin inside the larger canvas (room for tight bbox)
struct Rect { double l, t, r, b; };
static void finishCanvas(Canvas& cv, const Str& name) {
    // convert the dirty part to 8 bit, then crop to the drawn (non white) pixels plus 0.1 inch (tight bounding box)
    int X0 = rmax(0, cv.dx0), Y0 = rmax(0, cv.dy0), X1 = cv.dx1, Y1 = cv.dy1;
    if (X1 < X0 || Y1 < Y0) { X0 = Y0 = 0; X1 = Y1 = 10; }
    int DW = X1 - X0 + 1, DH = Y1 - Y0 + 1; Vec<u8> d8((i64)DW * DH * 3);
    int x0 = DW, y0 = DH, x1 = -1, y1 = -1;
    for (int y = 0; y < DH; y++) {
        const float* p = &cv.px[((i64)(y + Y0) * cv.w + X0) * 3]; u8* o = d8.d + (i64)y * DW * 3;
        for (i64 k = 0; k < (i64)DW * 3; k++) { float v = p[k] * 255.f + 0.5f; o[k] = (u8)(v < 0.f ? 0.f : (v > 255.f ? 255.f : v)); }
        int a = 0; while (a < DW && o[a * 3] == 255 && o[a * 3 + 1] == 255 && o[a * 3 + 2] == 255) a++;
        if (a == DW) continue;
        int b = DW - 1; while (b > a && o[b * 3] == 255 && o[b * 3 + 1] == 255 && o[b * 3 + 2] == 255) b--;
        if (a < x0) x0 = a; if (b > x1) x1 = b; if (y < y0) y0 = y; y1 = y;
    }
    if (x1 < 0) { x0 = y0 = 0; x1 = rmin(10, DW - 1); y1 = rmin(10, DH - 1); }
    const int pad = 30;
    SaveJob* j = new SaveJob(); j->w = x1 - x0 + 1 + 2 * pad; j->h = y1 - y0 + 1 + 2 * pad; j->name = name; j->rgb.resize((i64)j->w * j->h * 3);
    memset(j->rgb.d, 255, (usize)j->rgb.n);
    for (int y = y0; y <= y1; y++) memcpy(j->rgb.d + ((i64)(y - y0 + pad) * j->w + pad) * 3, d8.d + ((i64)y * DW + x0) * 3, (usize)(x1 - x0 + 1) * 3);
    if (fileExists(name.c())) removeFile(name.c());   // like ezCon, force a new file date
    saveAsync(j);
}

static void drawColorbar(Canvas& cv, Rect cb, double vmin, double vmax, int levels) {
    int H = (int)(cb.b - cb.t);
    for (int y = 0; y < H; y++) {
        double f = 1.0 - (y + 0.5) / H;
        if (levels > 0) { int k = (int)floor(f * levels); if (k >= levels) k = levels - 1; f = (k + 0.5) / levels; }
        RGB c = cmapGnuplot(f); for (int x = (int)cb.l; x < (int)cb.r; x++) cv.setPx(x, (int)cb.t + y, c);
    }
    VD t = maxNTicks(vmin, vmax, 9); VD vis; for (i64 i = 0; i < t.n; i++) if (t[i] >= vmin - 1e-9 * (vmax - vmin) && t[i] <= vmax + 1e-9 * (vmax - vmin)) vis.push(t[i]);
    TickFmt tf = scalarFormat(vis, vmin, vmax);
    for (i64 i = 0; i < vis.n; i++) {
        double y = cb.b - (vis[i] - vmin) / (vmax - vmin) * (cb.b - cb.t);
        cv.line(cb.r, y, cb.r + 3.5 * PT, y, 0.8 * PT, RGB{0, 0, 0});
        drawText(cv, cb.r + 7 * PT, y, fmtTick(vis[i], tf), 0, RGB{0, 0, 0}, 0, 0, 1);
    }
    Str ot = offsetText(tf); if (ot.len()) drawText(cv, cb.l, cb.t - 6, ot, 0, RGB{0, 0, 0}, 0, 0, 2);
}

static void renderAxes(Canvas& cv, Axes& a, Rect R) {
    autoscaleAxes(a);
    double W = R.r - R.l, Hh = R.b - R.t;
    auto X = [&](double v) { return R.l + (v - a.x0) / (a.x1 - a.x0) * W; };
    auto Y = [&](double v) { return R.b - (v - a.y0) / (a.y1 - a.y0) * Hh; };
    RGB black{0, 0, 0};
    // images
    for (i64 k = 0; k < a.images.n; k++) {
        PImage& im = a.images[k]; double span = im.vmax - im.vmin; if (!(span > 0)) span = 1;
        for (int py = (int)R.t; py < (int)ceil(R.b); py++) {
            double dy = a.y0 + (R.b - (py + 0.5)) / Hh * (a.y1 - a.y0);
            for (int pxi = (int)R.l; pxi < (int)ceil(R.r); pxi++) {
                double dx = a.x0 + (pxi + 0.5 - R.l) / W * (a.x1 - a.x0);
                double v;
                if (!im.centers) {
                    double fx = (dx - im.x0) / (im.x1 - im.x0) * im.nx, fy = (dy - im.y0) / (im.y1 - im.y0) * im.ny;
                    if (fx < 0 || fy < 0 || fx >= im.nx || fy >= im.ny) continue;
                    v = im.v[(i64)(int)fy * im.nx + (int)fx];
                } else {
                    double fx = (dx - im.x0) / (im.x1 - im.x0) * (im.nx - 1), fy = (dy - im.y0) / (im.y1 - im.y0) * (im.ny - 1);
                    if (fx < 0 || fy < 0 || fx > im.nx - 1 || fy > im.ny - 1) continue;
                    int ix = rmin((int)fx, im.nx - 2), iy = rmin((int)fy, im.ny - 2); if (ix < 0) ix = 0; if (iy < 0) iy = 0;
                    double tx = fx - ix, ty = fy - iy;
                    auto g = [&](int u, int w2) { return im.v[(i64)w2 * im.nx + u]; };
                    if (im.nx == 1 || im.ny == 1) v = g(rmin((int)(fx + 0.5), im.nx - 1), rmin((int)(fy + 0.5), im.ny - 1));
                    else v = g(ix, iy) * (1 - tx) * (1 - ty) + g(ix + 1, iy) * tx * (1 - ty) + g(ix, iy + 1) * (1 - tx) * ty + g(ix + 1, iy + 1) * tx * ty;
                }
                if (isNan(v)) continue;
                double f = (v - im.vmin) / span;
                if (im.levels > 0) { int kq = (int)floor(f * im.levels); if (kq >= im.levels) kq = im.levels - 1; if (kq < 0) kq = 0; f = (kq + 0.5) / im.levels; }
                cv.setPx(pxi, py, cmapGnuplot(f));
            }
        }
    }
    // ticks
    VD xv, yv; Vec<Str> xl, yl; TickFmt xf, yf;
    double xlo = rmin(a.x0, a.x1), xhi = rmax(a.x0, a.x1), ylo = rmin(a.y0, a.y1), yhi = rmax(a.y0, a.y1);
    if (a.xTicksSet) { for (i64 i = 0; i < a.xt.n; i++) if (a.xt[i] >= xlo - 1e-9 * (xhi - xlo) && a.xt[i] <= xhi + 1e-9 * (xhi - xlo)) { xv.push(a.xt[i]); xl.push(i < a.xtl.n ? a.xtl[i] : Str("")); } }
    else if (!a.noXTicks) { VD t = maxNTicks(xlo, xhi, 9); for (i64 i = 0; i < t.n; i++) if (t[i] >= xlo - 1e-10 * (xhi - xlo) && t[i] <= xhi + 1e-10 * (xhi - xlo)) xv.push(t[i]); xf = scalarFormat(xv, xlo, xhi); for (i64 i = 0; i < xv.n; i++) xl.push(fmtTick(xv[i], xf)); }
    if (a.yTicksSet) { for (i64 i = 0; i < a.yt.n; i++) if (a.yt[i] >= ylo - 1e-9 * (yhi - ylo) && a.yt[i] <= yhi + 1e-9 * (yhi - ylo)) { yv.push(a.yt[i]); yl.push(i < a.ytl.n ? a.ytl[i] : Str("")); } }
    else if (!a.noYTicks) { VD t = maxNTicks(ylo, yhi, 9); for (i64 i = 0; i < t.n; i++) if (t[i] >= ylo - 1e-10 * (yhi - ylo) && t[i] <= yhi + 1e-10 * (yhi - ylo)) yv.push(t[i]); yf = scalarFormat(yv, ylo, yhi); for (i64 i = 0; i < yv.n; i++) yl.push(fmtTick(yv[i], yf)); }
    RGB gridC = rgb255(176, 176, 176);
    if (a.grid) {
        for (i64 i = 0; i < xv.n; i++) cv.line(X(xv[i]), R.t, X(xv[i]), R.b, 0.8 * PT, gridC);
        for (i64 i = 0; i < yv.n; i++) cv.line(R.l, Y(yv[i]), R.r, Y(yv[i]), 0.8 * PT, gridC);
    }
    // lines and markers, clipped to the axes
    int cl = (int)floor(R.l), ct = (int)floor(R.t), cr = (int)ceil(R.r), cbm = (int)ceil(R.b);
    for (i64 k = 0; k < a.lines.n; k++) {
        PLine& L = a.lines[k];
        if (L.line && L.y.n > 1) {
            // decimate dense lines: keep per-pixel-column min/max envelope (looks identical, much faster)
            i64 n = L.y.n; double lastX = -1e30, lastY = 0; bool have = false;
            for (i64 i = 0; i < n; i++) {
                double xv0 = L.x.n ? L.x[i] : (double)i, yv0 = L.y[i];
                if (isNan(yv0) || isNan(xv0)) { have = false; continue; }
                double px_ = X(xv0), py_ = Y(yv0);
                if (have) {
                    if (fabs(px_ - lastX) < 0.3 && fabs(py_ - lastY) < 0.3) continue;
                    if (!((px_ < cl - 20 && lastX < cl - 20) || (px_ > cr + 20 && lastX > cr + 20) || (py_ < ct - 20 && lastY < ct - 20) || (py_ > cbm + 20 && lastY > cbm + 20)))
                        cv.segMask(lastX, lastY, px_, py_, L.lw);
                }
                lastX = px_; lastY = py_; have = true;
            }
            cv.flushMask(L.c, cl, ct, cr, cbm);
        }
        if (L.marker) {
            for (i64 i = 0; i < L.y.n; i++) {
                double xv0 = L.x.n ? L.x[i] : (double)i, yv0 = L.y[i]; if (isNan(yv0) || isNan(xv0)) continue;
                double px_ = X(xv0), py_ = Y(yv0); if (px_ < cl - 30 || px_ > cr + 30 || py_ < ct - 30 || py_ > cbm + 30) continue;
                if (L.marker == 1) cv.discMask(px_, py_, L.ms / 2);
                else if (L.marker == 2) cv.discMask(px_, py_, L.ms / 2 * 0.5);
                else if (L.marker == 3) cv.segMask(px_, py_ - L.ms / 2, px_, py_ + L.ms / 2, 1.0 * PT);
            }
            cv.flushMask(L.c, cl, ct, cr, cbm);
        }
    }
    for (i64 k = 0; k < a.axl.n; k++) {
        PAxLine& l = a.axl[k];
        if (l.horiz) { double y = Y(l.v); if (y >= R.t - 1 && y <= R.b + 1) cv.line(R.l, y, R.r, y, l.lw, l.c); }
        else { double x = X(l.v); if (x >= R.l - 1 && x <= R.r + 1) cv.line(x, R.t, x, R.b, l.lw, l.c); }
    }
    for (i64 k = 0; k < a.texts.n; k++) drawText(cv, X(a.texts[k].x), Y(a.texts[k].y), a.texts[k].s, 0, black, 0, 0, 3);
    // spines
    if (a.spines) {
        double sw = 0.8 * PT;
        cv.line(R.l, R.t, R.r, R.t, sw, black); cv.line(R.l, R.b, R.r, R.b, sw, black);
        cv.line(R.l, R.t, R.l, R.b, sw, black); cv.line(R.r, R.t, R.r, R.b, sw, black);
    }
    // tick marks and labels
    double tl = 3.5 * PT, tpad = 3.5 * PT;
    double xLabelBottom = R.b + tl + tpad;
    for (i64 i = 0; i < xv.n; i++) {
        double x = X(xv[i]); if (a.tickMarks) cv.line(x, R.b, x, R.b + tl, 0.8 * PT, black);
        if (!xl[i].len()) continue;
        if (a.xRot == 0) drawText(cv, x, R.b + tl + tpad, xl[i], 0, black, 0, 1, 0);
        else if (a.xAnchor) drawText(cv, x, R.b + tl + tpad, xl[i], 0, black, a.xRot, 2, 0);   // rotation_mode='anchor', ha=right
        else if (a.xRot == 90) drawText(cv, x, R.b + tl + tpad, xl[i], 0, black, 90, 2, 1);   // default rotation_mode, ha=center va=top
        else drawText(cv, x, R.b + tl + tpad, xl[i], 0, black, a.xRot, 1, 0, 0);
    }
    // estimate the depth of x tick labels to place the x label
    double xDepth = 0;
    for (i64 i = 0; i < xl.n; i++) {
        TextBox tb = textBox(xl[i], 0); double th = a.xRot * 3.14159265358979323846 / 180.0;
        double d = fabs(tb.w * sin(th)) + fabs(tb.h * cos(th)); xDepth = rmax(xDepth, d);
    }
    if (!xl.n) xDepth = 0;
    double yWidth = 0;
    for (i64 i = 0; i < yv.n; i++) {
        double y = Y(yv[i]);
        if (a.tickMarks) { if (a.yTicksRight) cv.line(R.r, y, R.r + tl, y, 0.8 * PT, black); else cv.line(R.l - tl, y, R.l, y, 0.8 * PT, black); }
        if (!yl[i].len()) continue;
        if (a.yTicksRight) drawText(cv, R.r + tl + tpad, y, yl[i], 0, black, 0, 0, 1);
        else drawText(cv, R.l - tl - tpad, y, yl[i], 0, black, 0, 2, 1);
        yWidth = rmax(yWidth, textBox(yl[i], 0).w);
    }
    Str xo = offsetText(xf); if (xo.len()) drawText(cv, R.r, xLabelBottom + xDepth + 4, xo, 0, black, 0, 2, 0);
    Str yo = offsetText(yf); if (yo.len()) drawText(cv, a.yTicksRight ? R.r : R.l, R.t - 8, yo, 0, black, 0, 0, 2);
    if (a.xlabel.len()) drawText(cv, (R.l + R.r) / 2, xLabelBottom + xDepth + 4 * PT, a.xlabel, 0, black, 0, 1, 0, 1);
    if (a.ylabel.len()) {
        if (a.yLabelRight) drawText(cv, R.r + tl + tpad + yWidth + 4 * PT, (R.t + R.b) / 2, a.ylabel, 0, black, 90, 1, 0, 1);
        else drawText(cv, R.l - tl - tpad - yWidth - 4 * PT, (R.t + R.b) / 2, a.ylabel, 0, black, 90, 1, 2, 1);
    }
    if (a.title.len()) drawText(cv, (R.l + R.r) / 2, R.t - 6 * PT, a.title, 1, black, 0, 1, 2, 1);
}

static void renderFigure(Figure& f) {
    fontInit();
    static Canvas cv; cv.init((int)(f.W + 2 * ORGX), (int)(f.H + 2 * ORGY));
    Rect R{ORGX + f.axL * f.W, ORGY + (1 - f.axT) * f.H, ORGX + f.axR * f.W, ORGY + (1 - f.axB) * f.H};
    if (f.ax.cbar) {
        double w = R.r - R.l; double cbx = R.l + w * (1 - 0.15); double cbh = R.b - R.t; double cbw = cbh / 20.0;
        double pad = f.ax.cbPad;
        Rect C{cbx, R.t, cbx + cbw, R.b};
        R.r = R.l + w * (1 - 0.15 - pad);
        drawColorbar(cv, C, f.ax.cbMin, f.ax.cbMax, f.ax.cbLevels);
    }
    renderAxes(cv, f.ax, R);
    finishCanvas(cv, f.fileName);
}

// polar heat map (ezCon520 and ezCon529): theta zero at the bottom (South), increasing counter-clockwise
static void renderPolar(Figure& f) {
    fontInit();
    static Canvas cv; cv.init((int)(f.W + 2 * ORGX), (int)(f.H + 2 * ORGY));
    Rect R{ORGX + f.axL * f.W, ORGY + (1 - f.axT) * f.H, ORGX + f.axR * f.W, ORGY + (1 - f.axB) * f.H};
    double w = R.r - R.l; double cbx = R.l + w * (1 - 0.15); double cbh = (R.b - R.t); Rect C{cbx, R.t, cbx + cbh / 20.0, R.b};
    drawColorbar(cv, C, f.polVmin, f.polVmax, 0);
    R.r = R.l + w * (1 - 0.15 - 0.1);
    double cx = (R.l + R.r) / 2, cy = (R.t + R.b) / 2, rad = rmin(R.r - R.l, R.b - R.t) / 2;
    const double PI = 3.14159265358979323846; double span = f.polVmax - f.polVmin; if (!(span > 0)) span = 1;
    for (int y = (int)(cy - rad); y <= (int)(cy + rad); y++) for (int x = (int)(cx - rad); x <= (int)(cx + rad); x++) {
        double dx = x + 0.5 - cx, dy = y + 0.5 - cy, r = sqrt(dx * dx + dy * dy); if (r > rad) continue;
        double th = atan2(dx, dy); if (th < 0) th += 2 * PI;       // 0 at bottom, counter-clockwise on screen (towards the right)
        double rr = r / rad * (f.polNR - 1);                          // radius axis 0 .. nR-1 (pcolormesh 'nearest')
        int ir = (int)floor(rr + 0.5); int it = (int)floor(th / (2 * PI) * 360.0 + 0.5);
        if (ir < 0 || ir >= f.polNR || it < 0 || it >= f.polNT) continue;
        double v = f.polV[(i64)it * f.polNR + ir]; if (isNan(v)) continue;
        cv.setPx(x, y, cmapGnuplot((v - f.polVmin) / span));
    }
    RGB black{0, 0, 0}, gridC = rgb255(176, 176, 176);
    // circle spine and the half radius grid circle
    for (int k = 0; k < 720; k++) { double a0 = k * PI / 360, a1 = (k + 1) * PI / 360; cv.segMask(cx + rad * cos(a0), cy + rad * sin(a0), cx + rad * cos(a1), cy + rad * sin(a1), 0.8 * PT); }
    cv.flushMask(black);
    for (int k = 0; k < 720; k++) { double a0 = k * PI / 360, a1 = (k + 1) * PI / 360, r2 = rad * 0.5; cv.segMask(cx + r2 * cos(a0), cy + r2 * sin(a0), cx + r2 * cos(a1), cy + r2 * sin(a1), 0.8 * PT); }
    cv.flushMask(gridC);
    double angs[4] = {90, 180, 270, 360};
    for (int k = 0; k < 4; k++) {
        double th = angs[k] * PI / 180; double ex = sin(th), ey = cos(th);
        cv.line(cx, cy, cx + ex * rad, cy + ey * rad, 0.8 * PT, gridC);
        if (k < f.polThetaLbl.n) drawText(cv, cx + ex * (rad + 22 * PT / 2.5), cy + ey * (rad + 22 * PT / 2.5), f.polThetaLbl[k], 0, black, 0, 1, 1);
    }
    if (f.polXlabel.len()) drawText(cv, cx, cy + rad + 30 * PT / 2.5 + 40, f.polXlabel, 0, black, 0, 1, 0, 1);
    if (f.polYlabel.len()) drawText(cv, cx - rad - 30, cy, f.polYlabel, 0, black, 90, 1, 2, 1);
    if (f.ax.title.len()) drawText(cv, cx, R.t - 6 * PT - 40, f.ax.title, 1, black, 0, 1, 2, 1);
    finishCanvas(cv, f.fileName);
}
