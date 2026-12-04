#!/usr/bin/env python3
"""Validate all packaged file bytes through ISO9660/Rock Ridge, no boot claims."""
from pathlib import Path
import argparse,struct,hashlib,json,shlex
root=Path(__file__).resolve().parents[2];build=root/'dreamcast/build'
parser=argparse.ArgumentParser();parser.add_argument('--gdi',type=Path,default=build/'gdi/chromium-bsu.gdi');parser.add_argument('--track',choices=('low','high'),default='high',help='which ISO9660 data track to validate');parser.add_argument('--boot-only',action='store_true',help='validate only 1ST_READ.BIN on the high-density ISO');args=parser.parse_args();gdi=args.gdi.resolve()
lines=gdi.read_text().splitlines();tracks=[shlex.split(line) for line in lines[1:]]
track=tracks[0] if args.track=='low' else tracks[-1];base=int(track[1]);sector_size=int(track[3]);assert sector_size in (2048,2352)
user_offset=16 if sector_size==2352 else 0
stream=(gdi.parent/track[4]).open('rb')
def read(extent,size):
    remaining=size;lba=extent-base;chunks=[]
    while remaining:
        stream.seek(lba*sector_size+user_offset)
        chunk=stream.read(min(remaining,2048))
        if not chunk:break
        chunks.append(chunk);remaining-=len(chunk);lba+=1
    return b''.join(chunks)
volume=read(base+16,2048);assert volume[1:6]==b'CD001'
root_record=volume[156:190];files={}
def walk(extent,size,parent=''):
    data=read(extent,size);at=0
    while at<len(data):
        count=data[at]
        if not count:at=(at//2048+1)*2048;continue
        r=data[at:at+count];at+=count
        n=r[32];ident=r[33:33+n]
        if ident in (b'\0',b'\1'):continue
        name=ident.decode().split(';')[0];pos=33+n
        if pos%2:pos+=1
        rr=[]
        while pos+4<=len(r):
            length=r[pos+2]
            if length<4:break
            if r[pos:pos+2]==b'NM':rr.append(r[pos+5:pos+length].decode('utf-8'))
            pos+=length
        if rr:name=''.join(rr)
        extent=struct.unpack_from('<I',r,2)[0];size=struct.unpack_from('<I',r,10)[0];path=parent+name
        if r[25]&2:walk(extent,size,path+'/')
        else:files[path.casefold()]=(extent,size)
walk(struct.unpack_from('<I',root_record,2)[0],struct.unpack_from('<I',root_record,10)[0])
manifest=json.loads((build/'artifacts.json').read_text())
if not args.boot_only:
    for name,want in manifest['disc_contents'].items():
        assert name.casefold() in files,('missing Rock Ridge path',name)
        extent,size=files[name.casefold()];assert hashlib.sha256(read(extent,size)).hexdigest()==want,name
if args.track=='high':assert '1st_read.bin' in files
if not args.boot_only:
    hero=files.get('data/png/hero.png')
    assert hero and hashlib.sha256(read(*hero)).hexdigest()==manifest['disc_contents']['data/png/hero.png']
print(f"PASS: {'1ST_READ.BIN boot ISO' if args.boot_only else str(len(manifest['disc_contents']))+' packaged files'} byte-verified on {args.track}-density ISO using Rock Ridge paths; {'no runtime validation implied.' if args.boot_only else 'data/png/hero.png present; no runtime validation implied.'}")
