CC = clang
LD_EFI = lld-link
LD_ELF = ld.lld
NASM = nasm

EFI_CFLAGS = \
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
	-Iinclude

KERNEL_CFLAGS = \
	--target=x86_64-unknown-none-elf \
	-std=c11 \
	-O2 \
	-ffreestanding \
	-mno-red-zone \
	-fno-stack-protector \
	-fno-builtin \
	-Wall \
	-Wextra \
	-Iinclude \
	-Ikernel \
	-Idrivers \
	-Ifilesystem \
	-Isecurity \
	-Isystem

BUILD = build

# Bootloader files
BOOT_SRC = bootloader/uefi/main.c
BOOT_OBJ = $(BUILD)/boot_main.obj
BOOT_EFI = $(BUILD)/BOOTX64.EFI

# Kernel objects
KERNEL_OBJS = \
	$(BUILD)/entry.o \
	$(BUILD)/interrupts.o \
	$(BUILD)/gdt.o \
	$(BUILD)/idt.o \
	$(BUILD)/cpu.o \
	$(BUILD)/kstring.o \
	$(BUILD)/pic.o \
	$(BUILD)/event_queue.o \
	$(BUILD)/input.o \
	$(BUILD)/keyboard.o \
	$(BUILD)/mouse.o \
	$(BUILD)/pit.o \
	$(BUILD)/rtc.o \
	$(BUILD)/pci.o \
	$(BUILD)/acpi.o \
	$(BUILD)/ata.o \
	$(BUILD)/audio.o \
	$(BUILD)/net.o \
	$(BUILD)/display.o \
	$(BUILD)/camera.o \
	$(BUILD)/usb.o \
	$(BUILD)/battery.o \
	$(BUILD)/task.o \
	$(BUILD)/pmm.o \
	$(BUILD)/heap.o \
	$(BUILD)/vfs.o \
	$(BUILD)/trash.o \
	$(BUILD)/auth.o \
	$(BUILD)/zeno_sys.o \
	$(BUILD)/font.o \
	$(BUILD)/icons.o \
	$(BUILD)/framebuffer.o \
	$(BUILD)/desktop.o \
	$(BUILD)/main.o

KERNEL_ELF = $(BUILD)/kernel.elf

.PHONY: all esp iso run clean

all: $(KERNEL_ELF) $(BOOT_EFI)

$(BUILD):
	mkdir -p $(BUILD)

# Compile Bootloader C source
$(BOOT_OBJ): $(BOOT_SRC) include/uefi/uefi.h include/kernel/bootinfo.h | $(BUILD)
	$(CC) $(EFI_CFLAGS) -c $(BOOT_SRC) -o $(BOOT_OBJ)

# Assemble Kernel Payload for UEFI PE32+
$(BUILD)/kernel_payload.obj: bootloader/uefi/kernel_payload.S $(KERNEL_ELF) | $(BUILD)
	$(NASM) -f win64 $< -o $@

# Link UEFI Bootloader Executable
$(BOOT_EFI): $(BOOT_OBJ) $(BUILD)/kernel_payload.obj
	$(LD_EFI) /nologo \
		/subsystem:efi_application \
		/entry:efi_main \
		/nodefaultlib \
		/machine:x64 \
		/out:$(BOOT_EFI) \
		$(BOOT_OBJ) $(BUILD)/kernel_payload.obj

# Compile Kernel Assembly
$(BUILD)/entry.o: kernel/arch/x86_64/entry.S | $(BUILD)
	$(NASM) -f elf64 $< -o $@

$(BUILD)/interrupts.o: kernel/arch/x86_64/interrupts.S | $(BUILD)
	$(NASM) -f elf64 $< -o $@

# Compile Kernel Architecture & Lib
$(BUILD)/gdt.o: kernel/arch/x86_64/gdt.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/idt.o: kernel/arch/x86_64/idt.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/cpu.o: kernel/arch/x86_64/cpu.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/kstring.o: kernel/lib/kstring.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

# Compile Core Drivers
$(BUILD)/pic.o: kernel/drivers/pic.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/event_queue.o: kernel/drivers/event_queue.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/input.o: kernel/drivers/input.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/keyboard.o: kernel/drivers/keyboard.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/mouse.o: kernel/drivers/mouse.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

# Compile Hardware Drivers
$(BUILD)/pit.o: drivers/timer/pit.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/rtc.o: drivers/rtc/rtc.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/pci.o: drivers/pci/pci.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/acpi.o: drivers/acpi/acpi.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/ata.o: drivers/storage/ata.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/audio.o: drivers/audio/audio.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/net.o: drivers/network/net.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/display.o: drivers/display/display.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/camera.o: drivers/camera/camera.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/usb.o: drivers/usb/usb.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/battery.o: drivers/power/battery.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/task.o: kernel/task/task.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

# Compile Memory & Subsystems
$(BUILD)/pmm.o: kernel/memory/pmm.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/heap.o: kernel/memory/heap.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/vfs.o: filesystem/vfs/vfs.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/trash.o: filesystem/trash/trash.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/auth.o: security/auth.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/zeno_sys.o: system/zeno_sys.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

# Compile Graphics & GUI
$(BUILD)/font.o: kernel/graphics/font.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/icons.o: kernel/graphics/icons.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/framebuffer.o: kernel/graphics/framebuffer.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/desktop.o: kernel/gui/desktop.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD)/main.o: kernel/main.c | $(BUILD)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

# Link Kernel ELF
$(KERNEL_ELF): $(KERNEL_OBJS) kernel/linker.ld
	$(LD_ELF) -nostdlib -z max-page-size=0x1000 -T kernel/linker.ld -o $(KERNEL_ELF) $(KERNEL_OBJS)

# Prepare EFI System Partition
esp: all
	mkdir -p $(BUILD)/esp/EFI/BOOT
	cp $(BOOT_EFI) $(BUILD)/esp/EFI/BOOT/BOOTX64.EFI
	cp $(KERNEL_ELF) $(BUILD)/esp/kernel.elf
	cp $(KERNEL_ELF) $(BUILD)/esp/EFI/BOOT/kernel.elf
	dd if=/dev/zero of=$(BUILD)/esp.img bs=1M count=64
	mkfs.vfat -F 32 $(BUILD)/esp.img
	mmd -i $(BUILD)/esp.img ::EFI
	mmd -i $(BUILD)/esp.img ::EFI/BOOT
	mcopy -i $(BUILD)/esp.img $(BOOT_EFI) ::EFI/BOOT/BOOTX64.EFI
	mcopy -i $(BUILD)/esp.img $(KERNEL_ELF) ::kernel.elf
	mcopy -i $(BUILD)/esp.img $(KERNEL_ELF) ::EFI/BOOT/kernel.elf

# Build Bootable Hybrid ISO and USB image
ISO_IMG = $(BUILD)/zeno-os.iso
EFI_IMG = $(BUILD)/efi.img
ISO_ROOT = $(BUILD)/iso_root

iso: all
	mkdir -p $(ISO_ROOT)/EFI/BOOT $(ISO_ROOT)/boot
	cp $(BOOT_EFI) $(ISO_ROOT)/EFI/BOOT/BOOTX64.EFI
	cp $(KERNEL_ELF) $(ISO_ROOT)/EFI/BOOT/kernel.elf
	cp $(KERNEL_ELF) $(ISO_ROOT)/kernel.elf
	dd if=/dev/zero of=$(EFI_IMG) bs=1M count=32
	mkfs.vfat -F 32 $(EFI_IMG)
	mmd -i $(EFI_IMG) ::EFI
	mmd -i $(EFI_IMG) ::EFI/BOOT
	mcopy -i $(EFI_IMG) $(BOOT_EFI) ::EFI/BOOT/BOOTX64.EFI
	mcopy -i $(EFI_IMG) $(KERNEL_ELF) ::kernel.elf
	mcopy -i $(EFI_IMG) $(KERNEL_ELF) ::EFI/BOOT/kernel.elf
	cp $(EFI_IMG) $(ISO_ROOT)/boot/efi.img
	xorriso -as mkisofs \
		-iso-level 3 \
		-full-iso9660-filenames \
		-volid "ZENO_OS" \
		-append_partition 2 0xef $(EFI_IMG) \
		-e --interval:appended_partition_2:all:: \
		-no-emul-boot \
		-o $(ISO_IMG) \
		$(ISO_ROOT)
	cp $(ISO_IMG) zeno-os.iso
	mkdir -p usb_drive/EFI/BOOT
	cp $(BOOT_EFI) usb_drive/EFI/BOOT/BOOTX64.EFI
	cp $(KERNEL_ELF) usb_drive/EFI/BOOT/kernel.elf
	cp $(KERNEL_ELF) usb_drive/kernel.elf

run: esp
	bash scripts/run-qemu.sh

clean:
	rm -rf $(BUILD) zeno-os.iso usb_drive
