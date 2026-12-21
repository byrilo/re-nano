"""Bundle compiled patches only. Reconstruct the stock overlays on the user's PC."""
from pathlib import Path
import sys
import zipfile

paths = [Path(p) for p in sys.argv[1:]]
if not paths or paths[0].name == "menu_stage.patch" or not any(p.name == "daily_resume_main.patch" for p in paths):
    sys.exit("Use make package DAILY_MIX=1 GAPLOG=4")
lines = []
for p in paths:
    if p.suffix != ".patch" or p.name == "menu_stage.patch":
        sys.exit("Unexpected input " + str(p))
    for line in p.read_text(encoding="utf-8").splitlines():
        content = line.partition("#")[0].strip()
        if content:
            lines.append(content)
with zipfile.ZipFile("out/Re-Nano-dev.zip", "w", zipfile.ZIP_DEFLATED) as z:
    for name in ("README.md", "README.ru.md", "LICENSE", "UPSTREAM.md", "tools/apply.py",
                 "tools/menu_stage.py", "tools/rknano_fw.py"):
        z.write(name, Path(name).name)
    for asset in ("docs/nano/header.png", "docs/nano/install.png",
                  "docs/nano/mix.png", "docs/nano/recovery.png",
                  "docs/media/idle-preview.png", "docs/media/idle-cat.gif",
                  "docs/media/cat.png", "docs/media/tunnel.png",
                  "docs/media/city.png", "docs/media/orbit.png",
                  "docs/media/startup.gif", "docs/media/shutdown.gif",
                  "docs/media/nano-cat.png", "docs/media/nano-cat.gif",
                  "docs/media/nano-scene.png", "docs/media/nano-scene.gif"):
        z.write(asset)
    z.writestr("re-nano.patch", chr(10).join(lines) + chr(10))
