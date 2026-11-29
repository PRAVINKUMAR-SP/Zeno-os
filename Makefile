CC = clang
LD = lld-link

CFLAGS = \
	--target=x86_64-pc-windows-msvc \
	-std=c11 \
	-O2 \
	-ffreestanding \
	-fshort-wchar \
	-mno-red-zone \
	-fno-stack-protector \
	-fno-builtin \
	-Wall \
	-Wextra \
	-Werror \
	-Iinclude

BUILD = build
BOOT_SOURCE = bootloader/uefi/main.c
BOOT_OBJECT = $(BUILD)/main.obj
BOOT_OUTPUT = $(BUILD)/BOOTX64.EFI

.PHONY: all esp run clean

all: $(BOOT_OUTPUT)

$(BUILD):
	mkdir -p $(BUILD)

$(BOOT_OBJECT): $(BOOT_SOURCE) include/uefi/uefi.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(BOOT_SOURCE) -o $(BOOT_OBJECT)

$(BOOT_OUTPUT): $(BOOT_OBJECT)
	$(LD) /nologo \
		/subsystem:efi_application \
		/entry:efi_main \
		/nodefaultlib \
		/machine:x64 \
		/out:$(BOOT_OUTPUT) \
		$(BOOT_OBJECT)

esp: all
	mkdir -p $(BUILD)/esp/EFI/BOOT
	cp $(BOOT_OUTPUT) $(BUILD)/esp/EFI/BOOT/BOOTX64.EFI

run: esp
	bash scripts/run-qemu.sh

clean:
	rm -rf $(BUILD)
