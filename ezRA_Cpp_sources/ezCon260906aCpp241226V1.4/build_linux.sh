#!/bin/sh
# Build ezCon260906aCpp241226V1.4 for Linux (needs g++). Result: ezCon260906aCpp241226V1.4 (static, no dependencies).
cd "$(dirname "$0")/src" && g++ -std=c++17 -O3 -fno-exceptions -fno-rtti -w -static -o ../ezCon260906aCpp241226V1.4 ezCon260906aCpp241226V1.4.cpp -lpthread && echo "built ezCon260906aCpp241226V1.4"
