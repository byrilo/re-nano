"""Create the two Re:Nano images using only Python and a stock FiiO image."""
from pathlib import Path
import hashlib
import os
import subprocess
import sys
from tempfile import TemporaryDirectory

def run(tool, *args, output=None):
    subprocess.run([sys.executable, "-X", "utf8", tool + ".py", *args],
                   stdout=output or subprocess.DEVNULL, check=True)

def verify(path, expected):
    if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
        sys.exit("SHA-256 mismatch: " + str(path))

def main():
    os.chdir(Path(__file__).resolve().parent)
    stock = Path("NANOV300.IMG")
    if not stock.is_file():
        sys.exit("Place the official FiiO V3.0.0 NANOV300.IMG next to apply.py")
    verify(stock, "5970e2653fc098c6e85601f1a5701140fe9c23c2e58a2d022af749c86e342780")
    builds = [
        ("Custom", "20270119", "a68caec169253f5eea1cf862002220c2e7d1529c2f812f95c571ee5329a3717a"),
        ("Recovery", "20270120", "c99d5d2c9a91c9f7d17c32ae13a0616b84d55d865084d6da78f1f68db422079d"),
    ]
    with TemporaryDirectory(dir=".") as tmp:
        stage = Path(tmp) / "menu.patch"
        with stage.open("wb") as f:
            run("menu_stage", stock, output=f)
        for folder, date, digest in builds:
            dst = Path(folder) / stock.name
            if not dst.exists():
                patches = ["@" + str(stage), "@re-nano.patch"] if folder == "Custom" else []
                img = Path(tmp) / folder
                run("rknano_fw", "patch", stock, img, "--date", date, *patches)
                run("rknano_fw", "crc", img)
                verify(img, digest)
                dst.parent.mkdir(exist_ok=True)
                with dst.open("xb") as f:
                    f.write(img.read_bytes())
            verify(dst, digest)
            print("OK", dst)

if __name__ == "__main__":
    main()
