#!/bin/sh
# Compila o instalador no Linux com MinGW-w64 (apt install mingw-w64)
set -e
cd "$(dirname "$0")"
x86_64-w64-mingw32-windres -I src src/resources.rc -O coff -o src/resources.o
x86_64-w64-mingw32-g++ -std=c++17 -O2 -municode -mwindows -static -static-libgcc -static-libstdc++ -Wall \
  src/main.cpp src/resources.o -o EA-FC27-Limpo-Instalador.exe \
  -lcomctl32 -lshell32 -lole32 -lshlwapi -luuid -ladvapi32 -lgdi32 -luser32
x86_64-w64-mingw32-strip -s EA-FC27-Limpo-Instalador.exe
file EA-FC27-Limpo-Instalador.exe
