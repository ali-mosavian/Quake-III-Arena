#!/usr/bin/env python3
"""Download and extract original demo data without executing the installer."""
from pathlib import Path
import hashlib, io, tarfile, urllib.request
ROOT = Path(__file__).resolve().parents[1]
URL = 'https://ftp.gwdg.de/pub/misc/ftp.idsoftware.com/idstuff/quake3/linux/linuxq3ademo-1.11-6.x86.gz.sh'
SHA256 = '64dee3f69b6e792d1da4fe0ac98fedc7eb1e37ea1027fb609a9fadd06150a4ec'
cache = ROOT/'.cache/demo-installer.sh'
cache.parent.mkdir(parents=True, exist_ok=True)
if not cache.exists(): urllib.request.urlretrieve(URL, cache)
data = cache.read_bytes()
if hashlib.sha256(data).hexdigest() != SHA256:
    raise SystemExit('Demo installer checksum mismatch; remove .cache/demo-installer.sh and retry.')
archive = data.split(b'\n',164)[164]
out = ROOT/'build-wasm'
with tarfile.open(fileobj=io.BytesIO(archive),mode='r:gz') as tar:
    for src, dst in [('demoq3/pak0.pk3','demoq3/pak0.pk3'),('Help/Q3A_EULA.txt','DEMO-LICENSE.txt')]:
        target=out/dst
        target.parent.mkdir(parents=True,exist_ok=True)
        target.write_bytes(tar.extractfile(src).read())
print('Verified original demo assets and EULA in', out)
