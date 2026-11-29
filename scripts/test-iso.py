import subprocess
import time
import os
import shutil
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build")
ISO_PATH = os.path.join(BUILD, "zeno-os.iso")

ovmf_vars = os.path.join(BUILD, "OVMF_VARS.fd")
if not os.path.exists(ovmf_vars):
    shutil.copy("/usr/share/OVMF/OVMF_VARS_4M.fd", ovmf_vars)

# Test: Booting ISO as USB Hard Drive (-drive format=raw,file=ISO_PATH)
cmd = [
    "qemu-system-x86_64",
    "-machine", "q35",
    "-cpu", "qemu64",
    "-m", "256M",
    "-drive", "if=pflash,format=raw,unit=0,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd",
    "-drive", f"if=pflash,format=raw,unit=1,file={ovmf_vars}",
    "-drive", f"format=raw,file={ISO_PATH}",
    "-boot", "order=c",
    "-net", "none",
    "-monitor", "stdio"
]

print("Testing ISO boot as USB Hard Drive in QEMU...")
p = subprocess.Popen(cmd, cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

success = False
for t in range(1, 15):
    time.sleep(1)
    ppm_path = f"/tmp/iso_usb_{t}.ppm"
    p.stdin.write(f"screendump {ppm_path}\n")
    p.stdin.flush()
    time.sleep(0.3)
    if os.path.exists(ppm_path):
        try:
            img = Image.open(ppm_path)
            extrema = img.getextrema()
            print(f"USB-drive t={t}s: size={img.size}, extrema={extrema}")
            if img.size[0] >= 1024 and extrema != ((0, 0), (0, 0), (0, 0)):
                print(f"SUCCESS: USB Drive booted into Zeno~OS GUI at t={t}s!")
                success = True
                break
        except Exception as e:
            print(f"Error at t={t}: {e}")

p.stdin.write("quit\n")
p.stdin.flush()
try:
    p.communicate(timeout=5)
except Exception:
    p.kill()

if not success:
    print("USB-drive boot test did not reach GUI.")
else:
    print("USB-drive boot test PASSED!")
