#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

BUILD="$ROOT/build"

echo "=================================="
echo "    ZENO~OS QEMU TEST"
echo "=================================="

# Check bootloader
if [ ! -f "$BUILD/BOOTX64.EFI" ]; then
    echo "ERROR: BOOTX64.EFI missing."
    echo "Run make first."
    exit 1
fi

# Create UEFI removable-media structure
mkdir -p "$BUILD/esp/EFI/BOOT"
cp "$BUILD/BOOTX64.EFI" "$BUILD/esp/EFI/BOOT/BOOTX64.EFI"

# Find UEFI firmware: check OVMF.fd first (compatible across all Ubuntu/Debian versions)
if [ -f "/usr/share/ovmf/OVMF.fd" ]; then
    OVMF_BIOS="/usr/share/ovmf/OVMF.fd"
elif [ -f "/usr/share/qemu/OVMF.fd" ]; then
    OVMF_BIOS="/usr/share/qemu/OVMF.fd"
else
    OVMF_BIOS=""
fi

echo "Bootloader: $BUILD/BOOTX64.EFI"
echo "Starting QEMU..."

if [ -n "$OVMF_BIOS" ]; then
    echo "UEFI firmware: $OVMF_BIOS"
    qemu-system-x86_64 \
        -machine q35 \
        -cpu qemu64 \
        -m 256M \
        -bios "$OVMF_BIOS" \
        -drive format=raw,file=fat:rw:"$BUILD/esp" \
        -boot order=c \
        -net none
else
    # Fallback to pflash discovery
    CODE="$(find /usr/share -type f \( -name 'OVMF_CODE.fd' -o -name 'OVMF_CODE_4M.fd' \) ! -iname '*secboot*' 2>/dev/null | head -n 1)"
    if [ -z "$CODE" ]; then
        echo "ERROR: OVMF firmware not found."
        echo "Install package: sudo apt install ovmf"
        exit 1
    fi
    VARS="$(dirname "$CODE")/$(basename "$CODE" | sed 's/OVMF_CODE/OVMF_VARS/')"
    if [ ! -f "$BUILD/OVMF_VARS.fd" ]; then
        cp "$VARS" "$BUILD/OVMF_VARS.fd"
    fi
    # Use raw esp.img if available, otherwise virtual FAT
    if [ -f "$BUILD/esp.img" ]; then
        DRIVE_ARG="format=raw,file=$BUILD/esp.img"
    else
        DRIVE_ARG="format=raw,file=fat:rw:$BUILD/esp"
    fi

    echo "UEFI firmware: $CODE"
    qemu-system-x86_64 \
        -machine q35 \
        -cpu qemu64 \
        -m 256M \
        -drive if=pflash,format=raw,unit=0,readonly=on,file="$CODE" \
        -drive if=pflash,format=raw,unit=1,file="$BUILD/OVMF_VARS.fd" \
        -drive "$DRIVE_ARG" \
        -boot order=c \
        -net none
fi

echo "QEMU closed."
