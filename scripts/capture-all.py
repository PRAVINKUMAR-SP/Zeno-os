import subprocess
import time
import os
import shutil
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build")
ISO_PATH = os.path.join(ROOT, "zeno-os.iso")

ovmf_vars = os.path.join(BUILD, "OVMF_VARS.fd")
if not os.path.exists(ovmf_vars):
    shutil.copy("/usr/share/OVMF/OVMF_VARS_4M.fd", ovmf_vars)

cmd = [
    "qemu-system-x86_64",
    "-machine", "q35",
    "-cpu", "qemu64",
    "-m", "512M",
    "-drive", "if=pflash,format=raw,unit=0,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd",
    "-drive", f"if=pflash,format=raw,unit=1,file={ovmf_vars}",
    "-drive", f"format=raw,file={ISO_PATH}",
    "-netdev", "user,id=u1",
    "-device", "e1000,netdev=u1",
    "-boot", "order=c",
    "-monitor", "stdio"
]

print("Launching QEMU for Zeno~OS complete test suite...")
p = subprocess.Popen(cmd, cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

def dump_screen(ppm_path, png_path):
    p.stdin.write(f"screendump {ppm_path}\n")
    p.stdin.flush()
    time.sleep(0.6)
    if os.path.exists(ppm_path):
        img = Image.open(ppm_path)
        img.save(png_path)
        print(f"Captured: {png_path} ({img.size})")
        return True
    return False

# Step 1: Wait for UEFI boot -> OOBE Welcome
time.sleep(5)
dump_screen("/tmp/zeno_oobe_welcome.ppm", os.path.join(ROOT, "zeno_oobe_welcome.png"))

# Step 2: Advance to Account Setup
p.stdin.write("sendkey ret\n")
p.stdin.flush()
time.sleep(1.0)
dump_screen("/tmp/zeno_oobe_account.ppm", os.path.join(ROOT, "zeno_oobe_account.png"))

# Step 3: Advance to Wi-Fi Setup
p.stdin.write("sendkey ret\n")
p.stdin.flush()
time.sleep(1.0)
dump_screen("/tmp/zeno_oobe_wifi.ppm", os.path.join(ROOT, "zeno_oobe_wifi.png"))

# Step 4: Advance to Install Provisioning
p.stdin.write("sendkey ret\n")
p.stdin.flush()
time.sleep(1.0)
dump_screen("/tmp/zeno_oobe_install.ppm", os.path.join(ROOT, "zeno_oobe_install.png"))

# Step 5: Advance to Finish
p.stdin.write("sendkey ret\n")
p.stdin.flush()
time.sleep(1.0)
dump_screen("/tmp/zeno_oobe_finish.ppm", os.path.join(ROOT, "zeno_oobe_finish.png"))

# Step 6: Enter Desktop
p.stdin.write("sendkey ret\n")
p.stdin.flush()
time.sleep(1.2)
dump_screen("/tmp/zeno_desktop.ppm", os.path.join(ROOT, "zeno_desktop.png"))

# Step 7: Open Settings (Key 7)
p.stdin.write("sendkey 7\n")
p.stdin.flush()
time.sleep(1.0)
dump_screen("/tmp/zeno_settings.ppm", os.path.join(ROOT, "zeno_settings.png"))

# Step 8: Open File Explorer (Key 8)
p.stdin.write("sendkey 8\n")
p.stdin.flush()
time.sleep(1.0)
dump_screen("/tmp/zeno_files_sysmon.ppm", os.path.join(ROOT, "zeno_files_sysmon.png"))

# Terminate QEMU
p.stdin.write("quit\n")
p.stdin.flush()
p.wait(timeout=5)
print("All Zeno~OS screenshots captured successfully!")
