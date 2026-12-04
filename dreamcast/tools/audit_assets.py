#!/usr/bin/env python3
"""Auditoria estática, sem compilador; execute da raiz do repositório."""
from pathlib import Path
import csv, hashlib, re, struct, wave, json
root = Path(__file__).resolve().parents[2]
out = root / 'dreamcast/docs'
def table(name, rows):
    with (out/name).open('w', newline='') as f:
        w=csv.DictWriter(f, fieldnames=list(rows[0])); w.writeheader(); w.writerows(rows)
rows=[]; images=[]; audio=[]; calls=[]
for p in sorted((root/'data').rglob('*')):
    if not p.is_file(): continue
    b=p.read_bytes(); name=str(p.relative_to(root))
    rows.append(dict(path=name, bytes=len(b), sha256=hashlib.sha256(b).hexdigest()))
    if p.suffix=='.png':
        w,h,depth,color=struct.unpack('>IIBB',b[16:26]); pw=1<<(w-1).bit_length(); ph=1<<(h-1).bit_length()
        images.append(dict(path=name,width=w,height=h,bit_depth=depth,color_type=color,rgba_bytes=w*h*4,pot16_bytes=pw*ph*2))
    if p.suffix=='.wav':
        with wave.open(str(p),'rb') as f:
            n,c,s,r=f.getnframes(),f.getnchannels(),f.getsampwidth(),f.getframerate()
            audio.append(dict(path=name,channels=c,bits=s*8,hz=r,frames=n,seconds=n/r,pcm_bytes=n*c*s,mixer22050_stereo16_bytes=round(n/r*22050)*4))
# Preserve newlines when removing comments; includes conditional backends, not a preprocessor.
for p in sorted((root/'src').glob('*')):
    if p.suffix not in ('.cpp','.h'): continue
    s=p.read_text(); s=re.sub(r'/\*.*?\*/|//[^\n]*',lambda m:'\n'*m[0].count('\n'),s,flags=re.S)
    for i,line in enumerate(s.splitlines(),1):
        for m in re.finditer(r'\b((?:gl|glu|glc|glut|al|alc|alut|SDL_|Mix_)[A-Z]\w*)\s*\(',line):
            calls.append(dict(symbol=m[1],path=str(p.relative_to(root)),line=i))
for name,data in [('ASSETS.csv',rows),('IMAGENS.csv',images),('AUDIO.csv',audio),('CHAMADAS.csv',calls)]: table(name,data)
print(json.dumps(dict(files=len(rows),png=len(images),wav=len(audio),disk_bytes=sum(x['bytes'] for x in rows),rgba_bytes=sum(x['rgba_bytes'] for x in images),pot16_bytes=sum(x['pot16_bytes'] for x in images),pcm_bytes=sum(x['pcm_bytes'] for x in audio),mixer_bytes=sum(x['mixer22050_stereo16_bytes'] for x in audio)),indent=2))
print(json.dumps(audio,indent=2))
print('GL symbols:', ', '.join(sorted({x['symbol'] for x in calls if x['symbol'].startswith(('gl','glu'))})))
