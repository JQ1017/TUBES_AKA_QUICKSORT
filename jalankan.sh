#!/bin/sh
# Kompilasi server C++ lalu jalankan (Mac/Linux). Butuh g++ atau clang++.
cd "$(dirname "$0")"
if ! command -v g++ >/dev/null 2>&1; then
  echo "g++ tidak ditemukan. Linux: sudo apt install g++ | Mac: xcode-select --install"
  exit 1
fi
echo "Mengompilasi server C++ ..."
g++ -O2 -std=c++17 -fno-optimize-sibling-calls -pthread server/server.cpp -o sortlab || exit 1
./sortlab
