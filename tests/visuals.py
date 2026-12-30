"""Compare an isolated input against an identical muted scene at the same instant."""

from pathlib import Path
import subprocess
from PIL import Image, ImageChops
from cues import cc

out = Path("app/build/host")
host = str(out / "mirthmancer_host")
for scene in range(6):
    reference = None
    for active in range(-1, 4):
        actions = ["wait 700", cc(7, scene)]
        actions += [cc(24 + 4 * scene + j, 100 if active == j else 0) for j in range(4)]
        actions += [
            "wav comparison.wav",
            cc(60, 0),
            "wait 100",
            "key 0 down",
            "wait 250",
            "key 1 down",
            cc(61, 95),
            "wait 100",
            "shot isolated.png",
            "wavstop",
        ]
        script = out / "isolated.txt"
        script.write_text("\n".join(actions) + "\n")
        subprocess.run(
            [host, str(script), str(out)], check=True, stdout=subprocess.DEVNULL
        )
        image = Image.open(out / "isolated.png").convert("RGB")
        if reference is None:
            reference = image
            audio = (out / "comparison.wav").read_bytes()
        else:
            assert (out / "comparison.wav").read_bytes() == audio
            assert ImageChops.difference(image, reference).getbbox(), (scene, active)
print("All 24 isolated visual inputs changed the simulated LCD")

for role in range(2):
    results = set()
    for preset in range(6):
        actions = [
            "wait 600",
            cc(3 * role, preset),
            cc(3 * role + 2, 0),
            "wait 500",
            "wav preset.wav",
            "key " + str(role) + " down",
            "wait 500",
            "wavstop",
            "expect peak_db_min -40",
        ]
        script = out / "spectrum.txt"
        script.write_text("\n".join(actions) + "\n")
        subprocess.run(
            [host, str(script), str(out)], check=True, stdout=subprocess.DEVNULL
        )
        results.add((out / "preset.wav").read_bytes())
    assert len(results) == 6
print("Twelve audible presets and bit-identical synth output across visual mixes")
