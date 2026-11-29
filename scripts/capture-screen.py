import subprocess
import time
import os
import shutil
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build")
PNG_PATH = os.path.join(ROOT, "zeno_desktop.png")
ESP_IMG = os.path.join(BUILD, "esp.img")

# Ensure esp.img exists
if not os.path.exists(ESP_IMG):
    print("Building esp target...")
    subprocess.run(["make", "-C", ROOT, "esp"], check=True)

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
    "-drive", f"format=raw,file={ESP_IMG}",
    "-boot", "order=c",
    "-net", "none",
    "-monitor", "stdio"
]

print("Launching QEMU to boot Zeno~OS...")
p = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

captured = False
for t in range(1, 25):
    time.sleep(1)
    ppm_path = f"/tmp/screen_{t}.ppm"
    p.stdin.write(f"screendump {ppm_path}\n")
    p.stdin.flush()
    time.sleep(0.3)
    if os.path.exists(ppm_path):
        try:
            img = Image.open(ppm_path)
            extrema = img.getextrema()
            print(f"t={t}s: size={img.size}, extrema={extrema}")
            img.save(os.path.join(BUILD, f"screen_{t}.png"))
            if img.size[0] >= 1024 and extrema != ((0, 0), (0, 0), (0, 0)):
                img.save(PNG_PATH)
                print(f"Captured desktop at t={t}s ({img.size}) -> {PNG_PATH}")
                captured = True
                if t >= 10:
                    break
        except Exception as e:
            print(f"Read error at t={t}: {e}")

p.stdin.write("quit\n")
p.stdin.flush()
try:
    p.communicate(timeout=5)
except Exception:
    p.kill()
    p.communicate()

print("QEMU session complete. Saved to:", PNG_PATH)
