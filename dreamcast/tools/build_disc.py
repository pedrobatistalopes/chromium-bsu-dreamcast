#!/usr/bin/env python3
"""Package the Dreamcast executable and original resources."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
dc = root / 'dreamcast'
build = dc / 'build'


def stage_resources(disc):
    disc.mkdir(parents=True, exist_ok=True)
    shutil.copytree(root / 'data', disc / 'data', dirs_exist_ok=True)
    shutil.copytree(dc / 'assets/fonts', disc / 'fonts', dirs_exist_ok=True)
    shutil.copytree(dc / 'assets/licenses', disc / 'licenses', dirs_exist_ok=True)
    for name in ('COPYING', 'AUTHORS'):
        shutil.copy2(root / name, disc / name)


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--format', choices=('gdi', 'cdi'), default='gdi')
args = parser.parse_args()
exe = Path(os.environ.get(
    'DC_MKDCDISC', shutil.which('mkdcdisc') or '/home/pedro/Dreamcast/mkdcdisc-main/builddir/mkdcdisc'
)).resolve()
if not exe.is_file():
    raise SystemExit('Set DC_MKDCDISC to the mkdcdisc executable')

if args.format == 'cdi':
    output = build / 'cdi' / 'chromium-bsu-aica-menu-compact.cdi'
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='mkdcdisc-', dir=output.parent) as work:
        staging = Path(work)
        disc = staging / 'disc-root'
        stage_resources(disc)
        image = staging / output.name
        subprocess.run([
            str(exe), '-F', 'cdi', '-L', 'audio-data', '-N',
            '-e', str(build / 'chromium-bsu.elf'), '-D', str(disc),
            '--temp-dir', work, '-n', 'Chromium B.S.U. 0.9.16.1 DC',
            '-a', 'Chromium B.S.U.', '-o', str(image),
        ], check=True)
        image.replace(output)
    print(f'CDI: {output}')
    raise SystemExit(0)

disc = build / 'disc-root'
stage_resources(disc)
out=build/'gdi';out.mkdir(parents=True,exist_ok=True);temp=build/'mkdcdisc-temp';temp.mkdir(exist_ok=True)
# KOS 2.2.3's ISO9660 VFS mounts the low-density session at /cd. Keep the
# original resource tree there; mkdcdisc still places 1ST_READ.BIN in HD.
cmd=[str(exe),'-F','gdi','--gdi-truncate','--gdi-sector-size','2352','--allow-overwrite','-e',str(build/'chromium-bsu.elf'),'--gdi-lda-directory-contents',str(disc),'-o',str(out/'chromium-bsu.gdi'),'--temp-dir',str(temp),'-n','Chromium B.S.U. 0.9.16.1 DC','-a','Chromium B.S.U.']
subprocess.run(cmd,check=True,cwd=build)
artifacts=[build/'chromium-bsu.elf',build/'chromium-bsu.map']+sorted(out.iterdir())
report={'warning':'Truncated GDI for emulator/ODE; not standard GD-ROM; boot not certified','files':{str(p.relative_to(root)):{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in artifacts if p.is_file()},'disc_contents':{str(p.relative_to(disc)):hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(disc.rglob('*')) if p.is_file()}}
(build/'artifacts.json').write_text(json.dumps(report,indent=2)+'\n')
