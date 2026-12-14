#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

export PATH="$PATH:/usr/local/i386elfgcc/bin"

if command -v i386-elf-gcc >/dev/null 2>&1; then
    CC=i386-elf-gcc
    LD=i386-elf-ld
    EXTRA_CFLAGS=()
else
    CC=gcc
    LD=ld
    EXTRA_CFLAGS=(-m32 -nostdinc -isystem "$(gcc -print-file-name=include)" -isystem Binaries/stub)
fi

for tool in nasm python3 qemu-system-i386; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "Missing required tool: $tool" >&2
        exit 1
    fi
done

mkdir -p Binaries/stub BIN/output Dskimg
: > Binaries/stub/limits.h
rm -f BIN/output/*.o BIN/output/*.BIN BIN/output/*.ELF

for psrc in BIN/*.c; do
    [ -e "$psrc" ] || continue
    pname=$(basename "$psrc" .c | tr '[:lower:]' '[:upper:]')
    if [ "${#pname}" -gt 8 ]; then
        echo "Skipping $psrc: use a name of 8 characters or less"
        continue
    fi
    "$CC" -m32 -ffreestanding -mgeneral-regs-only -fno-pie -fno-stack-protector -fno-builtin -O2 -Wall \
        -Ikernel/arch/i386 -c "$psrc" -o "BIN/output/$pname.o"
    "$LD" -m elf_i386 -T BIN/program.ld --oformat binary -o "BIN/output/$pname.BIN" "BIN/output/$pname.o"
    "$LD" -m elf_i386 -T BIN/elfprogram.ld -o "BIN/output/$pname.ELF" "BIN/output/$pname.o"
done

CFLAGS=(-ffreestanding -mgeneral-regs-only -fno-pie -fno-stack-protector -fno-builtin -O2 -Wall \
    -Ilibc/include -Ikernel/include -Ikernel/arch/i386 -D__is_libk "${EXTRA_CFLAGS[@]}")

rm -f Binaries/*.o Binaries/kernel.bin
nasm -f elf32 boot/kernel_entry.asm -o Binaries/kernel_entry.o
OBJS=(Binaries/kernel_entry.o)
SOURCES=(
    kernel/kernel.c
    kernel/arch/i386/tty.c
    kernel/arch/i386/idt.c
    kernel/arch/i386/pic.c
    kernel/arch/i386/timer.c
    kernel/arch/i386/paging.c
    kernel/arch/i386/syscall.c
    kernel/arch/i386/rtc.c
    kernel/arch/i386/pci.c
    kernel/arch/i386/usb_msc.c
    kernel/arch/i386/shell.c
    kernel/arch/i386/diskio.c
    kernel/arch/i386/cpio.c
    kernel/arch/i386/initramfs.c
    kernel/arch/i386/speaker.c
    kernel/arch/i386/ata.c
    kernel/arch/i386/pmm.c
    kernel/arch/i386/ff.c
    kernel/arch/i386/heap.c
    kernel/arch/i386/keyboard.c
    kernel/include/kernel/serial.c
    kernel/arch/i386/io.c
    libc/string/*.c
    libc/stdlib/*.c
    libc/stdio/printf.c
)
for src in "${SOURCES[@]}"; do
    # Expand the libc source globs while keeping ordinary paths quoted.
    if [[ "$src" == *'*'* ]]; then
        for expanded in $src; do
            obj="Binaries/$(printf '%s' "$expanded" | tr '/' '_').o"
            "$CC" "${CFLAGS[@]}" -c "$expanded" -o "$obj"
            OBJS+=("$obj")
        done
    else
        obj="Binaries/$(printf '%s' "$src" | tr '/' '_').o"
        "$CC" "${CFLAGS[@]}" -c "$src" -o "$obj"
        OBJS+=("$obj")
    fi
done
"$LD" -m elf_i386 -T boot/linker.ld --oformat binary -o Binaries/kernel.bin "${OBJS[@]}"

KERNEL_SECTORS=$((($(stat -c%s Binaries/kernel.bin) + 511) / 512))
BLOB_INFO=$(python3 tools/mkcpio.py initrd init.cpio)
echo "$BLOB_INFO"
BLOB_SECTORS=$((($(stat -c%s init.cpio) + 511) / 512))
STAGE2_SECTORS=16
KERNEL_LBA=$((1 + STAGE2_SECTORS))
BLOB_LBA=$((KERNEL_LBA + KERNEL_SECTORS))

if [ "$BLOB_SECTORS" -gt 256 ]; then
    echo "ERROR: init.cpio exceeds the bootloader's 128 KiB limit" >&2
    exit 1
fi

nasm -I boot/ -f bin boot/boot.asm -o Binaries/boot.bin
nasm -I boot/ -f bin -DKERNEL_SECTORS="$KERNEL_SECTORS" -DBLOB_SECTORS="$BLOB_SECTORS" boot/stage2.asm -o Binaries/stage2.bin

if [ "$(stat -c%s Binaries/boot.bin)" -ne 512 ]; then
    echo "ERROR: boot.bin must be exactly 512 bytes" >&2
    exit 1
fi
if [ "$(stat -c%s Binaries/stage2.bin)" -gt "$((STAGE2_SECTORS * 512))" ]; then
    echo "ERROR: stage2.bin exceeds 16 sectors" >&2
    exit 1
fi

truncate -s 1474560 Binaries/OS.bin
dd if=Binaries/boot.bin of=Binaries/OS.bin bs=512 seek=0 conv=notrunc status=none
dd if=Binaries/stage2.bin of=Binaries/OS.bin bs=512 seek=1 conv=notrunc status=none
dd if=Binaries/kernel.bin of=Binaries/OS.bin bs=512 seek="$KERNEL_LBA" conv=notrunc status=none
dd if=init.cpio of=Binaries/OS.bin bs=512 seek="$BLOB_LBA" conv=notrunc status=none

echo "Kernel: $KERNEL_SECTORS sectors"
echo "Initramfs: $BLOB_SECTORS sectors"
echo "Initramfs LBA: $BLOB_LBA"
echo "Created Binaries/OS.bin"

[ "${1:-}" = "--no-run" ] && exit 0

if [ ! -f Dskimg/fat32.img ]; then
    dd if=/dev/zero of=Dskimg/fat32.img bs=1M count=64 status=none
    if command -v mkfs.fat >/dev/null 2>&1; then mkfs.fat -F 32 Dskimg/fat32.img; fi
fi
if [ ! -f Dskimg/usb128.img ]; then
    dd if=/dev/zero of=Dskimg/usb128.img bs=1M count=128 status=none
    if command -v mkfs.fat >/dev/null 2>&1; then mkfs.fat -F 32 -n USBSTICK Dskimg/usb128.img; fi
fi

if command -v mcopy >/dev/null 2>&1 && command -v mdir >/dev/null 2>&1 && command -v mmd >/dev/null 2>&1; then
    if ! mdir -i Dskimg/fat32.img ::USER >/dev/null 2>&1; then
        mmd -i Dskimg/fat32.img ::USER
    fi
    for program in BIN/output/*.BIN BIN/output/*.ELF; do
        [ -e "$program" ] || continue
        mcopy -D o -i Dskimg/fat32.img "$program" ::USER/
    done
else
    echo "mtools not found: install mtools to copy programs into Dskimg/fat32.img" >&2
fi

qemu-system-i386 -boot order=a \
    -drive format=raw,file=Binaries/OS.bin,index=0,if=floppy \
    -drive format=raw,file=Dskimg/fat32.img,index=0,media=disk \
    -device usb-ehci,id=ehci \
    -drive if=none,id=usbstick,format=raw,file=Dskimg/usb128.img \
    -device usb-storage,bus=ehci.0,drive=usbstick,removable=on \
    -serial stdio -m 8M \
    -audiodev pa,id=snd0 \
    -machine pcspk-audiodev=snd0
