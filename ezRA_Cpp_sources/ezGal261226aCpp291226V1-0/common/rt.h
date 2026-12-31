// rt.h - tiny portable runtime for ezCon260906aCpp011226V1.3 (no C++ standard library needed).
// Linux: uses the normal C library.  Windows: uses only ucrtbase.dll + kernel32.dll,
// which are part of every Windows 10 / 11 installation, so nothing has to be installed.
// Author: Andrew Thornett 2026.  Port of ezCon (ezRA, https://github.com/tedcline/ezRA, GPL-3.0).
#pragma once

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef long long i64;
typedef int i32;
typedef decltype(sizeof(0)) usize;

#ifdef _WIN32
// ------------------------------------------------------------------ Windows declarations
typedef struct _iobuf FILE;
struct tm { int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst; };
extern "C" {
void* malloc(usize); void free(void*); void* realloc(void*, usize); void* calloc(usize, usize);
void* memcpy(void*, const void*, usize); void* memset(void*, int, usize); void* memmove(void*, const void*, usize);
int memcmp(const void*, const void*, usize); usize strlen(const char*); int strcmp(const char*, const char*);
double strtod(const char*, char**); long strtol(const char*, char**, int); long long strtoll(const char*, char**, int);
double sin(double); double cos(double); double tan(double); double atan2(double, double); double atan(double);
double asin(double); double acos(double); double sqrt(double); double pow(double, double); double log10(double);
double log(double); double exp(double); double floor(double); double ceil(double); double fmod(double, double);
double fabs(double); double round(double);
FILE* __acrt_iob_func(unsigned); FILE* _wfopen(const wchar_t*, const wchar_t*);
usize fread(void*, usize, usize, FILE*); usize fwrite(const void*, usize, usize, FILE*);
int fclose(FILE*); int fflush(FILE*); int fgetc(FILE*);
void exit(int);
int __stdio_common_vsprintf(u64, char*, usize, const char*, void*, __builtin_va_list);
i64 _time64(i64*); int _localtime64_s(tm*, const i64*); int _gmtime64_s(tm*, const i64*);
void qsort(void*, usize, usize, int (*)(const void*, const void*));
int _fltused = 0;
struct WIN32_FIND_DATAW { u32 attr; u32 t[6]; u32 sizeHigh, sizeLow, r0, r1; wchar_t name[260]; wchar_t alt[14]; };
__declspec(dllimport) int SetConsoleOutputCP(u32);
__declspec(dllimport) wchar_t* GetCommandLineW();
__declspec(dllimport) int WideCharToMultiByte(u32, u32, const wchar_t*, int, char*, int, const char*, int*);
__declspec(dllimport) int MultiByteToWideChar(u32, u32, const char*, int, wchar_t*, int);
__declspec(dllimport) void* FindFirstFileW(const wchar_t*, WIN32_FIND_DATAW*);
__declspec(dllimport) int FindNextFileW(void*, WIN32_FIND_DATAW*);
__declspec(dllimport) int FindClose(void*);
__declspec(dllimport) u32 GetFileAttributesW(const wchar_t*);
__declspec(dllimport) int CreateDirectoryW(const wchar_t*, void*);
__declspec(dllimport) int DeleteFileW(const wchar_t*);
__declspec(dllimport) u32 GetModuleFileNameW(void*, wchar_t*, u32);
__declspec(dllimport) void* CreateThread(void*, usize, u32 (*)(void*), void*, u32, u32*);
__declspec(dllimport) u32 WaitForSingleObject(void*, u32);
__declspec(dllimport) int CloseHandle(void*);
__declspec(dllimport) u32 GetActiveProcessorCount(u16);
__declspec(dllimport) int QueryPerformanceCounter(i64*);
__declspec(dllimport) int QueryPerformanceFrequency(i64*);
}
inline void* operator new(usize, void* p) noexcept { return p; }
inline void* operator new(usize n) { return malloc(n ? n : 1); }
inline void* operator new[](usize n) { return malloc(n ? n : 1); }
inline void operator delete(void* p) noexcept { free(p); }
inline void operator delete[](void* p) noexcept { free(p); }
inline void operator delete(void* p, usize) noexcept { free(p); }
inline void operator delete[](void* p, usize) noexcept { free(p); }
// Windows: memory/string helpers that are normally in vcruntime140.dll (not always installed), so they are built in here.
extern "C" {
void* memcpy(void* d, const void* s, usize n) { void* r = d; __asm__ volatile("rep movsb" : "+D"(d), "+S"(s), "+c"(n) : : "memory"); return r; }
void* memset(void* d, int c, usize n) { void* r = d; __asm__ volatile("rep stosb" : "+D"(d), "+c"(n) : "a"(c) : "memory"); return r; }
void* memmove(void* d, const void* s, usize n) {
    u8* a = (u8*)d; const u8* b = (const u8*)s;
    if (a == b || n == 0) return d;
    if (a < b || a >= b + n) return memcpy(d, s, n);
    for (usize i = n; i-- > 0;) a[i] = b[i];
    return d;
}
int memcmp(const void* x, const void* y, usize n) { const u8* a = (const u8*)x; const u8* b = (const u8*)y; for (usize i = 0; i < n; i++) if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1; return 0; }
usize strlen(const char* s) { usize n = 0; while (s[n]) n++; return n; }
int strcmp(const char* a, const char* b) { while (*a && *a == *b) { a++; b++; } return (int)(u8)*a - (int)(u8)*b; }
int atexit(void (*)(void)) { return 0; }   // static destructors are not needed at exit
// stack probe used by the compiler for stack frames larger than 4 KB (touches every new stack page in order)
__attribute__((naked)) void __chkstk() {
    __asm__ volatile(
        "push %rcx\n\t"
        "push %rax\n\t"
        "cmp $0x1000, %rax\n\t"
        "lea 24(%rsp), %rcx\n\t"
        "jb 2f\n\t"
        "1:\n\t"
        "sub $0x1000, %rcx\n\t"
        "orq $0, (%rcx)\n\t"
        "sub $0x1000, %rax\n\t"
        "cmp $0x1000, %rax\n\t"
        "ja 1b\n\t"
        "2:\n\t"
        "sub %rax, %rcx\n\t"
        "orq $0, (%rcx)\n\t"
        "pop %rax\n\t"
        "pop %rcx\n\t"
        "ret\n\t");
}
}
#define RT_STDOUT (__acrt_iob_func(1))
static inline int rt_vsnprintf(char* b, usize n, const char* f, __builtin_va_list a) {
    return __stdio_common_vsprintf(2 /*standard snprintf behaviour*/, b, n, f, 0, a);
}
#else
// ------------------------------------------------------------------ Linux / POSIX
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pthread.h>
#include <new>
#define RT_STDOUT stdout
static inline int rt_vsnprintf(char* b, usize n, const char* f, __builtin_va_list a) { return vsnprintf(b, n, f, a); }
#endif

#define RT_NAN (__builtin_nan(""))
static inline bool isNan(double x) { return x != x; }
template <class T> static inline T rmin(T a, T b) { return a < b ? a : b; }
template <class T> static inline T rmax(T a, T b) { return a > b ? a : b; }
template <class T> static inline void rswap(T& a, T& b) { T t = a; a = b; b = t; }
template <class T> struct RemRef { typedef T type; };
template <class T> struct RemRef<T&> { typedef T type; };
template <class T> static inline typename RemRef<T>::type&& rmove(T&& t) { return (typename RemRef<T>::type&&)t; }

// ------------------------------------------------------------------ Vec
template <class T> struct Vec {
    T* d = nullptr; i64 n = 0, cap = 0;
    Vec() {}
    explicit Vec(i64 count) { resize(count); }
    Vec(i64 count, const T& v) { resize(count, v); }
    Vec(const Vec& o) { reserve(o.n); for (i64 i = 0; i < o.n; i++) new (&d[i]) T(o.d[i]); n = o.n; }
    Vec(Vec&& o) noexcept { d = o.d; n = o.n; cap = o.cap; o.d = nullptr; o.n = o.cap = 0; }
    Vec& operator=(const Vec& o) { if (this != &o) { clear(); reserve(o.n); for (i64 i = 0; i < o.n; i++) new (&d[i]) T(o.d[i]); n = o.n; } return *this; }
    Vec& operator=(Vec&& o) noexcept { if (this != &o) { clear(); free(d); d = o.d; n = o.n; cap = o.cap; o.d = nullptr; o.n = o.cap = 0; } return *this; }
    ~Vec() { clear(); free(d); }
    void clear() { for (i64 i = 0; i < n; i++) d[i].~T(); n = 0; }
    void release() { clear(); free(d); d = nullptr; cap = 0; }
    void reserve(i64 c) {
        if (c <= cap) return;
        T* nd = (T*)malloc((usize)c * sizeof(T));
        for (i64 i = 0; i < n; i++) { new (&nd[i]) T(rmove(d[i])); d[i].~T(); }
        free(d); d = nd; cap = c;
    }
    void grow(i64 c) { if (c > cap) reserve(c < cap * 2 ? cap * 2 : c); }   // geometric growth: appends stay linear
    void resize(i64 c) { grow(c); for (i64 i = n; i < c; i++) new (&d[i]) T(); for (i64 i = c; i < n; i++) d[i].~T(); n = c; }
    void resize(i64 c, const T& v) { grow(c); for (i64 i = n; i < c; i++) new (&d[i]) T(v); for (i64 i = c; i < n; i++) d[i].~T(); n = c; }
    void push(const T& v) { if (n == cap) reserve(cap ? cap * 2 : 8); new (&d[n++]) T(v); }
    void push(T&& v) { if (n == cap) reserve(cap ? cap * 2 : 8); new (&d[n++]) T(rmove(v)); }
    T& operator[](i64 i) { return d[i]; }
    const T& operator[](i64 i) const { return d[i]; }
    T& back() { return d[n - 1]; }
    const T& back() const { return d[n - 1]; }
    i64 size() const { return n; }
    bool empty() const { return n == 0; }
    void fill(const T& v) { for (i64 i = 0; i < n; i++) d[i] = v; }
    void erase(i64 i) { for (i64 j = i; j + 1 < n; j++) d[j] = rmove(d[j + 1]); d[n - 1].~T(); n--; }
    void insert0(const T& v) { push(v); for (i64 j = n - 1; j > 0; j--) d[j] = rmove(d[j - 1]); d[0] = v; }
    bool contains(const T& v) const { for (i64 i = 0; i < n; i++) if (d[i] == v) return true; return false; }
};
typedef Vec<double> VD;
typedef Vec<i64> VI;

// ------------------------------------------------------------------ Str
struct Str {
    Vec<char> v;
    Str() { v.push(0); }
    Str(const char* s) { i64 l = (i64)strlen(s); v.resize(l + 1); memcpy(v.d, s, (usize)l + 1); }
    Str(const char* s, i64 l) { v.resize(l + 1); memcpy(v.d, s, (usize)l); v.d[l] = 0; }
    const char* c() const { return v.d ? v.d : ""; }
    i64 len() const { return v.n > 0 ? v.n - 1 : 0; }
    char operator[](i64 i) const { return v.d[i]; }
    Str& operator+=(const char* s) { i64 l = (i64)strlen(s); i64 o = len(); v.resize(o + l + 1); memcpy(v.d + o, s, (usize)l + 1); return *this; }
    Str& operator+=(const Str& s) { return (*this) += s.c(); }
    Str& operator+=(char ch) { v.d[v.n - 1] = ch; v.push(0); return *this; }
    Str operator+(const char* s) const { Str r = *this; r += s; return r; }
    Str operator+(const Str& s) const { Str r = *this; r += s; return r; }
    bool operator==(const char* s) const { return strcmp(c(), s) == 0; }
    bool operator==(const Str& s) const { return strcmp(c(), s.c()) == 0; }
    bool operator!=(const char* s) const { return !(*this == s); }
    Str sub(i64 a, i64 b) const { i64 L = len(); if (a < 0) a += L; if (b < 0) b += L; if (a < 0) a = 0; if (b > L) b = L; if (b < a) b = a; return Str(c() + a, b - a); }
    Str lower() const { Str r = *this; for (i64 i = 0; i < r.len(); i++) { char ch = r.v.d[i]; if (ch >= 'A' && ch <= 'Z') r.v.d[i] = ch + 32; } return r; }
    bool startsWith(const char* p) const { i64 l = (i64)strlen(p); return l <= len() && memcmp(c(), p, (usize)l) == 0; }
    bool endsWith(const char* p) const { i64 l = (i64)strlen(p); return l <= len() && memcmp(c() + len() - l, p, (usize)l) == 0; }
    bool contains(const char* p) const { i64 l = (i64)strlen(p); for (i64 i = 0; i + l <= len(); i++) if (memcmp(c() + i, p, (usize)l) == 0) return true; return false; }
};
static inline Str operator+(const char* a, const Str& b) { Str r(a); r += b; return r; }

static Str fmt(const char* f, ...) {
    char buf[512];
    __builtin_va_list a; __builtin_va_start(a, f);
    int n = rt_vsnprintf(buf, sizeof buf, f, a);
    __builtin_va_end(a);
    if (n < (int)sizeof buf) return Str(buf, n < 0 ? 0 : n);
    char* big = (char*)malloc((usize)n + 1);
    __builtin_va_start(a, f); rt_vsnprintf(big, (usize)n + 1, f, a); __builtin_va_end(a);
    Str r(big, n); free(big); return r;
}

// split on whitespace (Python str.split())
static Vec<Str> splitWs(const char* s) {
    Vec<Str> r; const char* p = s;
    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' || *p == '\f' || *p == '\v') p++;
        if (!*p) break;
        const char* q = p;
        while (*q && !(*q == ' ' || *q == '\t' || *q == '\r' || *q == '\n' || *q == '\f' || *q == '\v')) q++;
        r.push(Str(p, q - p)); p = q;
    }
    return r;
}

// ------------------------------------------------------------------ Python-style number formatting
// Python repr(float): shortest digits that round-trip.
static Str pyFloat(double x) {
    if (isNan(x)) return Str("nan");
    if (x == __builtin_inf()) return Str("inf");
    if (x == -__builtin_inf()) return Str("-inf");
    if (x == 0) return Str(__builtin_signbit(x) ? "-0.0" : "0.0");
    char buf[64]; int p;
    for (p = 1; p <= 17; p++) { Str t = fmt("%.*e", p - 1, x); if (strtod(t.c(), nullptr) == x) { memcpy(buf, t.c(), (usize)t.len() + 1); break; } }
    // buf like "-1.2345e-05"
    bool neg = buf[0] == '-'; const char* q = buf + (neg ? 1 : 0);
    char dig[32]; int nd = 0; const char* e = q;
    while (*e && *e != 'e') { if (*e != '.') dig[nd++] = *e; e++; }
    int ex = (int)strtol(e + 1, nullptr, 10);
    while (nd > 1 && dig[nd - 1] == '0') nd--;
    Str r; if (neg) r += '-';
    if (ex >= -4 && ex < 16) {
        if (ex < 0) { r += "0."; for (int i = 0; i < -ex - 1; i++) r += '0'; for (int i = 0; i < nd; i++) r += dig[i]; }
        else {
            for (int i = 0; i <= ex; i++) r += (i < nd ? dig[i] : '0');
            r += '.';
            if (nd > ex + 1) { for (int i = ex + 1; i < nd; i++) r += dig[i]; } else r += '0';
        }
    } else {
        r += dig[0];
        if (nd > 1) { r += '.'; for (int i = 1; i < nd; i++) r += dig[i]; }
        r += fmt("e%c%02d", ex < 0 ? '-' : '+', ex < 0 ? -ex : ex);
    }
    return r;
}
// Python f'{n:,}'
static Str commas(i64 v) {
    char b[32]; Str s = fmt("%lld", v < 0 ? -v : v); int L = (int)s.len(), j = 0;
    for (int i = 0; i < L; i++) { b[j++] = s[i]; int rem = L - 1 - i; if (rem > 0 && rem % 3 == 0) b[j++] = ','; }
    b[j] = 0; Str r; if (v < 0) r += '-'; r += b; return r;
}
// Python str() of a list of numbers
static Str pyListI(const VI& v) { Str r("["); for (i64 i = 0; i < v.n; i++) { if (i) r += ", "; r += fmt("%lld", v[i]); } r += "]"; return r; }
static Str pyListF(const VD& v) { Str r("["); for (i64 i = 0; i < v.n; i++) { if (i) r += ", "; r += pyFloat(v[i]); } r += "]"; return r; }

// ------------------------------------------------------------------ console output
static void out(const Str& s) { fwrite(s.c(), 1, (usize)s.len(), RT_STDOUT); }
static void outln(const Str& s) { out(s); fwrite("\n", 1, 1, RT_STDOUT); fflush(RT_STDOUT); }   // flushed so the GUI log shows progress
static void outln() { fwrite("\n", 1, 1, RT_STDOUT); }
static void outFlush() { fflush(RT_STDOUT); }
static void prt(const char* f, ...) {
    char buf[2048]; __builtin_va_list a; __builtin_va_start(a, f);
    int n = rt_vsnprintf(buf, sizeof buf, f, a); __builtin_va_end(a);
    if (n > (int)sizeof buf - 1) n = sizeof buf - 1;
    if (n > 0) fwrite(buf, 1, (usize)n, RT_STDOUT);
    fflush(RT_STDOUT);
}

// ------------------------------------------------------------------ files
#ifdef _WIN32
static Vec<wchar_t> wide(const char* s) {
    int n = MultiByteToWideChar(65001, 0, s, -1, nullptr, 0);
    Vec<wchar_t> w(n > 0 ? n : 1); w[0] = 0; if (n > 0) MultiByteToWideChar(65001, 0, s, -1, w.d, n); return w;
}
static Str narrow(const wchar_t* w) {
    int n = WideCharToMultiByte(65001, 0, w, -1, nullptr, 0, nullptr, nullptr);
    Vec<char> b(n > 0 ? n : 1); b[0] = 0; if (n > 0) WideCharToMultiByte(65001, 0, w, -1, b.d, n, nullptr, nullptr); return Str(b.d);
}
static FILE* fopenU(const char* name, const char* mode) { Vec<wchar_t> n = wide(name), m = wide(mode); return _wfopen(n.d, m.d); }
static const char PATHSEP = '\\';
#else
static FILE* fopenU(const char* name, const char* mode) { return fopen(name, mode); }
static const char PATHSEP = '/';
#endif

static bool readWholeFile(const char* name, Vec<char>& buf) {
    FILE* f = fopenU(name, "rb"); if (!f) return false;
    buf.clear(); buf.reserve(1 << 20);
    char tmp[1 << 16]; usize r;
    while ((r = fread(tmp, 1, sizeof tmp, f)) > 0) { i64 o = buf.n; buf.resize(o + (i64)r); memcpy(buf.d + o, tmp, r); }
    fclose(f); buf.push(0); buf.n--;  // keep a terminating 0 after the data
    return true;
}
struct OutFile {
    FILE* f = nullptr; Vec<char> b;
    bool open(const char* name) { f = fopenU(name, "wb"); b.reserve(1 << 16); return f != nullptr; }
    void w(const char* s, i64 l) { i64 o = b.n; b.resize(o + l); memcpy(b.d + o, s, (usize)l); if (b.n > (1 << 20)) flush(); }
    void w(const Str& s) { w(s.c(), s.len()); }
    void w(const char* s) { w(s, (i64)strlen(s)); }
    void flush() { if (f && b.n) fwrite(b.d, 1, (usize)b.n, f); b.clear(); }
    void close() { flush(); if (f) fclose(f); f = nullptr; }
};
static bool writeBytes(const char* name, const u8* d, i64 n) {
    FILE* f = fopenU(name, "wb"); if (!f) return false;
    fwrite(d, 1, (usize)n, f); fclose(f); return true;
}

static bool isDir(const char* p) {
#ifdef _WIN32
    Vec<wchar_t> w = wide(p); u32 a = GetFileAttributesW(w.d); return a != 0xFFFFFFFFu && (a & 0x10);
#else
    struct stat st; return stat(p, &st) == 0 && S_ISDIR(st.st_mode);
#endif
}
static bool fileExists(const char* p) {
#ifdef _WIN32
    Vec<wchar_t> w = wide(p); return GetFileAttributesW(w.d) != 0xFFFFFFFFu;
#else
    struct stat st; return stat(p, &st) == 0;
#endif
}
static void removeFile(const char* p) {
#ifdef _WIN32
    Vec<wchar_t> w = wide(p); DeleteFileW(w.d);
#else
    unlink(p);
#endif
}
static void makeDir(const char* p) {
#ifdef _WIN32
    Vec<wchar_t> w = wide(p); CreateDirectoryW(w.d, nullptr);
#else
    mkdir(p, 0777);
#endif
}
static int cmpStr(const void* a, const void* b) { return strcmp(((const Str*)a)->c(), ((const Str*)b)->c()); }
// sorted names in a directory (like sorted(os.listdir()))
static bool listDir(const char* dir, Vec<Str>& names) {
    names.clear();
#ifdef _WIN32
    Str pat = Str(dir) + "\\*"; Vec<wchar_t> w = wide(pat.c());
    WIN32_FIND_DATAW fd; void* h = FindFirstFileW(w.d, &fd);
    if (h == (void*)(i64)-1) return false;
    do { Str n = narrow(fd.name); if (!(n == ".") && !(n == "..")) names.push(n); } while (FindNextFileW(h, &fd));
    FindClose(h);
#else
    DIR* d = opendir(dir); if (!d) return false;
    struct dirent* e;
    while ((e = readdir(d))) { if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) names.push(Str(e->d_name)); }
    closedir(d);
#endif
    if (names.n > 1) qsort(names.d, (usize)names.n, sizeof(Str), cmpStr);  // byte order, like Python sorted()
    return true;
}
static Str exeDir() {
#ifdef _WIN32
    wchar_t b[2048]; u32 n = GetModuleFileNameW(nullptr, b, 2048); b[n < 2048 ? n : 2047] = 0;
    Str s = narrow(b);
#else
    char b[4096]; i64 n = readlink("/proc/self/exe", b, sizeof b - 1); if (n < 0) n = 0; b[n] = 0; Str s(b);
#endif
    i64 k = s.len() - 1; while (k >= 0 && s[k] != '/' && s[k] != '\\') k--;
    return k >= 0 ? s.sub(0, k) : Str(".");
}
// base name of a path (both separators accepted)
static Str baseName(const Str& p) { i64 k = p.len() - 1; while (k >= 0 && p[k] != '/' && p[k] != '\\') k--; return p.sub(k + 1, p.len()); }

// ------------------------------------------------------------------ time
static double wallSeconds() {
#ifdef _WIN32
    i64 c, f; QueryPerformanceCounter(&c); QueryPerformanceFrequency(&f); return (double)c / (double)f;
#else
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + t.tv_nsec * 1e-9;
#endif
}
static void nowTm(tm& t, bool local) {
#ifdef _WIN32
    i64 s = _time64(nullptr); if (local) _localtime64_s(&t, &s); else _gmtime64_s(&t, &s);
#else
    time_t s = time(nullptr); if (local) localtime_r(&s, &t); else gmtime_r(&s, &t);
#endif
}
static Str ctimeStr() {  // like time.ctime(): 'Sun Nov 29 09:30:00 2026'
    tm t; nowTm(t, true);
    static const char* D[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static const char* M[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    return fmt("%s %s %2d %02d:%02d:%02d %d", D[t.tm_wday], M[t.tm_mon], t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec, t.tm_year + 1900);
}
static Str utcNowIso() { tm t; nowTm(t, false); return fmt("%04d-%02d-%02dT%02d:%02d:%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec); }

// ------------------------------------------------------------------ threads (used for parallel PNG writing)
struct Thread {
#ifdef _WIN32
    void* h = nullptr;
#else
    pthread_t h; bool started = false;
#endif
};
typedef void (*ThreadFn)(void*);
struct ThreadStart { ThreadFn fn; void* arg; };
#ifdef _WIN32
static u32 threadTramp(void* p) { ThreadStart s = *(ThreadStart*)p; free(p); s.fn(s.arg); return 0; }
#else
static void* threadTramp(void* p) { ThreadStart s = *(ThreadStart*)p; free(p); s.fn(s.arg); return nullptr; }
#endif
static bool threadStart(Thread& t, ThreadFn fn, void* arg) {
    ThreadStart* s = (ThreadStart*)malloc(sizeof(ThreadStart)); s->fn = fn; s->arg = arg;
#ifdef _WIN32
    t.h = CreateThread(nullptr, 1 << 24, threadTramp, s, 0, nullptr); return t.h != nullptr;
#else
    pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, 1 << 24);
    t.started = pthread_create(&t.h, &a, threadTramp, s) == 0; pthread_attr_destroy(&a); return t.started;
#endif
}
static void threadJoin(Thread& t) {
#ifdef _WIN32
    if (t.h) { WaitForSingleObject(t.h, 0xFFFFFFFFu); CloseHandle(t.h); t.h = nullptr; }
#else
    if (t.started) { pthread_join(t.h, nullptr); t.started = false; }
#endif
}
static int cpuCount() {
#ifdef _WIN32
    int n = (int)GetActiveProcessorCount(0xFFFF);
#else
    int n = (int)sysconf(_SC_NPROCESSORS_ONLN);
#endif
    return n < 1 ? 1 : (n > 32 ? 32 : n);
}

// ------------------------------------------------------------------ sorting helpers
// stable argsort ascending (numpy argsort default quicksort is not stable, but ties are rare in real data)
template <class T> static void mergeSortIdx(i64* idx, i64* tmp, i64 n, const T* key) {
    if (n < 2) return;
    if (n < 24) { for (i64 i = 1; i < n; i++) { i64 v = idx[i]; i64 j = i - 1; while (j >= 0 && key[idx[j]] > key[v]) { idx[j + 1] = idx[j]; j--; } idx[j + 1] = v; } return; }
    i64 h = n / 2; mergeSortIdx(idx, tmp, h, key); mergeSortIdx(idx + h, tmp, n - h, key);
    i64 i = 0, j = h, k = 0;
    while (i < h && j < n) tmp[k++] = (key[idx[j]] < key[idx[i]]) ? idx[j++] : idx[i++];
    while (i < h) tmp[k++] = idx[i++]; while (j < n) tmp[k++] = idx[j++];
    memcpy(idx, tmp, (usize)n * sizeof(i64));
}
static VI argsort(const VD& v) {
    VI idx(v.n), tmp(v.n); for (i64 i = 0; i < v.n; i++) idx[i] = i;
    // NaN sort last like numpy
    VD key(v.n); for (i64 i = 0; i < v.n; i++) key[i] = isNan(v[i]) ? __builtin_inf() : v[i];
    mergeSortIdx(idx.d, tmp.d, v.n, key.d); return idx;
}
static int cmpD(const void* a, const void* b) { double x = *(const double*)a, y = *(const double*)b; return x < y ? -1 : (x > y ? 1 : 0); }
static double median(VD v) { if (!v.n) return RT_NAN; qsort(v.d, (usize)v.n, sizeof(double), cmpD); return v.n % 2 ? v[v.n / 2] : 0.5 * (v[v.n / 2 - 1] + v[v.n / 2]); }

// numpy-style pairwise summation, so means match numpy to the last bit in most cases
static double pairSum(const double* a, i64 n, i64 stride) {
    if (n < 8) { double s = 0; for (i64 i = 0; i < n; i++) s += a[i * stride]; return s; }
    if (n <= 128) {
        double r[8]; for (int j = 0; j < 8; j++) r[j] = a[j * stride];
        i64 i; for (i = 8; i < n - (n % 8); i += 8) for (int j = 0; j < 8; j++) r[j] += a[(i + j) * stride];
        double s = ((r[0] + r[1]) + (r[2] + r[3])) + ((r[4] + r[5]) + (r[6] + r[7]));
        for (; i < n; i++) s += a[i * stride];
        return s;
    }
    i64 n2 = n / 2; n2 -= n2 % 8;
    return pairSum(a, n2, stride) + pairSum(a + n2 * stride, n - n2, stride);
}
static double vmean(const VD& v) { return v.n ? pairSum(v.d, v.n, 1) / (double)v.n : RT_NAN; }
static double vmax(const VD& v) { double m = -__builtin_inf(); for (i64 i = 0; i < v.n; i++) { if (isNan(v[i])) return RT_NAN; if (v[i] > m) m = v[i]; } return m; }
static double vmin(const VD& v) { double m = __builtin_inf(); for (i64 i = 0; i < v.n; i++) { if (isNan(v[i])) return RT_NAN; if (v[i] < m) m = v[i]; } return m; }
static i64 argmaxV(const VD& v) { i64 b = 0; for (i64 i = 1; i < v.n; i++) if (v[i] > v[b]) b = i; return b; }
static i64 argminV(const VD& v) { i64 b = 0; for (i64 i = 1; i < v.n; i++) if (v[i] < v[b]) b = i; return b; }
