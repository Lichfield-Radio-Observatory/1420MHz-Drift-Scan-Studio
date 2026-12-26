// app.h - program entry point for Windows (no C runtime start-up code) and Linux.
// Include last; the program defines  static int appMain(Vec<Str>& args, const Str& progPath)  and APP_EXE_NAME.
#pragma once
#ifdef _WIN32
// Our own entry point replaces the C runtime start-up, so the C++ constructors of global objects
// (the option defaults in G, constant strings ...) must be run here, as the MSVC start-up code does.
typedef void (*InitFn)();
#pragma section(".CRT$XCA", read)
#pragma section(".CRT$XCZ", read)
extern "C" __declspec(allocate(".CRT$XCA")) InitFn __xc_a[] = {nullptr};
extern "C" __declspec(allocate(".CRT$XCZ")) InitFn __xc_z[] = {nullptr};
static void runStaticConstructors() { for (InitFn* f = __xc_a; f < __xc_z; f++) if (*f) (*f)(); }
extern "C" void mainCRTStartup() {
    runStaticConstructors();
    SetConsoleOutputCP(65001);
    wchar_t* cl = GetCommandLineW();
    // CommandLineToArgvW rules (simplified, handles quotes and backslashes before quotes)
    Vec<Str> all; i64 i = 0; Vec<wchar_t> cur;
    while (cl[i]) {
        while (cl[i] == L' ' || cl[i] == L'\t') i++;
        if (!cl[i]) break;
        cur.clear(); bool q = false;
        while (cl[i] && (q || (cl[i] != L' ' && cl[i] != L'\t'))) {
            if (cl[i] == L'\\') { i64 bs = 0; while (cl[i] == L'\\') { bs++; i++; }
                if (cl[i] == L'"') { for (i64 k = 0; k < bs / 2; k++) cur.push(L'\\'); if (bs % 2) { cur.push(L'"'); i++; } }
                else for (i64 k = 0; k < bs; k++) cur.push(L'\\');
                continue; }
            if (cl[i] == L'"') { if (all.n == 0) { q = !q; i++; continue; } if (q && cl[i + 1] == L'"') { cur.push(L'"'); i += 2; continue; } q = !q; i++; continue; }
            cur.push(cl[i]); i++;
        }
        cur.push(0); all.push(narrow(cur.d));
    }
    Vec<Str> args; for (i64 k = 1; k < all.n; k++) args.push(all[k]);
    int r = appMain(args, all.n ? all[0] : Str(APP_EXE_NAME));
    fflush(RT_STDOUT);
    exit(r);
}
#else
int main(int argc, char** argv) {
    Vec<Str> args; for (int k = 1; k < argc; k++) args.push(Str(argv[k]));
    return appMain(args, Str(argv[0]));
}
#endif
