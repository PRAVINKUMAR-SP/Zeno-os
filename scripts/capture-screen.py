import subprocess
import time
import os
import shutil
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build")
PPM_PATH = "/tmp/zeno_screenshot.ppm"
PNG_PATH = os.path.join(ROOT, "zeno_bootloader.png")

# Ensure build and esp exist
esp_boot = os.path.join(BUILD, "esp", "EFI", "BOOT", "BOOTX64.EFI")
if not os.path.exists(esp_boot):
    os.makedirs(os.path.dirname(esp_boot), exist_ok=True)
    shutil.copy(os.path.join(BUILD, "BOOTX64.EFI"), esp_boot)

# Copy OVMF vars if needed
ovmf_vars = os.path.join(BUILD, "OVMF_VARS.fd")
if not os.path.exists(ovmf_vars):
    shutil.copy("/usr/share/OVMF/OVMF_VARS_4M.fd", ovmf_vars)

cmd = [
    "qemu-system-x86_64",
    "-machine", "q35",
    "-cpu", "qemu64",
    "-m", "256M",
    "-drive", "if=pflash,format=raw,unit=0,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd",
    "-drive", f"if=pflash,format=raw,unit=1,file={ovmf_vars}",
    "-drive", f"format=raw,file={os.path.join(BUILD, 'esp.img')}",
    "-boot", "order=c",
    "-net", "none",
    "-monitor", "stdio"
]

import subprocess
import time
import os
import shutil
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build")
PNG_PATH = os.path.join(ROOT, "zeno_bootloader.png")

# Ensure build and esp exist
esp_boot = os.path.join(BUILD, "esp", "EFI", "BOOT", "BOOTX64.EFI")
if not os.path.exists(esp_boot):
    os.makedirs(os.path.dirname(esp_boot), exist_ok=True)
    shutil.copy(os.path.join(BUILD, "BOOTX64.EFI"), esp_boot)

# Copy OVMF vars if needed
ovmf_vars = os.path.join(BUILD, "OVMF_VARS.fd")
if not os.path.exists(ovmf_vars):
    shutil.copy("/usr/share/OVMF/OVMF_VARS_4M.fd", ovmf_vars)

cmd = [
    "qemu-system-x86_64",
    "-machine", "q35",
    "-cpu", "qemu64",
    "-m", "256M",
    "-drive", "if=pflash,format=raw,unit=0,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd",
    "-drive", f"if=pflash,format=raw,unit=1,file={ovmf_vars}",
    "-drive", f"format=raw,file={os.path.join(BUILD, 'esp.img')}",
    "-boot", "order=c",
    "-net", "none",
    "-monitor", "stdio"
]

print("Launching QEMU...")
p = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

# Sample screen at multiple time intervals
for t in range(1, 20):
    time.sleep(1)
    ppm_path = f"/tmp/screen_{t}.ppm"
    p.stdin.write(f"screendump {ppm_path}\n")
    p.stdin.flush()
    time.sleep(0.2)
    if os.path.exists(ppm_path):
        img = Image.open(ppm_path)
        extrema = img.getextrema()
        print(f"t={t}s: size={img.size}, extrema={extrema}")
        # If display has been initialized and has non-black content
        # Note: 'Guest has not initialized the display' is 640x480 black/white text
        # GOP display is usually 800x600, 1024x768 or has blue colors
        # Let's save each and see
        img.save(os.path.join(BUILD, f"screen_{t}.png"))
        if img.size[0] >= 800 or (extrema != ((0, 0), (0, 0), (0, 0)) and t > 5):
            img.save(PNG_PATH)

p.stdin.write("quit\n")
p.stdin.flush()
try:
    p.communicate(timeout=5)
except Exception:
    p.kill()
    p.communicate()

print("Screen capture series finished.")

