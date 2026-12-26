// polar.h - polar axes figure (matplotlib projection='polar') used by ezGal and ezGLon
#pragma once
#include "plot.h"
#include "viridis.h"
struct PolarScatter { VD th, r, c; RGB col{0, 0, 0}; double vmin = 0, vmax = 1, diam = 10, alpha = 1; };
struct PolarText { double th, r; Str s; RGB c; int ha, va; };
struct PolarFig {
    Str name, title, xlabel, ylabel; bool cbViridis = false; int nT = 0, nR = 0; VD img; double imMin = 0, imMax = 1;
    Vec<PolarScatter> sc; double rorigin = -0.5, rmax = 1; bool zeroNorth = false, zeroWest = false; RGB face{1, 1, 1};
    VD rgrids; VD thetaDeg; Vec<Str> thetaLbl; Vec<PolarText> texts; double cbMin = 0, cbMax = 1, cbAlpha = 1;
};
static void renderPolarFig(PolarFig& f) {
    fontInit();
    static Canvas cv; const double W = 1920, H = 1440; cv.init((int)(W + 2 * ORGX), (int)(H + 2 * ORGY));
    Rect R{ORGX + 0.125 * W, ORGY + 0.12 * H, ORGX + 0.9 * W, ORGY + 0.89 * H};
    double w = R.r - R.l, h = R.b - R.t;
    Rect C{R.l + w * 0.85, R.t, R.l + w * 0.85 + h / 20.0, R.b}; drawColorbar(cv, C, f.cbMin, f.cbMax, 0);
    if (f.cbViridis) for (int y = (int)C.t; y < (int)C.b; y++) { double fr = 1.0 - (y - (int)C.t + 0.5) / (double)((int)C.b - (int)C.t); RGB c = cmapViridis(fr); for (int x = (int)C.l + 2; x < (int)C.r - 2; x++) if (y > (int)C.t + 1 && y < (int)C.b - 2) cv.setPx(x, y, c); }
    double side = rmin(0.75 * w, h), bx1 = R.l + 0.75 * w, bx0 = bx1 - side, by0 = R.t + (h - side) / 2;
    double cx = (bx0 + bx1) / 2, cy = by0 + side / 2, rad = side / 2; const double PIc = 3.14159265358979323846;
    double rot = f.zeroWest ? PIc : (f.zeroNorth ? PIc / 2 : -PIc / 2);
    auto toXY = [&](double th, double r, double& x, double& y) { double rp = (r - f.rorigin) / (f.rmax - f.rorigin) * rad, ph = th + rot; x = cx + rp * cos(ph); y = cy - rp * sin(ph); };
    RGB black{0, 0, 0}, gridC = rgb255(176, 176, 176);
    for (int y = (int)(cy - rad) - 1; y <= (int)(cy + rad) + 1; y++) for (int x = (int)(cx - rad) - 1; x <= (int)(cx + rad) + 1; x++) {
        double dx = x + 0.5 - cx, dy = y + 0.5 - cy, rr = sqrt(dx * dx + dy * dy); if (rr > rad) continue;
        if (f.face.r != 1 || f.face.g != 1 || f.face.b != 1) cv.setPx(x, y, f.face);
        if (!f.nT) continue;
        double ph = atan2(-dy, dx), th = (ph - rot) * 180. / PIc; th = fmod(th, 360.); if (th < 0) th += 360.;
        int it = (int)floor(th + 0.5) % 360; if (it == 0) it = 360; if (it >= f.nT) continue;
        int ir = (int)floor(rr / rad * (f.rmax - f.rorigin) + f.rorigin + 0.5); if (ir < 0 || ir >= f.nR) continue;
        double v = f.img[(i64)it * f.nR + ir]; if (isNan(v)) continue;
        double span = f.imMax - f.imMin; cv.setPx(x, y, cmapGnuplot(span > 0 ? (v - f.imMin) / span : 0));
    }
    int cl = (int)(cx - rad) - 2, cr = (int)(cx + rad) + 2, ct = (int)(cy - rad) - 2, cb = (int)(cy + rad) + 2;
    for (i64 k = 0; k < f.sc.n; k++) {
        PolarScatter& s = f.sc[k]; bool cm = s.c.n > 0; double span = s.vmax - s.vmin;
        for (i64 i = 0; i < s.th.n; i++) {
            if (isNan(s.th[i]) || isNan(s.r[i])) continue;
            double x, y; toXY(s.th[i], s.r[i], x, y);
            double dx = x - cx, dy = y - cy; if (dx * dx + dy * dy > (rad + s.diam) * (rad + s.diam)) continue;
            cv.discMask(x, y, s.diam / 2);
            // clip to the circle
            for (int yy = (int)(y - s.diam); yy <= (int)(y + s.diam); yy++) for (int xx = (int)(x - s.diam); xx <= (int)(x + s.diam); xx++) {
                double ex = xx + 0.5 - cx, ey = yy + 0.5 - cy; if (ex * ex + ey * ey > rad * rad && xx >= 0 && yy >= 0 && xx < cv.w && yy < cv.h) cv.mask[(i64)yy * cv.w + xx] = 0;
            }
            RGB col = s.col; if (cm) col = isNan(s.c[i]) ? RGB{1, 1, 1} : cmapGnuplot(span > 0 ? (s.c[i] - s.vmin) / span : 0);
            cv.flushMask(col, cl, ct, cr, cb, (float)s.alpha);
        }
    }
    for (i64 k = 0; k < f.rgrids.n; k++) {
        double rp = (f.rgrids[k] - f.rorigin) / (f.rmax - f.rorigin) * rad; if (rp > rad + 0.5) continue;
        for (int j = 0; j < 720; j++) { double a0 = j * PIc / 360, a1 = (j + 1) * PIc / 360; cv.segMask(cx + rp * cos(a0), cy + rp * sin(a0), cx + rp * cos(a1), cy + rp * sin(a1), 0.8 * PT); }
        cv.flushMask(gridC);
    }
    for (i64 k = 0; k < f.thetaDeg.n; k++) {
        double x, y; toXY(f.thetaDeg[k] * PIc / 180, f.rmax, x, y); cv.line(cx, cy, x, y, 0.8 * PT, gridC);
    }
    for (int j = 0; j < 720; j++) { double a0 = j * PIc / 360, a1 = (j + 1) * PIc / 360; cv.segMask(cx + rad * cos(a0), cy + rad * sin(a0), cx + rad * cos(a1), cy + rad * sin(a1), 0.8 * PT); }
    cv.flushMask(black);
    double topY = cy - rad, botY = cy + rad, leftX = cx - rad;
    for (i64 k = 0; k < f.thetaDeg.n && k < f.thetaLbl.n; k++) {
        double ph = f.thetaDeg[k] * PIc / 180 + rot; double ex = cos(ph), ey = -sin(ph);
        TextBox tb = textBox(f.thetaLbl[k], 0); double half = fabs(ex) * tb.w / 2 + fabs(ey) * tb.h / 2, d = rad + 30 + half;
        double tx = cx + ex * d, ty = cy + ey * d;
        drawText(cv, tx, ty, f.thetaLbl[k], 0, black, 0, 1, 1);
        topY = rmin(topY, ty - tb.h / 2); botY = rmax(botY, ty + tb.h / 2); leftX = rmin(leftX, tx - tb.w / 2);
    }
    for (i64 k = 0; k < f.texts.n; k++) { PolarText& t = f.texts[k]; double x, y; toXY(t.th, t.r, x, y); drawText(cv, x, y, t.s, 0, t.c, 0, t.ha, t.va, t.ha); }
    if (f.xlabel.len()) drawText(cv, cx, botY + 4 * PT, f.xlabel, 0, black, 0, 1, 0, 1);
    if (f.ylabel.len()) drawText(cv, leftX - 40, cy, f.ylabel, 0, black, 90, 1, 2, 1);
    drawText(cv, cx, topY - 6 * PT, f.title, 1, black, 0, 1, 2, 1);
    if (f.cbAlpha < 1) for (int y = (int)C.t + 2; y < (int)C.b - 2; y++) for (int x = (int)C.l + 2; x < (int)C.r - 2; x++) cv.blend(x, y, RGB{1, 1, 1}, (float)(1 - f.cbAlpha));
    finishCanvas(cv, f.name);
}
