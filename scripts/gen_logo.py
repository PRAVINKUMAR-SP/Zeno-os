from PIL import Image
import os

SRC = "/mnt/c/Users/pravi/.gemini/antigravity/brain/4627db70-04bb-4220-963f-e2cee462859f/.user_uploaded/media_1795927435434_d41d3e54.png"
DEST = "/mnt/c/Users/pravi/OneDrive/Desktop/Zeno~OS/kernel/graphics/zeno_banner.h"

img = Image.open(SRC).convert("RGBA")
# Target dimensions: 270 width, 90 height
w, h = 270, 90
img = img.resize((w, h), Image.Resampling.LANCZOS)

pixels = list(img.getdata())

with open(DEST, "w") as f:
    f.write("#ifndef ZENO_BANNER_H\n")
    f.write("#define ZENO_BANNER_H\n\n")
    f.write("#include <stdint.h>\n\n")
    f.write(f"#define LOGO_BANNER_W {w}\n")
    f.write(f"#define LOGO_BANNER_H {h}\n\n")
    f.write("static const uint32_t zeno_logo_banner[LOGO_BANNER_W * LOGO_BANNER_H] = {\n")
    
    line = "    "
    for idx, (r, g, b, a) in enumerate(pixels):
        val = (a << 24) | (r << 16) | (g << 8) | b
        line += f"0x{val:08X}U, "
        if (idx + 1) % 8 == 0:
            f.write(line + "\n")
            line = "    "
    if line.strip():
        f.write(line + "\n")
    f.write("};\n\n")
    f.write("#endif /* ZENO_BANNER_H */\n")

print(f"Generated {DEST}: {w}x{h} ({len(pixels)} pixels)")
