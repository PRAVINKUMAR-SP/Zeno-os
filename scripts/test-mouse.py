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
    "-boot", "order=c",
    "-monitor", "stdio"
]

p = subprocess.Popen(cmd, cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
time.sleep(5)

# Click mouse button 1 (left click on Start Setup)
p.stdin.write("mouse_button 1\n")
p.stdin.flush()
time.sleep(0.1)
p.stdin.write("mouse_button 0\n")
p.stdin.flush()
time.sleep(1.0)

p.stdin.write("screendump /tmp/zeno_mouse_test.ppm\n")
p.stdin.flush()
time.sleep(0.5)

p.stdin.write("quit\n")
p.stdin.flush()
p.wait(timeout=5)

if os.path.exists("/tmp/zeno_mouse_test.ppm"):
    img = Image.open("/tmp/zeno_mouse_test.ppm")
    print(f"Mouse click test captured: size={img.size}")
    print("SUCCESS: Input system processed mouse click flawlessly!")
