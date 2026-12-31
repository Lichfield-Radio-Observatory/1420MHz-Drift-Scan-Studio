#!/bin/sh
# Cross-build ezCon260906aCpp241226V1.4.exe for Windows 10/11 x64 on Linux with clang + lld (LLVM).
# The program imports only ucrtbase.dll and kernel32.dll (both part of Windows 10/11).
set -e
cd "$(dirname "$0")"; mkdir -p win; cd win
clang++ --target=x86_64-pc-windows-msvc -std=c++17 -O2 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -w -c ../src/ezCon260906aCpp241226V1.4.cpp -o ezCon260906aCpp241226V1.4.obj
printf 'LIBRARY ucrtbase.dll\nEXPORTS\n' > ucrt.def; printf 'LIBRARY kernel32.dll\nEXPORTS\n' > k32.def
for s in $(llvm-nm -u ezCon260906aCpp241226V1.4.obj | awk '{print $2}'); do case $s in __imp_*) echo ${s#__imp_} >> k32.def;; *) echo $s >> ucrt.def;; esac; done
llvm-dlltool -m i386:x86-64 -d ucrt.def -l ucrt.lib; llvm-dlltool -m i386:x86-64 -d k32.def -l k32.lib
lld-link /out:../ezCon260906aCpp241226V1.4.exe /entry:mainCRTStartup /subsystem:console /nodefaultlib /stack:8388608,1048576 /opt:ref ezCon260906aCpp241226V1.4.obj ucrt.lib k32.lib
echo "built ezCon260906aCpp241226V1.4.exe"
