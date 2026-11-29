#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
for f in src/*.c; do
  n=$(basename "$f" .c)
  opt=-O2
  [ "$n" != ExternalOpen ] || opt=-Os
  clang --target=x86_64-pc-windows-msvc -ffreestanding -fshort-wchar -fno-stack-protector "$opt" -Wall -Wextra -Werror -c "$f" -o "build/$n.obj"
  lld-link /subsystem:efi_application /entry:efi_main /nodefaultlib /machine:x64 "/out:build/$n.efi" "build/$n.obj"
done
