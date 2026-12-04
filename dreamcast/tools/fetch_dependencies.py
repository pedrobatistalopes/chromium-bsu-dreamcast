#!/usr/bin/env python3
"""Fetch locked sources into dreamcast/vendor only; never install in KOS."""
import json, subprocess
from pathlib import Path
dc=Path(__file__).resolve().parents[1]
for dep in json.loads((dc/'dependencies.lock.json').read_text()).values():
    dst=dc/dep['directory']
    if not dst.exists():
        dst.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(['git','init',str(dst)],check=True)
        subprocess.run(['git','-C',str(dst),'remote','add','origin',dep['url']],check=True)
        subprocess.run(['git','-C',str(dst),'fetch','--depth','1','origin',dep['commit']],check=True)
        subprocess.run(['git','-C',str(dst),'checkout','--detach',dep['commit']],check=True)
    actual=subprocess.check_output(['git','-C',str(dst),'rev-parse','HEAD'],text=True).strip()
    if actual != dep['commit']:
        raise SystemExit(f'{dst}: unexpected commit {actual}; refusing to change existing checkout')
    if 'patch' in dep:
        patch = str(dc / dep['patch'])
        apply = ['git', '-C', str(dst), 'apply']
        already_applied = subprocess.run(
            apply + ['--reverse', '--check', patch],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
        ).returncode == 0
        if not already_applied:
            subprocess.run(apply + [patch], check=True)
    print(f'{dst}: {actual}')
