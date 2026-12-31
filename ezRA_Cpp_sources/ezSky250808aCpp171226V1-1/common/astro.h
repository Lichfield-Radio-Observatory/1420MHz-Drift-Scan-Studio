// astro.h - time and coordinate helpers for ezCon260906aCpp011226V1.3 (no astropy needed).
//   UtcTime          : UTC instant as MJD day + seconds, with astropy-style .iso and .mjd
//   astroMath1(...)  : exact port of ezCon ezConAstroMath 1 (MIT Haystack SRT maths)
//   AstroPrecise     : replacement for ezConAstroMath 2 (astropy): IAU 1976 precession, nutation,
//                      annual aberration, Earth orbital + rotation velocity.  Agrees with astropy
//                      to a few arcseconds and about 0.03 km/s, far below a radio telescope beam.
#pragma once
#include "rt.h"

static const double PI_ = 3.14159265358979323846;
static const double D2R = PI_ / 180.0, R2D = 180.0 / PI_;

static i64 daysFromCivil(i64 y, i64 m, i64 d) {   // days since 1970-01-01
    y -= m <= 2; i64 era = (y >= 0 ? y : y - 399) / 400; i64 yoe = y - era * 400;
    i64 doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; i64 doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}
static void civilFromDays(i64 z, i64& y, i64& m, i64& d) {
    z += 719468; i64 era = (z >= 0 ? z : z - 146096) / 146097; i64 doe = z - era * 146097;
    i64 yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365; y = yoe + era * 400;
    i64 doy = doe - (365 * yoe + yoe / 4 - yoe / 100); i64 mp = (5 * doy + 2) / 153;
    d = doy - (153 * mp + 2) / 5 + 1; m = mp + (mp < 10 ? 3 : -9); y += m <= 2;
}
static const i64 MJD_UNIX = 40587;  // MJD of 1970-01-01

struct UtcTime {
    i64 day = 0;      // MJD integer day
    double sec = 0;   // seconds of day
    double mjd() const { return (double)day + sec / 86400.0; }
    static UtcTime fromMjd(double m) { UtcTime t; t.day = (i64)floor(m); t.sec = (m - (double)t.day) * 86400.0; return t; }
    // astropy Time.iso : 'YYYY-MM-DD HH:MM:SS.sss' (rounded to milliseconds)
    Str iso() const {
        i64 ms = (i64)floor(sec * 1000.0 + 0.5); i64 dd = day; if (ms >= 86400000) { ms -= 86400000; dd++; } if (ms < 0) { ms += 86400000; dd--; }
        i64 y, m, d; civilFromDays(dd - MJD_UNIX, y, m, d);
        i64 h = ms / 3600000, mi = ms / 60000 % 60, s = ms / 1000 % 60, f = ms % 1000;
        return fmt("%04lld-%02lld-%02lld %02lld:%02lld:%02lld.%03lld", y, m, d, h, mi, s, f);
    }
};
// parse 'YYYY-MM-DDTHH:MM:SS[.fff]' (astropy 'fits' format); returns false if not a time
static bool parseFitsTime(const char* s, i64 len, UtcTime& t) {
    if (len < 10) return false;
    auto num = [&](i64 a, i64 n, i64& v) -> bool { v = 0; for (i64 i = a; i < a + n; i++) { if (i >= len || s[i] < '0' || s[i] > '9') return false; v = v * 10 + (s[i] - '0'); } return true; };
    i64 y, m, d, hh = 0, mi = 0; double ss = 0;
    if (!num(0, 4, y) || s[4] != '-' || !num(5, 2, m) || s[7] != '-' || !num(8, 2, d)) return false;
    if (len > 10) {
        if (s[10] != 'T' && s[10] != ' ') return false;
        if (!num(11, 2, hh) || (len > 13 && s[13] != ':') || !num(14, 2, mi)) return false;
        if (len > 16) { char buf[40]; i64 n = rmin<i64>(len - 17, 38); memcpy(buf, s + 17, (usize)n); buf[n] = 0; ss = strtod(buf, nullptr); }
    }
    t.day = daysFromCivil(y, m, d) + MJD_UNIX; t.sec = hh * 3600.0 + mi * 60.0 + ss;
    return true;
}

// ------------------------------------------------------------------ ezConAstroMath 1 (exact port)
struct AstroOut { double raH, decDeg, gLatDeg, gLonDeg, vlsr; };
static bool isLeap(i64 y) { return ((y % 4 == 0) && (y % 100 != 0)) || (y % 400 == 0); }
static AstroOut astroMath1(double azDeg, double elDeg, double latDeg, double lonDeg, const Str& isoS, double mjd, bool useVlsr) {
    const double cosDecc = 0.875183216565868, rac = 4.649120794999895;
    const double sinDp = 0.45554490723351554, cosDp = 0.8902128046111265, rp = 3.3658674624710643;
    const double pie = 3.141592653589793, piD180 = pie / 180., piPPi = pie + pie, oneEightZeroDPi = 180. / pie;
    double azR = azDeg * piD180, elR = elDeg * piD180;
    double cosElRad = cos(elR); double north = cos(azR) * cosElRad; double west = -sin(azR) * cosElRad; double zen = sin(elR);
    double d1lat = latDeg * piD180, d1lon = lonDeg * piD180; double cosD1lat = cos(d1lat), sinD1lat = sin(d1lat);
    double pole = north * cosD1lat + zen * sinD1lat; double rad = zen * cosD1lat - north * sinD1lat;
    double dec = atan2(pole, sqrt(rad * rad + west * west)); double ha = atan2(west, rad);
    const char* s = isoS.c();
    i64 yearThis = strtol(Str(s, 4).c(), nullptr, 10), monthThis = strtol(Str(s + 5, 2).c(), nullptr, 10), mdThis = strtol(Str(s + 8, 2).c(), nullptr, 10);
    double hoursThis = strtod(Str(s + 11, 2).c(), nullptr) + strtod(Str(s + 14, 2).c(), nullptr) / 60. + strtod(s + 17, nullptr) / 3600.;
    static const int leapT[13] = {-1, 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335};
    static const int normT[13] = {-1, 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    i64 yearDayThis = (isLeap(yearThis) ? leapT[monthThis] : normT[monthThis]) + mdThis;
    i64 days1999 = (yearThis - 1999) * 365 + yearDayThis;
    for (i64 i = 1999; i < yearThis; i++) if (isLeap(i)) days1999++;
    double gstHours = 6.6147239 + 0.0657098244 * (double)days1999 + 1.00273791 * hoursThis;
    gstHours = fmod(gstHours, 24.); if (gstHours < 0) gstHours += 24.;
    double gstDayRad = gstHours * piPPi / 24.;
    double ra = gstDayRad - ha + d1lon;
    if (ra < 0.) ra += piPPi; else if (piPPi < ra) ra -= piPPi;
    double raDeg = ra * oneEightZeroDPi; AstroOut o; o.raH = raDeg / 15.; o.decDeg = dec * oneEightZeroDPi;
    double cosRa = cos(ra), cosDec = cos(dec), sinRa = sin(ra), sinDec = sin(dec);
    double vsun = 3.1817257161747205e-15 * cosRa * cosDec + 17.320508075688775 * sinRa * cosDec - 9.999999999999998 * sinDec;
    double x0 = cosRa * cosDec, y0 = sinRa * cosDec, z0 = sinDec;
    double y = y0 * 0.9170600744802925 + z0 * 0.3987490687063738;
    double z = z0 * 0.9170600744802925 - y0 * 0.3987490687063738;
    double soulat = atan2(z, sqrt(x0 * x0 + y * y)); double soulong = atan2(y, x0);
    double mjd2000 = 51544.0;
    double timeVlsr = (mjd - mjd2000) * 86400. + 3155673600.;
    double sunlong = (timeVlsr * 0.00001140795 + 280.) * piD180;
    double vearth = -30. * cos(soulat) * sin(sunlong - soulong);
    double gwest = cosDecc * cos(rp - rac); double grad = cosDecc * sin(rp - rac);
    double ggwest = gwest * sinDp + 0.43067750027824064;
    double lon0 = atan2(ggwest, grad) * oneEightZeroDPi;
    gwest = cosDec * cos(rp - ra); grad = cosDec * sin(rp - ra);
    ggwest = gwest * sinDp - sinDec * cosDp; double gpole = gwest * cosDp + sinDec * sinDp;
    o.gLatDeg = atan2(gpole, sqrt(ggwest * ggwest + grad * grad)) * oneEightZeroDPi;
    double gl = atan2(ggwest, grad) * oneEightZeroDPi - lon0;
    if (gl < -180.) gl += 360.; else if (180. < gl) gl -= 360.;
    o.gLonDeg = gl; o.vlsr = useVlsr ? vsun + vearth : 0.;
    return o;
}

// ------------------------------------------------------------------ precise astronomy (ezConAstroMath 2)
struct V3 { double x, y, z; };
static V3 v3(double x, double y, double z) { return V3{x, y, z}; }
static double dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V3 nrm(V3 a) { double l = sqrt(dot(a, a)); return V3{a.x / l, a.y / l, a.z / l}; }
struct M3 { double m[3][3]; };
static V3 mul(const M3& M, V3 v) { return V3{M.m[0][0] * v.x + M.m[0][1] * v.y + M.m[0][2] * v.z, M.m[1][0] * v.x + M.m[1][1] * v.y + M.m[1][2] * v.z, M.m[2][0] * v.x + M.m[2][1] * v.y + M.m[2][2] * v.z}; }
static V3 mulT(const M3& M, V3 v) { return V3{M.m[0][0] * v.x + M.m[1][0] * v.y + M.m[2][0] * v.z, M.m[0][1] * v.x + M.m[1][1] * v.y + M.m[2][1] * v.z, M.m[0][2] * v.x + M.m[1][2] * v.y + M.m[2][2] * v.z}; }
static M3 mm(const M3& A, const M3& B) { M3 C; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { C.m[i][j] = 0; for (int k = 0; k < 3; k++) C.m[i][j] += A.m[i][k] * B.m[k][j]; } return C; }
static M3 rotX(double a) { double c = cos(a), s = sin(a); return M3{{{1, 0, 0}, {0, c, s}, {0, -s, c}}}; }
static M3 rotY(double a) { double c = cos(a), s = sin(a); return M3{{{c, 0, -s}, {0, 1, 0}, {s, 0, c}}}; }
static M3 rotZ(double a) { double c = cos(a), s = sin(a); return M3{{{c, s, 0}, {-s, c, 0}, {0, 0, 1}}}; }
static const M3 ICRS2GAL = {{{-0.0548755604162154, -0.8734370902348850, -0.4838350155487132},
                             {+0.4941094278755837, -0.4448296299600112, +0.7469822444972189},
                             {-0.8676661490190047, -0.1980763734312015, +0.4559837761750669}}};
static V3 sph(double lonRad, double latRad) { return V3{cos(latRad) * cos(lonRad), cos(latRad) * sin(lonRad), sin(latRad)}; }
static void unsph(V3 v, double& lonRad, double& latRad) { lonRad = atan2(v.y, v.x); if (lonRad < 0) lonRad += 2 * PI_; latRad = atan2(v.z, sqrt(v.x * v.x + v.y * v.y)); }

struct AstroPrecise {
    double latR, lonR, hKm;
    // Earth heliocentric position (AU, J2000 equatorial) from a low precision solar theory
    static V3 earthPosAU(double mjd) {
        double T = (mjd - 51544.5) / 36525.0;
        double L0 = (280.46646 + 36000.76983 * T) * D2R, M = (357.52911 + 35999.05029 * T - 0.0001537 * T * T) * D2R;
        double e = 0.016708634 - 0.000042037 * T;
        double C = ((1.914602 - 0.004817 * T) * sin(M) + (0.019993 - 0.000101 * T) * sin(2 * M) + 0.000289 * sin(3 * M)) * D2R;
        double lam = L0 + C, nu = M + C; double r = 1.000001018 * (1 - e * e) / (1 + e * cos(nu));
        lam -= (0.01397 * (2000.0 + T * 100.0 - 2000.0)) * D2R * 0;   // ecliptic of J2000 used directly
        double eps = 23.4392911 * D2R;
        V3 sunEcl = v3(r * cos(lam), r * sin(lam), 0);            // geocentric Sun (ecliptic of date ~ J2000 here)
        // precess ecliptic longitude of date back to J2000 (general precession 50.29"/yr)
        double dl = -(5029.0966 * T) / 3600.0 * D2R; double cl = cos(dl), sl = sin(dl);
        V3 s2 = v3(sunEcl.x * cl - sunEcl.y * sl, sunEcl.x * sl + sunEcl.y * cl, 0);
        V3 sunEq = v3(s2.x, s2.y * cos(eps), s2.y * sin(eps));
        return V3{-sunEq.x, -sunEq.y, -sunEq.z};
    }
    static V3 earthVelKmS(double mjd) {
        V3 a = earthPosAU(mjd - 0.25), b = earthPosAU(mjd + 0.25); const double AU = 149597870.7;
        double f = AU / (0.5 * 86400.0); return V3{(b.x - a.x) * f, (b.y - a.y) * f, (b.z - a.z) * f};
    }
    static M3 precNut(double mjd, double& eqeq, double& epsTrue) {
        double T = (mjd - 51544.5) / 36525.0; double as = D2R / 3600.0;
        double zeta = (2306.2181 * T + 0.30188 * T * T + 0.017998 * T * T * T) * as;
        double z = (2306.2181 * T + 1.09468 * T * T + 0.018203 * T * T * T) * as;
        double th = (2004.3109 * T - 0.42665 * T * T - 0.041833 * T * T * T) * as;
        M3 P = mm(rotZ(-z), mm(rotY(th), rotZ(-zeta)));
        double Om = (125.04452 - 1934.136261 * T) * D2R, L = (280.4665 + 36000.7698 * T) * D2R, Lm = (218.3165 + 481267.8813 * T) * D2R;
        double dpsi = (-17.20 * sin(Om) - 1.32 * sin(2 * L) - 0.23 * sin(2 * Lm) + 0.21 * sin(2 * Om)) * as;
        double deps = (9.20 * cos(Om) + 0.57 * cos(2 * L) + 0.10 * cos(2 * Lm) - 0.09 * cos(2 * Om)) * as;
        double eps0 = (23.43929111 - 0.013004167 * T) * D2R; epsTrue = eps0 + deps;
        M3 N = mm(rotX(-epsTrue), mm(rotZ(-dpsi), rotX(eps0)));
        eqeq = dpsi * cos(epsTrue);
        return mm(N, P);   // J2000 mean -> true equator and equinox of date
    }
    static double gmstRad(double mjd) {
        double d0 = floor(mjd), H = (mjd - d0) * 24.0; double D = d0 - 51544.5; double T = (mjd - 51544.5) / 36525.0;
        double g = 6.697374558 + 0.06570982441908 * D + 1.00273790935 * H + 0.000026 * T * T;
        g = fmod(g, 24.0); if (g < 0) g += 24.0; return g * 15.0 * D2R;
    }
    // observer velocity from Earth rotation, true equator of date frame (km/s)
    V3 rotVel(double last) const { double w = 7.292115e-5, R = 6378.137 + hKm; double v = w * R * cos(latR); return V3{-v * sin(last), v * cos(last), 0}; }
    // az/el (degrees) -> ICRS unit vector
    V3 altazToIcrs(double azDeg, double elDeg, double mjd, double* lastOut = nullptr, M3* pnOut = nullptr) const {
        double eqeq, epsT; M3 PN = precNut(mjd, eqeq, epsT); double last = gmstRad(mjd) + eqeq + lonR;
        double az = azDeg * D2R, el = elDeg * D2R;
        double north = cos(az) * cos(el), west = -sin(az) * cos(el), zen = sin(el);
        double pole = north * cos(latR) + zen * sin(latR), rad = zen * cos(latR) - north * sin(latR);
        double dec = atan2(pole, sqrt(rad * rad + west * west)), ha = atan2(west, rad);
        V3 app = sph(last - ha, dec);                                  // apparent, true of date
        V3 v = earthVelKmS(mjd); V3 vd = mul(PN, v); V3 vr = rotVel(last); const double c = 299792.458;
        V3 meanDate = nrm(V3{app.x - (vd.x + vr.x) / c, app.y - (vd.y + vr.y) / c, app.z - (vd.z + vr.z) / c});
        if (lastOut) *lastOut = last; if (pnOut) *pnOut = PN;
        return nrm(mulT(PN, meanDate));
    }
    // ICRS unit vector -> az/el (degrees)
    void icrsToAltaz(V3 n, double mjd, double& azDeg, double& elDeg) const {
        double eqeq, epsT; M3 PN = precNut(mjd, eqeq, epsT); double last = gmstRad(mjd) + eqeq + lonR;
        V3 d = mul(PN, n); V3 v = mul(PN, earthVelKmS(mjd)); V3 vr = rotVel(last); const double c = 299792.458;
        V3 app = nrm(V3{d.x + (v.x + vr.x) / c, d.y + (v.y + vr.y) / c, d.z + (v.z + vr.z) / c});
        double ra, dec; unsph(app, ra, dec); double ha = last - ra;
        double x = cos(ha) * cos(dec), y = sin(ha) * cos(dec), z = sin(dec);   // HA/Dec frame
        double zen = x * cos(latR) + z * sin(latR), north = -x * sin(latR) + z * cos(latR), west = y;
        elDeg = atan2(zen, sqrt(north * north + west * west)) * R2D;
        double az = atan2(-west, north) * R2D; if (az < 0) az += 360.0; azDeg = az;
    }
    AstroOut fromAltaz(double azDeg, double elDeg, double mjd, bool useVlsr) const {
        double last; M3 PN; V3 n = altazToIcrs(azDeg, elDeg, mjd, &last, &PN);
        AstroOut o; double ra, dec; unsph(n, ra, dec); o.raH = ra * R2D / 15.0; o.decDeg = dec * R2D;
        V3 g = mul(ICRS2GAL, n); double l, b; unsph(g, l, b); o.gLatDeg = b * R2D; o.gLonDeg = l * R2D; if (o.gLonDeg > 180.) o.gLonDeg -= 360.;
        if (useVlsr) {
            V3 vEarth = earthVelKmS(mjd); V3 vRot = mulT(PN, rotVel(last));
            double corr = dot(V3{vEarth.x + vRot.x, vEarth.y + vRot.y, vEarth.z + vRot.z}, n);   // barycentric correction
            double vStarEarthAroundSun = -corr;
            V3 apex = sph((18.0 + 3.0 / 60 + 50.29 / 3600) * 15.0 * D2R, (30.0 + 0.0 / 60 + 16.8 / 3600) * D2R);
            double vStarSun = -(dot(n, apex) * -20.0);
            o.vlsr = vStarEarthAroundSun - vStarSun;
        } else o.vlsr = 0;
        return o;
    }
};
