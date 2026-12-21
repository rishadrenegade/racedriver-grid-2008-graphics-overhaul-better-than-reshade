#!/bin/sh
set -eu
cd "$(dirname "$0")"
python3 generate.py
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
# Create import libraries from a list of Win32 SDK entry points.
for lib in KERNEL32; do
 symbols="GetModuleFileNameW GetSystemDirectoryW LoadLibraryExW GetProcAddress GetProcessHeap HeapAlloc HeapFree GetTickCount GetPrivateProfileIntW CreateFileW WriteFile CloseHandle"
 printf 'LIBRARY %s.dll\nEXPORTS\n' "$lib" > "$work/$lib.def"
 for fn in $symbols; do
  echo "$fn" >> "$work/$lib.def"
  printf '.globl _%s\n_%s: ret\n' "$fn" "$fn"
 done > "$work/$lib.s"
 as --32 "$work/$lib.s" -o "$work/$lib.o"
 ld -mi386pe --no-insert-timestamp --shared -e 0 -o "$work/$lib.dll" "$work/$lib.def" "$work/$lib.o" --out-implib "$work/$lib.a"
done
gcc -std=gnu11 -Wall -m32 -march=i686 -fshort-wchar -mpreferred-stack-boundary=2 -fno-pic -fno-pie -fno-stack-protector -fno-ident -fleading-underscore -fno-asynchronous-unwind-tables -ffreestanding -fno-strict-aliasing -fno-merge-constants -Os -c light.c -o "$work/light.o"
ld -mi386pe --no-insert-timestamp --dynamicbase --nxcompat --enable-reloc-section --shared --subsystem windows -s -e _LightEntry -o ../d3d9.dll "$work/light.o" exports.def "$work/KERNEL32.a"
