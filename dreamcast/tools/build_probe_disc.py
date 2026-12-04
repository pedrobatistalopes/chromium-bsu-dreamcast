#!/usr/bin/env python3
"""Package the standalone KOS CD filesystem probe with Chromium's assets."""
from pathlib import Path
import os
import subprocess

root = Path(__file__).resolve().parents[2]
build = root / "dreamcast" / "build"
tool = Path(os.environ.get("DC_MKDCDISC", "/home/pedro/Dreamcast/mkdcdisc-main/builddir/mkdcdisc"))
out = build / "cdrom-probe-gdi"
out.mkdir(parents=True, exist_ok=True)
temp = build / "mkdcdisc-probe-temp"
temp.mkdir(parents=True, exist_ok=True)
cmd = [str(tool), "-F", "gdi", "--gdi-truncate", "--gdi-sector-size", "2352",
       "--allow-overwrite", "-e", str(build / "diagnostics" / "cdrom-probe.elf"),
       "--gdi-lda-directory-contents", str(build / "disc-root"),
       "-o", str(out / "cdrom-probe.gdi"),
       "--temp-dir", str(temp), "-n", "KOS CD Read Probe",
       "-a", "Chromium B.S.U. Dreamcast diagnostics"]
subprocess.run(cmd, check=True, cwd=build)
