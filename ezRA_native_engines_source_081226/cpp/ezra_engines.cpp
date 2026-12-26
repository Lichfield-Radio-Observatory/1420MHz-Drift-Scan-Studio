// SPDX-License-Identifier: AGPL-3.0-only
// 1420MHz Drift Scan Studio V5.6 BETA (081226) - processing engines, C++ version.
// Copyright (C) 2026 Andrew Thornett - astronomy.me.uk - GNU AGPL-3.0 (see LICENSE.txt). Permanent BETA: no
// guarantees, use at your own risk.
//
// The same three routines exist in Python (the reference), C++ (this file), Rust and x86-64 assembly. Every exported
// function takes ONE pointer to a plain C structure and returns a 64-bit integer, so the four versions share one
// calling convention and the Python side (ctypes) treats them all alike.
//
//   ezr_parse_rows   ezCol data lines (timestamp, numbers, optional R flag) -> rows of doubles
//   ezr_runorder2d   running order statistic (k-th smallest in a window of w) along each row - interior points only
//   ezr_runmean2d    running mean (window w) along each row - interior points only
//
// Build (Windows, from Linux):  python3 -m ziglang c++ -target x86_64-windows-gnu -O2 -std=c++17 -shared -s
//                               -o ezra_engines_cpp.dll ezra_engines.cpp
// Build (Linux):                g++ -O2 -std=c++17 -shared -fPIC -s -o libezra_engines_cpp.so ezra_engines.cpp
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <charconv>
#include <system_error>

#if defined(_WIN32)
#define EZR_EXPORT extern "C" __declspec(dllexport)
#else
#define EZR_EXPORT extern "C" __attribute__((visibility("default")))
#endif

struct ParseArgs {              // must match the ctypes Structure in observing_tools (and the Rust and asm versions)
    const char *buf;            // file contents
    int64_t len;                // bytes in buf
    int64_t nbins;              // numbers per row (from the header's freqBinQty, or the first data row)
    double *vals;               // out: maxrows x nbins
    uint8_t *flags;             // out: 1 = reference (R) row, 0 = antenna row
    int64_t *offs;              // out: byte offset of each row's timestamp
    int64_t maxrows;            // capacity of vals / flags / offs
    int64_t nrej;               // out: data lines rejected (wrong number of values, bad number)
    int64_t nrows;              // out: rows stored
    int64_t nbins_out;          // out: numbers per row used (= nbins)
};

struct OrderArgs {
    const double *in;           // rows x n
    double *out;                // rows x n - only points h .. n-h-1 are written (h = w/2)
    int64_t rows, n, w, k;      // window w (odd), k-th smallest (0 = smallest, w-1 = largest)
};

struct MeanArgs {
    const double *in;
    double *out;
    int64_t rows, n, w;
};

static const double P10[23] = {1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14,
                               1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22};

static inline bool is_space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f'; }
static inline bool is_digit(char c) { return c >= '0' && c <= '9'; }

// Parse one number at p (< end). On success stores the value, returns the pointer after it; on failure returns
// nullptr. Accepts [+-]digits[.|,digits][(e|E)[+-]digits], nan and inf. Correctly rounded (the same double as
// Python's float()): an exact fast path for up to 15-16 digits and exponents up to 22, std::from_chars otherwise.
static const char *parse_number(const char *p, const char *end, double *v) {
    const char *s = p;
    bool neg = false;
    if (p < end && (*p == '+' || *p == '-')) { neg = (*p == '-'); ++p; }
    if (p < end && (*p == 'n' || *p == 'N' || *p == 'i' || *p == 'I')) {
        const char *w = (*p == 'n' || *p == 'N') ? "nan" : "inf";
        for (int i = 0; i < 3; ++i, ++p) {
            if (p >= end || (*p | 0x20) != w[i]) return nullptr;
        }
        if (w[0] == 'i' && end - p >= 5 && (p[0] | 0x20) == 'i' && (p[1] | 0x20) == 'n' && (p[2] | 0x20) == 'i' &&
            (p[3] | 0x20) == 't' && (p[4] | 0x20) == 'y') p += 5;
        *v = (w[0] == 'n') ? __builtin_nan("") : (neg ? -__builtin_inf() : __builtin_inf());
        return p;
    }
    uint64_t m = 0;
    int nd = 0, e10 = 0;
    bool any = false, extra = false;
    while (p < end && is_digit(*p)) {
        any = true;
        if (nd < 18) { m = m * 10 + (uint64_t)(*p - '0'); if (m) ++nd; }
        else { ++e10; extra = true; }
        ++p;
    }
    if (p < end && (*p == '.' || *p == ',') && ((p + 1 < end && is_digit(p[1])) || any)) {
        ++p;
        while (p < end && is_digit(*p)) {
            any = true;
            if (nd < 18) { m = m * 10 + (uint64_t)(*p - '0'); if (m) ++nd; --e10; }
            else extra = true;
            ++p;
        }
    }
    if (!any) return nullptr;
    if (p < end && (*p == 'e' || *p == 'E')) {
        const char *q = p + 1;
        bool eneg = false;
        if (q < end && (*q == '+' || *q == '-')) { eneg = (*q == '-'); ++q; }
        if (q < end && is_digit(*q)) {
            int ex = 0;
            while (q < end && is_digit(*q)) { if (ex < 100000) ex = ex * 10 + (*q - '0'); ++q; }
            e10 += eneg ? -ex : ex;
            p = q;
        }
    }
    double x;
    if (extra || m > (1ULL << 53) || e10 > 22 || e10 < -22) {
        // beyond the exact fast path: std::from_chars, correctly rounded like Python's float() and independent of
        // the locale (strtod would read a comma as the decimal point in some countries)
        char small[128];
        size_t n = (size_t)(p - s), j = 0;
        char *tmp = small;
        if (n >= sizeof(small)) {                       // very long numbers: a heap copy
            tmp = (char *)malloc(n + 1);
            if (!tmp) return nullptr;
        }
        for (size_t i = 0; i < n; ++i) {
            char c = s[i];
            if (i == 0 && c == '+') continue;
            tmp[j++] = (c == ',') ? '.' : c;
        }
        auto res = std::from_chars(tmp, tmp + j, x);
        if (tmp != small) free(tmp);
        if (res.ec == std::errc::result_out_of_range) x = (e10 > 0) ? (neg ? -__builtin_inf() : __builtin_inf())
                                                                     : (neg ? -0.0 : 0.0);
        else if (res.ec != std::errc()) return nullptr;
        *v = x;
        return p;
    }
    x = (double)m;                                   // exact: m <= 2^53
    if (e10 < 0) x /= P10[-e10];                     // one correctly rounded operation (10^22 is exact)
    else if (e10 > 0) x *= P10[e10];
    *v = neg ? -x : x;
    return p;
}

EZR_EXPORT int64_t ezr_version(void) { return 10000; }              // engines interface 1.0
EZR_EXPORT const char *ezr_name(void) { return "C++"; }

static inline bool ts_like(const char *q, const char *le) {     // ^\d{4}-\d\d-\d\dT as in the Python version
    if (le - q < 11) return false;
    static const char pat[] = "dddd-dd-ddT";
    for (int i = 0; i < 11; ++i) {
        if (pat[i] == 'd') { if (!is_digit(q[i])) return false; }
        else if (q[i] != pat[i]) return false;
    }
    return true;
}

EZR_EXPORT int64_t ezr_parse_rows(ParseArgs *a) {
    const char *p = a->buf, *end = a->buf + a->len;
    const int64_t nb = a->nbins;
    int64_t rows = 0, rej = 0;
    a->nrej = 0; a->nrows = 0; a->nbins_out = nb;
    if (nb <= 0) return -1;                              // the caller gives the number of values per row
    while (p < end) {
        const char *ls = p;
        const char *le = (const char *)memchr(p, '\n', (size_t)(end - p));
        if (!le) le = end;
        p = (le < end) ? le + 1 : end;
        const char *q = ls;
        while (q < le && is_space(*q)) ++q;
        if (!ts_like(q, le)) continue;                   // not a data line
        if (rows >= a->maxrows) break;
        const char *ts = q;
        while (q < le && !is_space(*q)) ++q;            // the timestamp
        double *dst = a->vals + rows * nb;
        int64_t cnt = 0;
        bool ok = true, ref = false;
        for (;;) {
            while (q < le && is_space(*q)) ++q;
            if (q >= le) break;
            double v;
            const char *r = parse_number(q, le, &v);
            if (r && (r >= le || is_space(*r))) {
                if (cnt < nb) dst[cnt] = v;
                ++cnt;
                q = r;
                continue;
            }
            if ((*q == 'R' || *q == 'r') && (q + 1 >= le || is_space(q[1]))) {   // the reference flag ends the line
                const char *t = q + 1;
                while (t < le && is_space(*t)) ++t;
                if (t >= le) { ref = true; break; }
            }
            ok = false;
            break;
        }
        if (!ok || cnt != nb) { ++rej; continue; }
        a->flags[rows] = ref ? 1 : 0;
        a->offs[rows] = (int64_t)(ts - a->buf);
        ++rows;
    }
    a->nrej = rej;
    a->nrows = rows;
    return rows;
}

// sorted window: remove one value equal to x, insert y - O(w)
static inline void win_replace(double *s, int64_t w, double x, double y) {
    int64_t i = 0;
    while (i < w && s[i] != x) ++i;
    if (i == w) i = w - 1;                               // cannot happen for finite input
    while (i + 1 < w && s[i + 1] < y) { s[i] = s[i + 1]; ++i; }
    while (i > 0 && s[i - 1] > y) { s[i] = s[i - 1]; --i; }
    s[i] = y;
}

EZR_EXPORT int64_t ezr_runorder2d(OrderArgs *a) {
    int64_t w = a->w, n = a->n, h = w / 2, k = a->k;
    if (w < 1 || (w & 1) == 0 || w > 255 || k < 0 || k >= w || n < w) return -1;
    double s[256];
    for (int64_t r = 0; r < a->rows; ++r) {
        const double *x = a->in + r * n;
        double *o = a->out + r * n;
        for (int64_t j = 0; j < w; ++j) {                 // first window, sorted by insertion
            double v = x[j];
            int64_t i = j;
            while (i > 0 && s[i - 1] > v) { s[i] = s[i - 1]; --i; }
            s[i] = v;
        }
        o[h] = s[k];
        for (int64_t c = h + 1; c < n - h; ++c) {
            win_replace(s, w, x[c - h - 1], x[c + h]);
            o[c] = s[k];
        }
    }
    return a->rows;
}

EZR_EXPORT int64_t ezr_runmean2d(MeanArgs *a) {
    int64_t w = a->w, n = a->n, h = w / 2;
    if (w < 1 || (w & 1) == 0 || n < w) return -1;
    for (int64_t r = 0; r < a->rows; ++r) {
        const double *x = a->in + r * n;
        double *o = a->out + r * n;
        for (int64_t c = h; c < n - h; ++c) {
            double sum = 0.0;                           // left to right, as numpy does for short windows
            for (int64_t j = c - h; j <= c + h; ++j) sum += x[j];
            o[c] = sum / (double)w;
        }
    }
    return a->rows;
}
