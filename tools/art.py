"""Compile source PNGs to palette indices for the FM-1 display."""

from pathlib import Path
import sys
from PIL import Image

root = Path(__file__).resolve().parents[1]


def compile_sprite(out, name, width, height=None, margin=0):
    src = Image.open(root / "assets" / (name + ".png")).convert("RGBA")
    src = src.crop(src.getbbox())
    height = height or round(width * src.height / src.width)
    src = src.resize((width, height), Image.Resampling.LANCZOS)
    image = Image.new("RGB", src.size, (6, 2, 16))
    image.paste(src, mask=src.getchannel("A"))
    indexed = image.quantize(255, dither=Image.Dither.NONE)
    pal = indexed.getpalette()
    values = [
        ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
        for r, g, b in zip(pal[::3], pal[1::3], pal[2::3])
    ]
    out.write(
        f"static const uint16_t mm_{name}_pal[256]={{"
        + ",".join(map(str, values))
        + "};\n"
    )
    pixels = list(indexed.tobytes())
    out.write(f"#define MM_{name.upper()}_H {height}\n")
    out.write(f"static const uint8_t mm_{name}[{height}][{width}]={{\n")
    for y in range(height):
        out.write(
            "{" + ",".join(map(str, pixels[y * width : (y + 1) * width])) + "},\n"
        )
    out.write("};\n")


with Path(sys.argv[1]).open("w") as output:
    for spec in [
        ("circle", 228, 228),
        ("sigil", 186, 186),
        ("eye", 228),
        ("olive", 72, 218),
        ("delphinium", 66, 218),
        ("spiral", 150, 150),
    ]:
        compile_sprite(output, *spec)

# Export the same public parameter manifest for C and external controllers.
import json

controls = json.loads((root / "app/controls.json").read_text())
with Path(sys.argv[1]).with_name("controls.h").open("w") as fp:
    for key, values in controls.items():
        ty = "char *const" if isinstance(values[0], str) else "uint8_t"
        name = "mm_defaults_v1" if key == "defaults" else key
        fp.write(
            f"static const {ty} {name}[] = {{"
            + ", ".join(map(json.dumps, values))
            + "};\n"
        )
