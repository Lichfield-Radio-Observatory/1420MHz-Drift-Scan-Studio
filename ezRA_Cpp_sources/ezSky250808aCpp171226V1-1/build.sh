#!/bin/sh
# build.sh <program dir> <exe tag>   e.g.  build.sh ezPlot ezPlot250328aCpp021226V1-0
# Linux: static g++ build.  Windows: clang + lld-link cross build against ucrtbase.dll and kernel32.dll only.
set -e
D=$(cd "$(dirname "$0")" && pwd); P=$1; T=$2
cd "$D/$P"
g++ -std=c++17 -O3 -fno-exceptions -fno-rtti -w -static -DAPP_TAG="\"$T\"" -o "$T" "$P.cpp" -lpthread
mkdir -p win
clang++ --target=x86_64-pc-windows-msvc -std=c++17 -O2 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -w -DAPP_TAG="\"$T\"" -c "$P.cpp" -o win/$P.obj
printf 'LIBRARY ucrtbase.dll\nEXPORTS\n' > win/ucrt.def; printf 'LIBRARY kernel32.dll\nEXPORTS\n' > win/k32.def
for s in $(llvm-nm -u win/$P.obj | awk '{print $2}'); do case $s in __imp_*) echo ${s#__imp_} >> win/k32.def;; *) echo $s >> win/ucrt.def;; esac; done
llvm-dlltool -m i386:x86-64 -d win/ucrt.def -l win/ucrt.lib; llvm-dlltool -m i386:x86-64 -d win/k32.def -l win/k32.lib
lld-link /out:"$T.exe" /entry:mainCRTStartup /subsystem:console /nodefaultlib /stack:8388608,1048576 /opt:ref win/$P.obj win/ucrt.lib win/k32.lib
llvm-objdump -p "$T.exe" | grep "DLL Name"
echo "built $T and $T.exe"
