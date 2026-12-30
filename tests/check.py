"""Public, offline input and score exchange checks against the actual host simulator."""

import json
import struct
import sys
from pathlib import Path
from PIL import Image

sys.path.insert(0, ".sdk/base/tools")
import fm1_companion as companion

out = Path("app/build/host")
screens = [
    Image.open(out / (s + ".png")).convert("RGB")
    for s in ["sigil", "invocation", "eye", "vortex", "flowers", "stars", "grid"]
]
assert all(im.size == (240, 240) for im in screens)
assert len({im.tobytes() for im in screens}) == len(screens)
assert screens[0].tobytes() == Image.open("docs/sigil.png").convert("RGB").tobytes()

params = json.loads(Path("app/controls.json").read_text())
data = bytearray(14980)
struct.pack_into("<4sIIIHH", data, 0, b"MMC1", 49, 1, 180000, 1200, 0)
data[20:68] = bytes(params["defaults"])
for i in range(1200):
    struct.pack_into(
        "<IHBBBBH", data, 580 + i * 12, i * 150, 120, 1, 60, 95, i % 2, i // 5
    )
link = companion.ServeLink([str(out / "mirthmancer_host"), "--serve", str(out)])
try:
    link.run(500)
    client = companion.Client(link, tries=1)
    assert client.hello()["name"] == "MirthMancer"
    assert len(client.files()) == 8
    for slot in range(8):
        data[4] = slot + 1
        client.write(slot, bytes(data))
        assert client.read(slot) == data
    prior = bytes(data)
    data[8] = 2
    client.write(7, bytes(data), stop_after=8192)
    assert client.read(7) == prior
    link.run(31000)
    client.write(7, bytes(data))
    assert client.read(7) == data
    print("Eight full slots, interrupted transfer and retry passed")
finally:
    link.close()
