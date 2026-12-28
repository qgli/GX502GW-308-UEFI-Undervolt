#!/bin/sh
set -eu
cd "$(dirname "$0")"
# GNU-EFI 3.0.13, GCC, binutils on Ubuntu 22.04 x86_64.
root="$1"
out="$2"
mkdir -p "$out"
lib="$root/lib"
flags="-std=gnu11 -Wall -O2 -fpic -ffreestanding -fno-stack-protector -fno-strict-aliasing -fshort-wchar -fno-builtin -mno-red-zone -mgeneral-regs-only -maccumulate-outgoing-args -fno-asynchronous-unwind-tables"
gcc $flags -I. -DSHA256_ONLY -c sha2.c -o "$out/sha2.o"
gcc $flags -I. -DGNU_EFI_USE_MS_ABI -I"$root/include/efi" -I"$root/include/efi/x86_64" -c probe.c -o "$out/probe.o"
ld -nostdlib -znocombreloc -T "$lib/elf_x86_64_efi.lds" -shared -Bsymbolic --no-undefined "$lib/crt0-efi-x86_64.o" "$out/probe.o" "$out/sha2.o" -L"$lib" -lgnuefi -o "$out/app.so"
objcopy -j .text -j .sdata -j .data -j .dynamic -j .dynsym -j .rel -j .rela -j .reloc -O efi-app-x86_64 "$out/app.so" "$out/BOOTX64.EFI"
objdump -p "$out/BOOTX64.EFI" | grep -i 'Subsystem.*EFI application'
if objdump -d "$out/BOOTX64.EFI" | grep -w wrmsr; then exit 1; fi
sha256sum "$out/BOOTX64.EFI"
