// deflate.h - small zlib-compatible DEFLATE compressor (LZ77 + fixed Huffman), CRC32, Adler32,
// PNG writer and ZIP (.npz) writer.  No external libraries.
#pragma once
#include "rt.h"

static u32 g_crcTable[256];
static void fixedInit();
static void crcInit() { fixedInit();
    static bool done = false; if (done) return;
    for (u32 i = 0; i < 256; i++) { u32 c = i; for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1; g_crcTable[i] = c; }
    done = true;
}
static u32 crc32(const u8* d, i64 n, u32 crc = 0) {
    crc = ~crc; for (i64 i = 0; i < n; i++) crc = g_crcTable[(crc ^ d[i]) & 0xFF] ^ (crc >> 8); return ~crc;
}

struct BitOut {
    Vec<u8>& o; u64 acc = 0; int nb = 0;
    explicit BitOut(Vec<u8>& out) : o(out) {}
    inline void put(u32 bits, int n) { acc |= (u64)bits << nb; nb += n; while (nb >= 8) { o.push((u8)acc); acc >>= 8; nb -= 8; } }
    inline void putRev(u32 code, int n) { u32 r = 0; for (int i = 0; i < n; i++) { r = (r << 1) | (code & 1); code >>= 1; } put(r, n); }
    void flushByte() { if (nb > 0) { o.push((u8)acc); acc = 0; nb = 0; } }
};
static const int LEN_BASE[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
static const int LEN_EXTRA[29] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
static const int DIST_BASE[30] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
static const int DIST_EXTRA[30] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};

static u16 g_fixCode[288]; static u8 g_fixLen[288]; static u8 g_distRev[32]; static volatile int g_fixInit = 0;
static u32 bitRev(u32 code, int n) { u32 r = 0; for (int i = 0; i < n; i++) { r = (r << 1) | (code & 1); code >>= 1; } return r; }
static void fixedInit() {
    if (g_fixInit) return;
    for (int s = 0; s < 288; s++) {
        if (s < 144) { g_fixCode[s] = (u16)bitRev(0x30 + s, 8); g_fixLen[s] = 8; }
        else if (s < 256) { g_fixCode[s] = (u16)bitRev(0x190 + s - 144, 9); g_fixLen[s] = 9; }
        else if (s < 280) { g_fixCode[s] = (u16)bitRev(s - 256, 7); g_fixLen[s] = 7; }
        else { g_fixCode[s] = (u16)bitRev(0xC0 + s - 280, 8); g_fixLen[s] = 8; }
    }
    for (int d = 0; d < 32; d++) g_distRev[d] = (u8)bitRev(d, 5);
    g_fixInit = 1;
}
static inline void fixedLit(BitOut& b, int sym) { b.put(g_fixCode[sym], g_fixLen[sym]); }
// raw deflate stream (no zlib header)
static void deflateRaw(const u8* in, i64 n, Vec<u8>& out, int level = 1) {
    fixedInit(); out.reserve(out.n + n / 4 + 1024);
    BitOut b(out);
    b.put(1, 1); b.put(1, 2);  // final block, fixed Huffman
    const int HB = 15, HS = 1 << HB, WIN = 32768;
    int* head = (int*)malloc(sizeof(int) * HS); for (int i = 0; i < HS; i++) head[i] = -1;
    int* prev = (int*)malloc(sizeof(int) * WIN);
    int chain = level <= 1 ? 4 : 32;
    i64 i = 0;
    auto hash = [&](i64 p) -> u32 { return ((u32)in[p] * 0x9E3779B1u ^ (u32)in[p + 1] * 0x85EBCA77u ^ (u32)in[p + 2] * 0xC2B2AE3Du) >> (32 - HB); };
    auto insert = [&](i64 p) { if (p + 2 < n) { u32 h = hash(p); prev[p & (WIN - 1)] = head[h]; head[h] = (int)p; } };
    while (i < n) {
        int bestLen = 0, bestDist = 0;
        if (i + 2 < n) {
            u32 h = hash(i); int cand = head[h]; int c = chain;
            while (cand >= 0 && i - cand <= WIN - 1 && c-- > 0) {
                const u8* a = in + cand; const u8* q = in + i; int maxL = (int)rmin<i64>(258, n - i); int L = 0;
                while (L + 8 <= maxL) { u64 x, y; memcpy(&x, a + L, 8); memcpy(&y, q + L, 8); if (x != y) { L += __builtin_ctzll(x ^ y) >> 3; goto matched; } L += 8; }
                while (L < maxL && a[L] == q[L]) L++;
                matched:
                if (L > bestLen) { bestLen = L; bestDist = (int)(i - cand); if (L == maxL) break; }
                int nx = prev[cand & (WIN - 1)]; if (nx >= cand) break; cand = nx;
            }
        }
        if (bestLen >= 3) {
            int li = 0; while (li < 28 && LEN_BASE[li + 1] <= bestLen) li++;
            fixedLit(b, 257 + li); if (LEN_EXTRA[li]) b.put((u32)(bestLen - LEN_BASE[li]), LEN_EXTRA[li]);
            int di = 0; while (di < 29 && DIST_BASE[di + 1] <= bestDist) di++;
            b.put(g_distRev[di], 5); if (DIST_EXTRA[di]) b.put((u32)(bestDist - DIST_BASE[di]), DIST_EXTRA[di]);
            if (bestLen <= 16) for (int k = 0; k < bestLen; k++) insert(i + k);   // like zlib's fast levels, long matches are not indexed inside
            else { insert(i); for (int k = bestLen - 3; k < bestLen; k++) insert(i + k); }
            i += bestLen;
        } else { fixedLit(b, in[i]); insert(i); i++; }
    }
    fixedLit(b, 256); b.flushByte();
    free(head); free(prev);
}
static void zlibCompress(const u8* in, i64 n, Vec<u8>& out) {
    out.push(0x78); out.push(0x01);
    deflateRaw(in, n, out);
    u32 a = 1, bb = 0; i64 i = 0;
    while (i < n) { i64 e = rmin<i64>(n, i + 5552); for (; i < e; i++) { a += in[i]; bb += a; } a %= 65521; bb %= 65521; }
    u32 ad = (bb << 16) | a; out.push((u8)(ad >> 24)); out.push((u8)(ad >> 16)); out.push((u8)(ad >> 8)); out.push((u8)ad);
}

static void put32be(Vec<u8>& o, u32 v) { o.push((u8)(v >> 24)); o.push((u8)(v >> 16)); o.push((u8)(v >> 8)); o.push((u8)v); }
static void pngChunk(Vec<u8>& o, const char* type, const u8* d, i64 n) {
    put32be(o, (u32)n); i64 s = o.n; for (int k = 0; k < 4; k++) o.push((u8)type[k]);
    for (i64 i = 0; i < n; i++) o.push(d[i]);
    put32be(o, crc32(o.d + s, n + 4));
}
// RGB 8-bit image to PNG file (filter: Up/Sub chosen per row by smallest sum)
static bool writePng(const char* name, const u8* rgb, int w, int h, int dpi = 300) {
    crcInit();
    i64 rb = (i64)w * 3; Vec<u8> raw; raw.resize((rb + 1) * h);
    static const u8 zero[1] = {0}; (void)zero;
    for (int y = 0; y < h; y++) {
        const u8* cur = rgb + (i64)y * rb; const u8* up = y ? cur - rb : nullptr; u8* o = raw.d + (i64)y * (rb + 1);
        // try filter 2 (Up) and 1 (Sub), keep smaller absolute sum
        u64 sUp = 0, sSub = 0;
        if (up) for (i64 i = 0; i < rb; i++) { u8 vu = (u8)(cur[i] - up[i]); sUp += vu < 128 ? vu : 256 - vu; }
        else for (i64 i = 0; i < rb; i++) { u8 vu = cur[i]; sUp += vu < 128 ? vu : 256 - vu; }
        for (i64 i = 0; i < 3 && i < rb; i++) { u8 vs = cur[i]; sSub += vs < 128 ? vs : 256 - vs; }
        for (i64 i = 3; i < rb; i++) { u8 vs = (u8)(cur[i] - cur[i - 3]); sSub += vs < 128 ? vs : 256 - vs; }
        if (sUp <= sSub) { o[0] = 2; if (up) for (i64 i = 0; i < rb; i++) o[1 + i] = (u8)(cur[i] - up[i]); else memcpy(o + 1, cur, (usize)rb); }
        else { o[0] = 1; for (i64 i = 0; i < 3 && i < rb; i++) o[1 + i] = cur[i]; for (i64 i = 3; i < rb; i++) o[1 + i] = (u8)(cur[i] - cur[i - 3]); }
    }
    Vec<u8> z; zlibCompress(raw.d, raw.n, z); raw.release();
    Vec<u8> o; const u8 sig[8] = {137, 80, 78, 71, 13, 10, 26, 10}; for (int i = 0; i < 8; i++) o.push(sig[i]);
    u8 ih[13]; ih[0] = (u8)(w >> 24); ih[1] = (u8)(w >> 16); ih[2] = (u8)(w >> 8); ih[3] = (u8)w;
    ih[4] = (u8)(h >> 24); ih[5] = (u8)(h >> 16); ih[6] = (u8)(h >> 8); ih[7] = (u8)h; ih[8] = 8; ih[9] = 2; ih[10] = ih[11] = ih[12] = 0;
    pngChunk(o, "IHDR", ih, 13);
    u32 ppm = (u32)(dpi / 0.0254 + 0.5); u8 ph[9] = {(u8)(ppm >> 24), (u8)(ppm >> 16), (u8)(ppm >> 8), (u8)ppm, (u8)(ppm >> 24), (u8)(ppm >> 16), (u8)(ppm >> 8), (u8)ppm, 1};
    pngChunk(o, "pHYs", ph, 9);
    pngChunk(o, "IDAT", z.d, z.n);
    pngChunk(o, "IEND", nullptr, 0);
    return writeBytes(name, o.d, o.n);
}

// ------------------------------------------------------------------ .npy / .npz (numpy savez_compressed compatible)
struct NpyEntry { Str name; Vec<u8> data; };
static Vec<u8> npyBytes(const char* descr, const char* shape, const u8* body, i64 nbody) {
    Str h = fmt("{'descr': '%s', 'fortran_order': False, 'shape': %s, }", descr, shape);
    i64 total = 10 + h.len() + 1; i64 pad = (64 - total % 64) % 64;
    for (i64 i = 0; i < pad; i++) h += ' ';
    h += '\n';
    Vec<u8> o; const u8 mg[8] = {0x93, 'N', 'U', 'M', 'P', 'Y', 1, 0}; for (int i = 0; i < 8; i++) o.push(mg[i]);
    o.push((u8)(h.len() & 0xFF)); o.push((u8)(h.len() >> 8));
    for (i64 i = 0; i < h.len(); i++) o.push((u8)h[i]);
    for (i64 i = 0; i < nbody; i++) o.push(body[i]);
    return o;
}
static NpyEntry npyF8Scalar(const char* name, double v) { NpyEntry e; e.name = name; e.data = npyBytes("<f8", "()", (const u8*)&v, 8); return e; }
static NpyEntry npyI8Scalar(const char* name, i64 v) { NpyEntry e; e.name = name; e.data = npyBytes("<i8", "()", (const u8*)&v, 8); return e; }
static NpyEntry npyStr(const char* name, const Str& s) {  // numpy unicode '<U n' (UTF-32LE)
    Vec<u32> cps; const u8* p = (const u8*)s.c();
    while (*p) { u32 c = *p++; if (c >= 0xC0) { int k = c >= 0xF0 ? 3 : (c >= 0xE0 ? 2 : 1); c &= (0x3F >> k); while (k-- && *p) c = (c << 6) | (*p++ & 0x3F); } cps.push(c); }
    i64 n = cps.n ? cps.n : 1; Vec<u32> body(n, 0u); for (i64 i = 0; i < cps.n; i++) body[i] = cps[i];
    Str d = fmt("<U%lld", n); NpyEntry e; e.name = name; e.data = npyBytes(d.c(), "()", (const u8*)body.d, n * 4); return e;
}
static NpyEntry npyF8Array2(const char* name, const double* rowMajor, i64 r, i64 c) {
    Str sh = fmt("(%lld, %lld)", r, c); NpyEntry e; e.name = name; e.data = npyBytes("<f8", sh.c(), (const u8*)rowMajor, r * c * 8); return e;
}
static NpyEntry npyI8Array1(const char* name, const i64* v, i64 n) {
    Str sh = fmt("(%lld,)", n); NpyEntry e; e.name = name; e.data = npyBytes("<i8", sh.c(), (const u8*)v, n * 8); return e;
}
static NpyEntry npyI8Array2(const char* name, const i64* v, i64 r, i64 c) {
    Str sh = fmt("(%lld, %lld)", r, c); NpyEntry e; e.name = name; e.data = npyBytes("<i8", sh.c(), (const u8*)v, r * c * 8); return e;
}
static void put16le(Vec<u8>& o, u32 v) { o.push((u8)v); o.push((u8)(v >> 8)); }
static void put32le(Vec<u8>& o, u32 v) { o.push((u8)v); o.push((u8)(v >> 8)); o.push((u8)(v >> 16)); o.push((u8)(v >> 24)); }
static bool writeNpz(const char* fileName, Vec<NpyEntry>& items) {
    crcInit();
    Vec<u8> o; Vec<u8> cd; u16 dosTime = 0, dosDate = (u16)((2026 - 1980) << 9 | 1 << 5 | 1);
    for (i64 k = 0; k < items.n; k++) {
        Str fn = items[k].name + ".npy";
        u32 crc = crc32(items[k].data.d, items[k].data.n);
        Vec<u8> comp; deflateRaw(items[k].data.d, items[k].data.n, comp, 2);
        u32 off = (u32)o.n;
        put32le(o, 0x04034b50); put16le(o, 20); put16le(o, 0); put16le(o, 8); put16le(o, dosTime); put16le(o, dosDate);
        put32le(o, crc); put32le(o, (u32)comp.n); put32le(o, (u32)items[k].data.n); put16le(o, (u32)fn.len()); put16le(o, 0);
        for (i64 i = 0; i < fn.len(); i++) o.push((u8)fn[i]);
        for (i64 i = 0; i < comp.n; i++) o.push(comp[i]);
        put32le(cd, 0x02014b50); put16le(cd, 20); put16le(cd, 20); put16le(cd, 0); put16le(cd, 8); put16le(cd, dosTime); put16le(cd, dosDate);
        put32le(cd, crc); put32le(cd, (u32)comp.n); put32le(cd, (u32)items[k].data.n); put16le(cd, (u32)fn.len());
        put16le(cd, 0); put16le(cd, 0); put16le(cd, 0); put16le(cd, 0); put32le(cd, 0); put32le(cd, off);
        for (i64 i = 0; i < fn.len(); i++) cd.push((u8)fn[i]);
    }
    u32 cdOff = (u32)o.n; for (i64 i = 0; i < cd.n; i++) o.push(cd[i]);
    put32le(o, 0x06054b50); put16le(o, 0); put16le(o, 0); put16le(o, (u32)items.n); put16le(o, (u32)items.n);
    put32le(o, (u32)cd.n); put32le(o, cdOff); put16le(o, 0);
    return writeBytes(fileName, o.d, o.n);
}
