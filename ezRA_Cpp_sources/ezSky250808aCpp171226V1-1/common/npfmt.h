// npfmt.h - numpy-compatible text formatting of float arrays (np.array2string with default print options)
#pragma once
#include "rt.h"
// numpy array2string of a 1-d float64 array (default print options: precision 8, floatmode 'maxprec')
static Str shortestFixed(double v, int maxd) { for (int d = 0; d <= maxd; d++) { Str b = fmt("%.*f", d, v); if (strtod(b.c(), nullptr) == v) return b; } return fmt("%.*f", maxd, v); }
static Str shortestSci(double v, int maxd) { for (int d = 0; d <= maxd; d++) { Str b = fmt("%.*e", d, v); if (strtod(b.c(), nullptr) == v) return b; } return fmt("%.*e", maxd, v); }
static Str npArrayStrSep(const double* v, int n, const char* sep) {
    double mxa = 0, mna = 1e300; bool anyNz = false, anyNonFinite = false;
    for (int i = 0; i < n; i++) { if (isNan(v[i])) { anyNonFinite = true; continue; } double a = fabs(v[i]); if (a != 0) { anyNz = true; mxa = rmax(mxa, a); mna = rmin(mna, a); } }
    bool expf = anyNz && (mxa >= 1e8 || mna < 0.0001 || mxa / mna > 1000.);
    Vec<Str> ip, fp, ep; int padL = 0, padR = 0, prec = 0, expSize = 0;
    for (int i = 0; i < n; i++) {
        if (isNan(v[i])) { ip.push(Str("")); fp.push(Str("")); ep.push(Str("")); continue; }
        Str s = expf ? shortestSci(v[i], 8) : shortestFixed(v[i], 8);
        Str mant = s, ex; if (expf) { i64 e = 0; while (e < s.len() && s[e] != 'e') e++; mant = s.sub(0, e); ex = s.sub(e + 1, s.len()); }
        i64 dot = 0; while (dot < mant.len() && mant[dot] != '.') dot++;
        Str I = mant.sub(0, dot), Fr = dot < mant.len() ? mant.sub(dot + 1, mant.len()) : Str("");
        if (!expf) { while (Fr.len() && Fr[Fr.len() - 1] == '0') Fr = Fr.sub(0, Fr.len() - 1); }
        ip.push(I); fp.push(Fr); ep.push(ex);
        padL = rmax(padL, (int)I.len()); prec = rmax(prec, (int)Fr.len());
        if (expf) expSize = rmax(expSize, (int)ex.len() - 1);
    }
    if (expf) padR = expSize + 2 + prec; else padR = prec;
    if (anyNonFinite) padL = rmax(padL, 3 - (padR + 1));
    Str r("[");
    for (int i = 0; i < n; i++) {
        if (i) r += sep;
        Str s;
        if (isNan(v[i])) { s = Str("nan"); i64 w = padL + padR + 1 - 3; Str sp; for (i64 k = 0; k < w; k++) sp += " "; r += sp + s; continue; }
        if (expf) {
            Str t = fmt("%.*e", prec, v[i]); i64 e = 0; while (e < t.len() && t[e] != 'e') e++;
            Str mant = t.sub(0, e), ex = t.sub(e + 1, t.len()); Str sg = ex.sub(0, 1), dg = ex.sub(1, ex.len()); while (dg.len() < expSize) dg = Str("0") + dg;
            while (dg.len() > rmax(2, expSize) && dg[0] == '0') dg = dg.sub(1, dg.len());
            s = mant + "e" + sg + dg;
            i64 dot = 0; while (dot < mant.len() && mant[dot] != '.') dot++;
            Str pad; for (i64 k = dot; k < padL; k++) pad += " "; s = pad + s;
        } else {
            Str I = ip[i], Fr = fp[i]; Str pad; for (i64 k = I.len(); k < padL; k++) pad += " ";
            s = pad + I + "." + Fr; for (i64 k = Fr.len(); k < padR; k++) s += " ";
        }
        r += s;
    }
    return r + "]";
}
static Str npArrayStr(const double* v, int n) { return npArrayStrSep(v, n, " "); }
// with summarisation like numpy (more than 1000 elements: first 3, '...', last 3) and a separator
static Str npArray2string(const VD& v, const char* sep) {
    if (v.n <= 1000) return npArrayStrSep(v.d, (int)v.n, sep);
    double e[6] = {v[0], v[1], v[2], v[v.n - 3], v[v.n - 2], v[v.n - 1]};
    Str s = npArrayStrSep(e, 6, sep);   // "[a<sep>b<sep>c<sep>x<sep>y<sep>z]": insert the summary after the third element
    i64 cnt = 0, pos = -1; i64 L = (i64)strlen(sep);
    for (i64 i = 0; i + L <= s.len(); i++) if (memcmp(s.c() + i, sep, (usize)L) == 0) { cnt++; if (cnt == 3) { pos = i + L; break; } }
    if (pos < 0) return s;
    return s.sub(0, pos) + "..." + sep + s.sub(pos, s.len());
}
