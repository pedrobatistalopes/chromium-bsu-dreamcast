#!/usr/bin/env python3
"""Independent stdlib PNG reference vs the actual CPU loader, all 65 assets.
Does not execute SH-4, GLdc upload, PVR sampling, or claim visual validation.
"""
from pathlib import Path
import csv,struct,zlib,subprocess,hashlib,math,random
root=Path(__file__).resolve().parents[2]; dc=root/'dreamcast'; out=dc/'build/checks';out.mkdir(parents=True,exist_ok=True)
cmd=['g++','-std=c++11','-O2','-Wall','-Wextra','-DLODEPNG_NO_COMPILE_ENCODER','-DLODEPNG_NO_COMPILE_ANCILLARY_CHUNKS','-I'+str(dc/'platform'),'-I'+str(dc/'vendor/lodepng'),str(dc/'checks/pixel_probe.cpp'),str(dc/'platform/TexturePixels.cpp'),str(dc/'platform/SphereMap.cpp'),str(dc/'vendor/lodepng/lodepng.cpp'),'-o',str(out/'pixel_probe')]
subprocess.run(cmd,check=True)
subprocess.run([str(out/'pixel_probe'),'sphere'],check=True)
# Independent normal transform via Gauss-Jordan inverse, not the C++ cofactors.
rng=random.Random(9161);records=[];reference_uv=[]
def unit(v):
    length=math.sqrt(sum(x*x for x in v));return [x/length for x in v]
for _ in range(128):
    a=rng.uniform(-3,3);c=math.cos(a);s=math.sin(a);sx,sy,sz=[rng.uniform(.4,3) for _ in range(3)]
    m=[c*sx,0,-s*sx,0,0,sy,0,0,s*sz,0,c*sz,0,rng.uniform(-1,1),rng.uniform(-1,1),-5,1]
    p=[rng.uniform(-2,2) for _ in range(3)];n=unit([rng.uniform(-1,1) for _ in range(3)])
    rows=[[m[j*4+i] for j in range(3)]+[int(i==j) for j in range(3)] for i in range(3)]
    for i in range(3):
        pivot=max(range(i,3),key=lambda k:abs(rows[k][i]));rows[i],rows[pivot]=rows[pivot],rows[i]
        divisor=rows[i][i];rows[i]=[x/divisor for x in rows[i]]
        for j in range(3):
            if j!=i:
                factor=rows[j][i];rows[j]=[v-factor*u for v,u in zip(rows[j],rows[i])]
    normal=unit([sum(rows[j][3+i]*n[j] for j in range(3)) for i in range(3)])
    eye=unit([sum(m[j*4+i]*p[j] for j in range(3))+m[12+i] for i in range(3)])
    dot=sum(x*y for x,y in zip(eye,normal));r=[x-2*dot*y for x,y in zip(eye,normal)]
    denom=2*math.sqrt(r[0]**2+r[1]**2+(r[2]+1)**2)
    reference_uv.extend([r[0]/denom+.5,r[1]/denom+.5]);records.extend(m+p+n)
data=subprocess.check_output([str(out/'pixel_probe'),'--sphere-batch'],input=struct.pack('='+str(len(records))+'f',*records))
actual=struct.unpack('=256f',data)
assert max(abs(a-b) for a,b in zip(actual,reference_uv))<3e-5

def reference(p):
    b=p.read_bytes();pos=8;idat=b'';trns=None
    while pos<len(b):
        size=struct.unpack_from('>I',b,pos)[0];typ=b[pos+4:pos+8];d=b[pos+8:pos+8+size];pos+=size+12
        if typ==b'IHDR':w,h,depth,color,compression,filter_,interlace=struct.unpack('>IIBBBBB',d)
        if typ==b'IDAT':idat+=d
        if typ==b'tRNS':trns=d
    assert depth in (8,16) and color in (0,2,4,6) and interlace==0
    channels={0:1,2:3,4:2,6:4}[color];bpp=channels*(depth//8);stride=w*bpp
    raw=zlib.decompress(idat);prev=bytearray(stride);rgba=bytearray();at=0
    for y in range(h):
        filt=raw[at];row=bytearray(raw[at+1:at+1+stride]);at+=stride+1
        for x in range(stride):
            a=row[x-bpp] if x>=bpp else 0;b_=prev[x];c=prev[x-bpp] if x>=bpp else 0
            if filt==1:prediction=a
            elif filt==2:prediction=b_
            elif filt==3:prediction=(a+b_)//2
            elif filt==4:
                v=a+b_-c;dist=[abs(v-a),abs(v-b_),abs(v-c)];prediction=[a,b_,c][dist.index(min(dist))]
            else:assert filt==0;prediction=0
            row[x]=(row[x]+prediction)&255
        for x in range(w):
            sample=row[x*bpp:(x+1)*bpp:depth//8]
            if color==0:r=g=b_=sample[0];a=255
            elif color==2:r,g,b_=sample;a=255
            elif color==4:r=g=b_=sample[0];a=sample[1]
            else:r,g,b_,a=sample
            assert trns is None, 'Add transparency-key reference before testing new assets'
            rgba.extend([r,g,b_,a])
        prev=row
    return w,h,rgba
report=[]
for p in sorted((root/'data/png').glob('*.png')):
    w,h,expected=reference(p)
    for mode in range(5):
        repeat=p.name=='gndMetalBlip.png';mip=p.name in ('shields.png','reflect.png')
        result=subprocess.check_output([str(out/'pixel_probe'),str(p),str(mode),str(int(repeat)),str(int(mip))])
        iw,ih,pw,ph=struct.unpack_from('=4I',result);assert (iw,ih)==(w,h)
        rgba=bytearray(expected)
        for i in range(0,len(rgba),4):
            if mode==0:rgba[i+3]=255
            elif mode>=2:rgba[i+3]=min(255,sum(rgba[i:i+3])//(mode-1))
        actual=result[16:16+w*h*4];assert actual==rgba,(p.name,mode,'RGBA mismatch')
        storage=result[16+w*h*4:];assert len(storage)==pw*ph*4
        assert pw>=8 and ph>=8 and pw&(pw-1)==0 and ph&(ph-1)==0
        if mip:assert pw==ph
        # Check every storage pixel, including alpha, padding and sub-8 repeat expansion.
        for y in range(ph):
            for x in range(pw):
                sx=x*w//pw if repeat else min(x,w-1);sy=y*h//ph if repeat else min(y,h-1)
                a=(y*pw+x)*4;b=(sy*w+sx)*4
                assert storage[a:a+4]==rgba[b:b+4],(p.name,mode,x,y)
        if mode==1:report.append(dict(path=str(p.relative_to(root)),width=w,height=h,storage_width=pw,storage_height=ph,mipmaps=int(mip),rgba_sha256=hashlib.sha256(actual).hexdigest(),pvr_base_bytes=pw*ph*2))
with (out/'pixels.csv').open('w',newline='') as f:
    writer=csv.DictWriter(f,fieldnames=list(report[0]));writer.writeheader();writer.writerows(report)
# Decoder must reject broken/missing files rather than return a texture handle.
bad=out/'invalid.png';bad.write_bytes(b'not a PNG')
for p in (bad,out/'missing.png'):
    assert subprocess.run([str(out/'pixel_probe'),str(p),'1','0','0'],capture_output=True).returncode!=0
print('PASS: 65 PNG x 5 alpha modes = 325 cases; independent RGBA reference, padding, square mip storage, invalid input, 128 sphere-map cases with inverse-transpose reference.')
print('CPU checks only. GLdc upload, framebuffer transparency and Flycast have NOT been executed.')
