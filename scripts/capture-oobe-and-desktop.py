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

print("Launching QEMU for OOBE & Desktop Testing...")
p = subprocess.Popen(cmd, cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

# Step 1: Wait for boot to reach OOBE Welcome screen
time.sleep(5)
p.stdin.write("screendump /tmp/oobe_1_welcome.ppm\n")
p.stdin.flush()
time.sleep(0.5)

if os.path.exists("/tmp/oobe_1_welcome.ppm"):
    img = Image.open("/tmp/oobe_1_welcome.ppm")
    img.save(os.path.join(ROOT, "zeno_oobe_welcome.png"))
    print(f"Captured OOBE Welcome: {img.size}")

# Step 2: Send Enter / Click to advance to Step 2 (Account Setup)
# Press Space / Enter
p.stdin.write("sendkey spc\n")
p.stdin.flush()
time.sleep(1)
p.stdin.write("screendump /tmp/oobe_2_account.ppm\n")
p.stdin.flush()
time.sleep(0.5)

if os.path.exists("/tmp/oobe_2_account.ppm"):
    img = Image.open("/tmp/oobe_2_account.ppm")
    img.save(os.path.join(ROOT, "zeno_oobe_account.png"))
    print(f"Captured OOBE Account Setup: {img.size}")

# Step 3: Advance to Step 3 (Wi-Fi Selection)
p.stdin.write("sendkey ret\n")
p.stdin.flush()
time.sleep(0.5)
p.stdin.write("sendkey ret\n")
p.stdin.flush()
time.sleep(0.5)
p.stdin.write("sendkey ret\n")
p.stdin.flush()
time.sleep(1)
p.stdin.write("screendump /tmp/oobe_3_wifi.ppm\n")
p.stdin.flush()
time.sleep(0.5)

if os.path.exists("/tmp/oobe_3_wifi.ppm"):
    img = Image.open("/tmp/oobe_3_wifi.ppm")
    img.save(os.path.join(ROOT, "zeno_oobe_wifi.png"))
    print(f"Captured OOBE Wi-Fi Setup: {img.size}")

# Step 4: Advance to Step 4 (Provisioning / Edge Install)
p.stdin.write("sendkey ret\n")
p.stdin.flush()
time.sleep(1)
p.stdin.write("screendump /tmp/oobe_4_install.ppm\n")
p.stdin.flush()
time.sleep(0.5)

if os.path.exists("/tmp/oobe_4_install.ppm"):
    img = Image.open("/tmp/oobe_4_install.ppm")
    img.save(os.path.join(ROOT, "zeno_oobe_install.png"))
    print(f"Captured OOBE Installation & Edge Provisioning: {img.size}")

# Step 5: Advance to Desktop!
p.stdin.write("sendkey ret\n")
p.stdin.flush()
time.sleep(1.5)
p.stdin.write("screendump /tmp/zeno_desktop.ppm\n")
p.stdin.flush()
time.sleep(0.5)

if os.path.exists("/tmp/zeno_desktop.ppm"):
    img = Image.open("/tmp/zeno_desktop.ppm")
    img.save(os.path.join(ROOT, "zeno_desktop.png"))
    print(f"Captured Final Zeno~OS Desktop: {img.size}")

p.stdin.write("quit\n")
p.stdin.flush()
p.communicate(timeout=5)
print("Testing and screen capture complete!")
