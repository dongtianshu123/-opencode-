"""Compile/link all production sources in a temporary directory with C30."""
from pathlib import Path
import subprocess
import tempfile
ROOT = Path(__file__).resolve().parents[1]
CC = str(Path(r'C:/Program Files (x86)/Microchip/mplabc30/v3.25/bin/pic30-gcc.exe'))
with tempfile.TemporaryDirectory(prefix='mps-build-') as tmp:
    tmp = Path(tmp)
    objects = []
    for src in sorted((ROOT/'src').iterdir()):
        if src.suffix.lower() not in ('.c', '.s'): continue
        obj = tmp/(src.stem+'.o')
        p = subprocess.run([CC, '-mcpu=30F5011', '-I'+str(ROOT/'h'), '-c', str(src), '-o', str(obj)], capture_output=True, text=True)
        if p.returncode: raise RuntimeError(p.stdout+p.stderr)
        objects.append(str(obj))
    p = subprocess.run([CC, '-mcpu=30F5011', *objects, '-Wl,-T'+str(ROOT/'gld/p30f5011.gld'), '-Wl,--report-mem', '-o', str(tmp/'check.cof')], capture_output=True, text=True)
    print(p.stdout+p.stderr)
    assert p.returncode == 0
    print('PASS: full production C30 compile and link (temporary artifacts only)')
