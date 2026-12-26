@echo off
rem Build ezCon260906aCpp241226V1.4.exe on Windows with LLVM for Windows (clang++, lld-link, llvm-nm, llvm-dlltool on PATH).
rem The program imports only ucrtbase.dll and kernel32.dll. ucrt.def and k32.def list the functions used.
cd /d "%~dp0"
if not exist win mkdir win
clang++ --target=x86_64-pc-windows-msvc -std=c++17 -O2 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -w -c src\ezCon260906aCpp241226V1.4.cpp -o win\ezCon260906aCpp241226V1.4.obj || goto :err
llvm-dlltool -m i386:x86-64 -d ucrt.def -l win\ucrt.lib || goto :err
llvm-dlltool -m i386:x86-64 -d k32.def -l win\k32.lib || goto :err
lld-link /out:ezCon260906aCpp241226V1.4.exe /entry:mainCRTStartup /subsystem:console /nodefaultlib /stack:8388608,1048576 /opt:ref win\ezCon260906aCpp241226V1.4.obj win\ucrt.lib win\k32.lib || goto :err
echo Built ezCon260906aCpp241226V1.4.exe
goto :eof
:err
echo Build failed. If lld-link reports an undefined symbol, add it to ucrt.def (C library) or k32.def (Windows API).
