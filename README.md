# Zeno~OS

> **A Complete Sovereign x86-64 Operating System**  
> Custom UEFI Bootloader • Monolithic 64-Bit Kernel • Zero Linux/GRUB Dependencies  
> **Brand Palette:** Electric Cyan (`#00E5FF`) & Neon Violet-Purple (`#C026D3`) on Deep Obsidian (`#090A14`)

![Zeno Desktop](zeno_desktop.png)

---

## 🌟 Highlights & Features

- **100% Independent Architecture**: Zero lines of Linux, GNU, GRUB, or Limine code.
- **Custom UEFI Bootloader (`BOOTX64.EFI`)**:
  - PE32+ MSVC ABI executable targeting x86-64 UEFI 2.x firmware.
  - GOP (Graphics Output Protocol) initialization supporting auto-scaling up to 1920x1080.
  - Dual-tone gradient boot splash with planetary orbital animation.
  - ACPI RSDP discovery and memory map capture before executing `ExitBootServices`.
- **Monolithic 64-Bit Kernel (`kernel.elf`)**:
  - GDT, IDT (IRQs 32–47), and PIC remapping.
  - SSE/SSE2 FPU acceleration enabled in Ring 0.
  - Physical Memory Manager (PMM) managing up to 4 GiB via bitmap.
  - 4 MiB kernel heap allocator backed by PMM pages.
- **Bare-Metal Hardware Drivers**:
  - **CPU Introspection**: Real CPUID instruction decoding brand string, core count, and features.
  - **8254 PIT Timer**: 250 Hz ticks for smooth timekeeping and task scheduling.
  - **CMOS RTC Clock**: Real-time BCD-to-binary hardware clock reader.
  - **PCI Enumerator**: Full bus 0–7 scanner with vendor and class decoding.
  - **ACPI Controller**: Clean S5 power-off and PCI reset.
  - **Storage**: ATA PIO sector reader with MBR/GPT partition detection.
  - **Networking**: Intel 82540EM (e1000) Gigabit NIC driver + Wi-Fi PCI chipset scanner.
  - **Audio**: HDA/AC97 probe and PC speaker dual-tone startup chime.
- **OS Subsystems & Services**:
  - **Virtual Filesystem (VFS)**: In-memory filesystem supporting `/system`, `/etc`, `/users`, `/documents`, and `/trash`.
  - **Recycle Bin**: VFS-backed trash bin with purge and restoration.
  - **Authentication**: Salted SHA-256 password hashing.
  - **Unified System Services**: Brightness, volume, and notification management.
- **5-Stage OOBE Setup Wizard**:
  - Welcome Screen → Account Personalization & Security → Wi-Fi Network Setup → System Provisioning → Ready to Launch.
- **Desktop Environment & 8 Native Apps**:
  - **This PC**: Real hardware specifications and storage drives.
  - **Recycle Bin**: Trash item management.
  - **Notepad**: Multi-line text editor with persistent saving to `/documents/notes.txt`.
  - **Zeno Browser**: Fast, private web portal.
  - **ZENO AI Copilot**: Hardware diagnostics and memory optimization assistant.
  - **Terminal**: Ring 0 shell (`cpu`, `pci`, `storage`, `net`, `mem`, `date`, `reboot`, `poweroff`).
  - **Settings**: Hardware control center for display, sound, network, and power.
  - **File Explorer**: Directory and file browser.
  - **Start Menu & System Tray**: App launcher, user profile, power controls, and live RTC clock.

---

## 📸 Screenshots

### 5-Stage OOBE Setup Wizard
| Stage 0: Welcome | Stage 1: Account Setup |
| :---: | :---: |
| ![Welcome](zeno_oobe_welcome.png) | ![Account](zeno_oobe_account.png) |

| Stage 2: Hardware Network | Stage 3: Provisioning | Stage 4: Complete |
| :---: | :---: | :---: |
| ![Wi-Fi](zeno_oobe_wifi.png) | ![Install](zeno_oobe_install.png) | ![Finish](zeno_oobe_finish.png) |

### Desktop & Applications
| Desktop & This PC | Settings & Control Center | File Explorer & VFS |
| :---: | :---: | :---: |
| ![Desktop](zeno_desktop.png) | ![Settings](zeno_settings.png) | ![Explorer](zeno_files_sysmon.png) |

---

## 🛠️ Build & Development Toolchain

### Prerequisites (Ubuntu / WSL)
```bash
sudo apt update
sudo apt install -y clang lld llvm make nasm qemu-system-x86 ovmf dosfstools mtools xorriso python3 python3-pil
```

### Building Zeno~OS
```bash
# Build kernel.elf and BOOTX64.EFI
make

# Build bootable Hybrid ISO and USB directory
make iso

# Build EFI System Partition disk image
make esp
```

### Running in QEMU
```bash
make run
# or
bash scripts/run-qemu.sh
```

---

## 🚀 Flashing to Real Laptop / Hardware

1. Format a USB drive as **FAT32**.
2. Copy the `EFI` folder from `usb_drive/` to the root of your USB drive (so `D:\EFI\BOOT\BOOTX64.EFI` exists).
3. Insert USB into the target laptop.
4. Turn on laptop and press **F9** (or **F12** / **ESC**) repeatedly to open the UEFI Boot Menu.
5. If **Secure Boot Violation** appears:
   - Enter BIOS Setup (**F10**).
   - Set **Secure Boot** to **Disabled**.
   - Save and exit (type the on-screen confirmation code if prompted on HP laptops).
6. Select **UEFI: USB Drive** to boot Zeno~OS!

---

## 📄 License

Zeno~OS is developed independently under the MIT License. Embedded fonts (Inter, Space Grotesk, JetBrains Mono, Noto Sans Tamil) are licensed under the SIL Open Font License.
