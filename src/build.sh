#!/bin/sh
# Builds killanyone.asi with clang + lld-link (no Windows SDK or C runtime needed). Needs nasm and python3.
set -e
cd "$(dirname "$0")"
for f in */asm/*.asm; do nasm -f bin -o "${f%.asm}.bin" "$f"; done
for p in weapons movement; do python3 $p/patches.py header; done
llvm-dlltool -m i386:x86-64 -d kernel32.def -l kernel32.lib
for f in killanyone weapons/vi_weapons_anywhere cover/vi_cover movement/vi_no_movement_restriction scenes/ka_scenes; do
  clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -fno-builtin -mno-stack-arg-probe \
    -fms-extensions -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -c $f.c -o $(basename $f).obj
done
lld-link /dll /nologo /entry:DllMain /nodefaultlib /subsystem:windows /machine:x64 /opt:ref /out:../killanyone.asi \
  killanyone.obj vi_weapons_anywhere.obj vi_cover.obj vi_no_movement_restriction.obj ka_scenes.obj kernel32.lib
# the movement part as a mod of its own
for f in only vi_no_movement_restriction; do
  clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -fno-builtin -mno-stack-arg-probe \
    -fms-extensions -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -DVERSION='"1.1"' -c movement/$f.c -o $f.obj
done
lld-link /dll /nologo /entry:DllMain /nodefaultlib /subsystem:windows /machine:x64 /opt:ref /out:../NoMovementRestrictions.asi \
  only.obj vi_no_movement_restriction.obj kernel32.lib
rm -f ../*.lib *.obj kernel32.lib
echo built ../killanyone.asi and ../NoMovementRestrictions.asi
