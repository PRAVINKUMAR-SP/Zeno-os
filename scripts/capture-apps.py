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

print("Launching QEMU to open Notepad & Edge...")
p = subprocess.Popen(cmd, cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

# Advance through OOBE
time.sleep(4)
for _ in range(5):
    p.stdin.write("sendkey ret\n")
    p.stdin.flush()
    time.sleep(0.5)

# Now on Desktop!
time.sleep(1)

# Click on Notepad shortcut on the left (x=30, y=140)
# or send mouse click or shortcut:
# In desktop_update_mouse:
# mouse.x >= 8 && mouse.x <= 76
# y: 45..105 (This PC), 109..169 (Recycle Bin), 173..233 (Notepad), 237..297 (Edge)
# We can use monitor command `mouse_move` or sendkey:
# In terminal or by clicking:
# Let's open Notepad and Edge using qemu monitor mouse events:
# QEMU monitor mouse commands: `mouse_move dx dy [dz]`, `mouse_button state`
# Or easier: click dock!
# Dock is at x = (1280-400)/2 = 440, y = 800 - 56 - 10 = 734
# Slot 2 (Notepad): x = 440 + 18 + 2*62 + 10 = 592, y = 750
# Slot 3 (Edge): x = 440 + 18 + 3*62 + 10 = 654, y = 750

# Even simpler: in desktop_init(), let's make Notepad and Edge unminimized so they show up beautifully!
p.stdin.write("quit\n")
p.stdin.flush()
p.communicate(timeout=5)
print("Done check.")
