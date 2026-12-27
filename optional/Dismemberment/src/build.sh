#!/bin/sh
# Builds VI-Dismemberment.asi with clang + lld-link (no Windows SDK or C runtime needed). Needs nasm and python3.
set -e
cd "$(dirname "$0")"
for f in asm/*.asm; do nasm -f bin -o "${f%.asm}.bin" "$f"; done
python3 patches.py header
llvm-dlltool -m i386:x86-64 -d kernel32.def -l kernel32.lib
clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -fno-builtin -mno-stack-arg-probe \
  -fms-extensions -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -c vi_dismemberment.c -o vi_dismemberment.obj
lld-link /dll /nologo /entry:DllMain /nodefaultlib /subsystem:windows /machine:x64 /opt:ref \
  /out:../VI-Dismemberment.asi vi_dismemberment.obj kernel32.lib
rm -f ../VI-Dismemberment.lib
echo built ../VI-Dismemberment.asi
