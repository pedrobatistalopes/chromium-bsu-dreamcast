#!/usr/bin/env python3
"""Copy the recorded installed SDL2 dependency into the project, never into KOS."""
from pathlib import Path
import hashlib,json,shutil
root=Path(__file__).resolve().parents[1]
lock=json.loads((root/'sdl2-snapshot.lock.json').read_text())
source=Path(lock['source'])
for rel,want in lock['files'].items():
    src=source/rel;dst=root/'prefix'/rel
    if hashlib.sha256(src.read_bytes()).hexdigest()!=want:
        raise SystemExit(f'Installed SDL2 snapshot changed: {src}; review before copying')
    if dst.exists() and hashlib.sha256(dst.read_bytes()).hexdigest()!=want:
        raise SystemExit(f'Refusing to overwrite different project dependency: {dst}')
    dst.parent.mkdir(parents=True,exist_ok=True)
    if not dst.exists():shutil.copyfile(src,dst)
print(f"SDL2: {len(lock['files'])} verified files in dreamcast/prefix; OpenGL is DISABLED, native KOS/GLdc video only.")
