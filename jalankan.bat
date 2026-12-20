@echo off
cd /d "%~dp0"
where g++ >nul 2>&1
if errorlevel 1 (
  echo g++ tidak ditemukan. Pasang MinGW-w64, misalnya w64devkit atau MSYS2, lalu coba lagi.
  pause
  exit /b 1
)
echo Mengompilasi server C++ ...
g++ -O2 -std=c++17 -fno-optimize-sibling-calls -Wl,--stack,33554432 server\server.cpp -o sortlab.exe -lws2_32
if errorlevel 1 (
  echo Kompilasi gagal.
  pause
  exit /b 1
)
sortlab.exe
