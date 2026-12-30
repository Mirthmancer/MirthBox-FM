"""Acquire pinned public SDK archives without needing a recursive checkout."""

from pathlib import Path
import hashlib, shutil, subprocess, tarfile, tempfile

ROOT = Path(__file__).resolve().parents[1]
SDK = ROOT / ".sdk"
BASE = SDK / "base"
SOURCES = [
    (
        "tidelands/fm1-base",
        "7bc43d485ee4bc3e2735f05beab88d5e897e4940",
        "3cdd0e6307297931d66d512587081cf21dfed845adcf85a33c4abb304263d94f",
        BASE,
    ),
    (
        "hugelton/felucca-bsp",
        "e2b245b032017b5978aca1dcdffe2be7933d0f48",
        "ebc098928bd0715972abaf3a10f9264e0da64c16dedbf3b7517a305ab45c0407",
        BASE / "bsp",
    ),
]
AC79 = {
    "uboot.boot": "4e3b4c220dc96641cb5a723f41e68ce41d5261ae9434bb33fbd7f2c59976ded4",
    "cfg_tool.bin": "276579954f076886a6a7694f65dc71c034a63a2c204b76749065c0ac7b010d1b",
    "cfg/eq_cfg_hw.bin": "41167491bffed4651750719c973d2758adeb9021a5670d02d6a53c85ed80ea7d",
}


def fetch(url, dest, digest):
    if dest.exists() and hashlib.sha256(dest.read_bytes()).hexdigest() == digest:
        return
    dest.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=dest.parent) as tmp:
        subprocess.run(
            ["curl", "-fsSL", "--proto", "=https", "--retry", "2", url],
            stdout=tmp,
            check=True,
        )
        tmp.seek(0)
        if hashlib.sha256(tmp.read()).hexdigest() != digest:
            raise SystemExit(f"Unexpected digest for {dest.name}")
        shutil.copyfile(tmp.name, dest)


def setup(device=False):
    for repo, rev, digest, dest in SOURCES:
        pin = dest / ".source-pin"
        if pin.exists() and pin.read_text() == rev:
            continue
        if dest.exists() and any(dest.iterdir()):
            raise SystemExit(f"Unexpected source in {dest}. Move the old cache aside.")
        archive = SDK / "cache" / (rev + ".tgz")
        fetch(f"https://api.github.com/repos/{repo}/tarball/{rev}", archive, digest)
        with tempfile.TemporaryDirectory(dir=SDK) as tmp:
            with tarfile.open(archive) as data:
                data.extractall(tmp, filter="data")
            (tree,) = Path(tmp).iterdir()
            shutil.copytree(tree, dest, dirs_exist_ok=True)
        pin.write_text(rev)
    if device:
        for filename, digest in AC79.items():
            path = "cpu/wl82/tools/" + filename
            fetch(
                "https://raw.githubusercontent.com/amitv87/fw-AC79_AIoT_SDK/ffbb2a8d925682ba6880d643a83a63ee0691ec09/"
                + path,
                SDK / "ac79" / path,
                digest,
            )


if __name__ == "__main__":
    import sys

    setup("package" in sys.argv)
