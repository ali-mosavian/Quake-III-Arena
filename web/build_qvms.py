#!/usr/bin/env python3
"""Compile the original GPL game modules with the original lcc and q3asm tools."""
from pathlib import Path
import subprocess, shutil
ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / 'build-host'
OUT = ROOT / 'build-wasm'
def run(*args, **kw):
    subprocess.run([str(a) for a in args], check=True, **kw)
for folder, manifest, output in [('game','game','qagame'),('cgame','cgame','cgame'),('q3_ui','ui','ui')]:
    work = OUT / 'qvm-asm' / output
    work.mkdir(parents=True, exist_ok=True)
    objects = []
    for name in (ROOT / 'code' / folder / (manifest+'.q3asm')).read_text().splitlines()[1:]:
        name = name.strip()
        if not name: continue
        if name.startswith('..'):
            asm = ROOT / 'code' / folder / (name[3:]+'.asm')
            if not asm.exists(): asm = ROOT / 'code' / ('ui' if folder=='q3_ui' else folder) / ({'game':'g','cgame':'cg','q3_ui':'ui'}[folder]+'_syscalls.asm')
            objects.append(asm)
            continue
        src = ROOT / 'code' / folder / (name+'.c')
        if not src.exists(): src = ROOT / 'code/game' / (name+'.c')
        pre = work / (name+'.i')
        asm = work / (name+'.asm')
        with pre.open('wb') as f:
            run(HOST/'cpp', '-I'+str(ROOT/'code/ui'), '-I'+str(ROOT/'code/q3_ui'), '-DQ3_VM', '-D__LCC__', '-I'+str(ROOT/'code/qcommon'), '-I'+str(ROOT/'code/game'), src, stdout=f)
        run(HOST/'rcc', '-target=bytecode', pre, asm)
        objects.append(asm)
    dest=OUT/'demoq3/vm'/output
    dest.parent.mkdir(parents=True,exist_ok=True)
    run(HOST/'q3asm','-o',dest,*objects)

import zipfile
with zipfile.ZipFile(OUT/'demoq3/pak1.pk3','w',zipfile.ZIP_DEFLATED) as pak:
    for name in ('cgame','qagame','ui'):
        pak.write(OUT/'demoq3/vm'/(name+'.qvm'),'vm/'+name+'.qvm')
