#!/usr/bin/env python3
"""Attempt every selected original translation unit; preserve real SH-4 errors."""
import csv, json, os, shlex, subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[2]; dc=root/'dreamcast'; build=dc/'build'; logs=build/'logs'
logs.mkdir(parents=True,exist_ok=True)
# Read explicit module list from make's database instead of duplicating it.
r=subprocess.run(['make','-f',str(dc/'Makefile'),'-pn'],capture_output=True,text=True)
line=next(x for x in r.stdout.splitlines() if x.startswith('MODULES := '))
modules=line.split(':=',1)[1].split(); results=[]
for name in modules:
    target=str(build/'obj'/f'{name}.o')
    cmd=['make','-B','-f',str(dc/'Makefile'),target]
    run=subprocess.run(cmd,cwd=root,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    (logs/f'{name}.log').write_text(run.stdout)
    results.append(dict(module=f'src/{name}.cpp',status='OK' if run.returncode==0 else 'ERROR',log=f'dreamcast/build/logs/{name}.log'))
    print(results[-1]['status'],name,flush=True)
with (build/'compilation.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=['module','status','log']);w.writeheader();w.writerows(results)
(build/'environment.json').write_text(json.dumps({k:os.environ.get(k) for k in ['KOS_BASE','KOS_CCPLUS','KOS_CFLAGS','KOS_CPPFLAGS','KOS_SH4_PRECISION']},indent=2)+'\n')
print(f"{sum(x['status']=='OK' for x in results)}/{len(results)} original modules compiled; no link attempted.")
raise SystemExit(any(x['status']=='ERROR' for x in results))
