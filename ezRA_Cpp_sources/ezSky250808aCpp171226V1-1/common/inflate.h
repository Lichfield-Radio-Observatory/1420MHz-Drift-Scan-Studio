// inflate.h - small DEFLATE decoder (RFC 1951), zlib wrapper, ZIP (.npz) reader and .npy parser.
// Used for the embedded ezSky background map and for reading numpy .npz files (masks, Gal.npz, GLon.npz).
#pragma once
#include "rt.h"
#include "deflate.h"

struct InflBits {
    const u8* p; i64 n, pos = 0; u32 buf = 0; int cnt = 0; bool err = false;
    inline int need(int k) { while (cnt < k) { if (pos >= n) { err = true; return 0; } buf |= (u32)p[pos++] << cnt; cnt += 8; } return 1; }
    inline u32 bits(int k) { if (!k) return 0; need(k); u32 v = buf & ((1u << k) - 1); buf >>= k; cnt -= k; return v; }
};
struct Huff { u16 count[16]; u16 sym[320]; };
static void huffBuild(Huff& h, const u8* len, int n) {
    for (int i = 0; i < 16; i++) h.count[i] = 0;
    for (int i = 0; i < n; i++) h.count[len[i]]++;
    h.count[0] = 0; u16 offs[16]; offs[1] = 0; for (int i = 1; i < 15; i++) offs[i + 1] = offs[i] + h.count[i];
    for (int i = 0; i < n; i++) if (len[i]) h.sym[offs[len[i]]++] = (u16)i;
}
static int huffDecode(InflBits& b, const Huff& h) {
    int code = 0, first = 0, index = 0;
    for (int len = 1; len < 16; len++) {
        code |= (int)b.bits(1); int count = h.count[len];
        if (code - count < first) return h.sym[index + (code - first)];
        index += count; first += count; first <<= 1; code <<= 1;
        if (b.err) return -1;
    }
    return -1;
}
static bool inflateRaw(const u8* in, i64 n, Vec<u8>& out, i64* used = nullptr) {
    InflBits b; b.p = in; b.n = n;
    static const u8 ORD[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    int last;
    do {
        last = (int)b.bits(1); int type = (int)b.bits(2);
        if (b.err) return false;
        if (type == 0) {
            b.buf = 0; b.cnt = 0;   // byte align
            if (b.pos + 4 > n) return false;
            u32 len = in[b.pos] | (in[b.pos + 1] << 8); b.pos += 4;
            if (b.pos + len > n) return false;
            i64 o = out.n; out.resize(o + len); memcpy(out.d + o, in + b.pos, len); b.pos += len;
            continue;
        }
        Huff lit, dist;
        if (type == 1) {
            u8 l[288]; int i = 0; for (; i < 144; i++) l[i] = 8; for (; i < 256; i++) l[i] = 9; for (; i < 280; i++) l[i] = 7; for (; i < 288; i++) l[i] = 8;
            huffBuild(lit, l, 288); u8 d[30]; for (i = 0; i < 30; i++) d[i] = 5; huffBuild(dist, d, 30);
        } else if (type == 2) {
            int nlen = (int)b.bits(5) + 257, ndist = (int)b.bits(5) + 1, ncode = (int)b.bits(4) + 4;
            u8 l[320]; for (int i = 0; i < 19; i++) l[i] = 0; for (int i = 0; i < ncode; i++) l[ORD[i]] = (u8)b.bits(3);
            Huff lc; huffBuild(lc, l, 19);
            u8 L[320]; int idx = 0;
            while (idx < nlen + ndist) {
                int s = huffDecode(b, lc); if (s < 0) return false;
                if (s < 16) L[idx++] = (u8)s;
                else {
                    int rep = 0; u8 v = 0;
                    if (s == 16) { if (!idx) return false; v = L[idx - 1]; rep = 3 + (int)b.bits(2); }
                    else if (s == 17) rep = 3 + (int)b.bits(3); else rep = 11 + (int)b.bits(7);
                    if (idx + rep > nlen + ndist) return false;
                    while (rep--) L[idx++] = v;
                }
            }
            huffBuild(lit, L, nlen); huffBuild(dist, L + nlen, ndist);
        } else return false;
        for (;;) {
            int s = huffDecode(b, lit); if (s < 0) return false;
            if (s < 256) { out.push((u8)s); continue; }
            if (s == 256) break;
            s -= 257; if (s >= 29) return false;
            int len = LEN_BASE[s] + (int)b.bits(LEN_EXTRA[s]);
            int ds = huffDecode(b, dist); if (ds < 0 || ds >= 30) return false;
            i64 d = DIST_BASE[ds] + (i64)b.bits(DIST_EXTRA[ds]);
            if (d > out.n) return false;
            i64 o = out.n; out.resize(o + len); u8* q = out.d + o;
            for (int k = 0; k < len; k++) q[k] = q[k - d];
        }
    } while (!last && !b.err);
    if (used) *used = b.pos;
    return !b.err;
}
static bool zlibInflate(const u8* in, i64 n, Vec<u8>& out) { if (n < 6) return false; return inflateRaw(in + 2, n - 6, out); }

// ---------------------------------------------------------------- ZIP / npz
struct ZipItem { Str name; Vec<u8> data; };
static u32 rd16(const u8* p) { return p[0] | (p[1] << 8); }
static u32 rd32(const u8* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((u32)p[3] << 24); }
static bool readZip(const char* fileName, Vec<ZipItem>& items) {
    Vec<char> buf; if (!readWholeFile(fileName, buf)) return false;
    const u8* d = (const u8*)buf.d; i64 n = buf.n;
    // find the end of central directory record
    i64 e = n - 22; while (e >= 0 && rd32(d + e) != 0x06054b50) e--;
    if (e < 0) return false;
    i64 cnt = rd16(d + e + 10); i64 cd = rd32(d + e + 16);
    for (i64 k = 0; k < cnt; k++) {
        if (cd + 46 > n || rd32(d + cd) != 0x02014b50) return false;
        u32 method = rd16(d + cd + 10); i64 csize = rd32(d + cd + 20), usize_ = rd32(d + cd + 24);
        i64 nl = rd16(d + cd + 28), xl = rd16(d + cd + 30), cl = rd16(d + cd + 32); i64 lho = rd32(d + cd + 42);
        Str name((const char*)d + cd + 46, nl);
        // zip64 extra field (numpy writes it for large arrays)
        if (csize == 0xffffffff || usize_ == 0xffffffff || lho == 0xffffffff) {
            const u8* x = d + cd + 46 + nl; i64 xp = 0;
            while (xp + 4 <= xl) {
                u32 id = rd16(x + xp), sz = rd16(x + xp + 2); const u8* v = x + xp + 4; int o = 0;
                if (id == 1) {
                    if (usize_ == 0xffffffff) { usize_ = (i64)rd32(v + o) | ((i64)rd32(v + o + 4) << 32); o += 8; }
                    if (csize == 0xffffffff) { csize = (i64)rd32(v + o) | ((i64)rd32(v + o + 4) << 32); o += 8; }
                    if (lho == 0xffffffff) { lho = (i64)rd32(v + o) | ((i64)rd32(v + o + 4) << 32); o += 8; }
                }
                xp += 4 + sz;
            }
        }
        cd += 46 + nl + xl + cl;
        if (lho + 30 > n || rd32(d + lho) != 0x04034b50) return false;
        i64 dataOff = lho + 30 + rd16(d + lho + 26) + rd16(d + lho + 28);
        if (dataOff + csize > n) return false;
        ZipItem it; it.name = name;
        if (method == 0) { it.data.resize(csize); memcpy(it.data.d, d + dataOff, (usize)csize); }
        else if (method == 8) { if (!inflateRaw(d + dataOff, csize, it.data)) return false; }
        else return false;
        items.push(it);
    }
    return true;
}
// parsed .npy array (converted to doubles), shape up to 4 dims
struct NpyArr { Str str; Str descr; bool fortran = false; VI shape; VD v; i64 size() const { i64 s = 1; for (i64 i = 0; i < shape.n; i++) s *= shape[i]; return s; } };
static bool parseNpy(const Vec<u8>& b, NpyArr& a) {
    if (b.n < 10 || b[0] != 0x93 || memcmp(b.d + 1, "NUMPY", 5)) return false;
    int major = b[6]; i64 hl, ho;
    if (major == 1) { hl = rd16(b.d + 8); ho = 10; } else { hl = rd32(b.d + 8); ho = 12; }
    Str h((const char*)b.d + ho, hl);
    auto findVal = [&](const char* key) -> i64 { Str k = Str("'") + key + "'"; for (i64 i = 0; i + k.len() <= h.len(); i++) if (memcmp(h.c() + i, k.c(), (usize)k.len()) == 0) return i + k.len(); return -1; };
    i64 p = findVal("descr"); if (p < 0) return false;
    while (p < h.len() && h[p] != '\'') p++; i64 q = p + 1; while (q < h.len() && h[q] != '\'') q++; a.descr = h.sub(p + 1, q);
    p = findVal("fortran_order"); if (p >= 0) { while (p < h.len() && (h[p] == ':' || h[p] == ' ')) p++; a.fortran = h[p] == 'T'; }
    p = findVal("shape"); if (p < 0) return false; while (p < h.len() && h[p] != '(') p++; p++;
    while (p < h.len() && h[p] != ')') { if (h[p] >= '0' && h[p] <= '9') { char* e; i64 v = strtoll(h.c() + p, &e, 10); a.shape.push(v); p = e - h.c(); } else p++; }
    const u8* d = b.d + ho + hl; i64 n = a.size(); i64 avail = b.n - (ho + hl);
    Str t = a.descr; char kind = t.len() > 1 ? t[1] : '?'; int sz = t.len() > 2 ? (int)strtol(t.c() + 2, nullptr, 10) : 1;
    if (t.len() && t[0] == '>') return false;   // big-endian not supported
    if (kind == 'U') {   // numpy unicode string(s): UTF-32LE, take the first element
        for (int i = 0; i < sz && (i + 1) * 4 <= avail; i++) {
            u32 cp = rd32(d + i * 4); if (!cp) break;
            if (cp < 0x80) a.str += (char)cp;
            else if (cp < 0x800) { a.str += (char)(0xC0 | (cp >> 6)); a.str += (char)(0x80 | (cp & 63)); }
            else if (cp < 0x10000) { a.str += (char)(0xE0 | (cp >> 12)); a.str += (char)(0x80 | ((cp >> 6) & 63)); a.str += (char)(0x80 | (cp & 63)); }
            else { a.str += (char)(0xF0 | (cp >> 18)); a.str += (char)(0x80 | ((cp >> 12) & 63)); a.str += (char)(0x80 | ((cp >> 6) & 63)); a.str += (char)(0x80 | (cp & 63)); }
        }
        return true;
    }
    if (avail < n * sz) return false;
    a.v.resize(n);
    for (i64 i = 0; i < n; i++) {
        const u8* x = d + i * sz; double v = 0;
        if (kind == 'f' && sz == 8) { memcpy(&v, x, 8); }
        else if (kind == 'f' && sz == 4) { float f; memcpy(&f, x, 4); v = f; }
        else if (kind == 'i' && sz == 8) { i64 w; memcpy(&w, x, 8); v = (double)w; }
        else if (kind == 'i' && sz == 4) { i32 w; memcpy(&w, x, 4); v = w; }
        else if (kind == 'i' && sz == 2) { short w; memcpy(&w, x, 2); v = w; }
        else if ((kind == 'i' || kind == 'b') && sz == 1) { v = (double)(signed char)x[0]; }
        else if ((kind == 'u' || kind == 'b') && sz == 1) { v = x[0]; }
        else if (kind == 'u' && sz == 2) { v = rd16(x); }
        else if (kind == 'u' && sz == 4) { v = rd32(x); }
        else if (kind == 'u' && sz == 8) { u64 w; memcpy(&w, x, 8); v = (double)w; }
        else if (kind == '?') { v = x[0] ? 1 : 0; }
        else return false;
        a.v[i] = v;
    }
    if (a.fortran && a.shape.n == 2) {   // convert to C order
        i64 r = a.shape[0], c = a.shape[1]; VD w(n);
        for (i64 i = 0; i < r; i++) for (i64 j = 0; j < c; j++) w[i * c + j] = a.v[j * r + i];
        a.v = w; a.fortran = false;
    }
    return true;
}
static bool npzGet(Vec<ZipItem>& items, const char* name, NpyArr& a) {
    Str want = Str(name) + ".npy";
    for (i64 i = 0; i < items.n; i++) if (items[i].name == want || items[i].name == Str(name)) return parseNpy(items[i].data, a);
    return false;
}
