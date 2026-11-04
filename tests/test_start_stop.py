"""Execute production input logic with mocked pins using MATLAB's LCC64."""
from pathlib import Path
import re
import subprocess
import tempfile
import sys
ROOT = Path(__file__).resolve().parents[1]
BIN = Path('D:/Program Files/MATLAB/R2024b/sys/lcc64/lcc64/bin')
source = (ROOT/'src/IO.c').read_bytes().decode('latin1')
if '--baseline' in sys.argv:
    source = subprocess.check_output(['git', 'show', 'HEAD:src/IO.c'], cwd=ROOT).decode('latin1')
source = '\n'.join(x for x in source.splitlines() if not x.startswith('#include'))
source = source[:source.index('if(!INPUT_READY)')] + '\n}\n'
source = re.sub(r'/\*.*?\*/|//[^\n]*', '', source, flags=re.S)
relay = (ROOT/'src/RelayFlow.c').read_bytes().decode('latin1')
guard = re.search(r'if\((Input.Start && !Input.Stop.*?)\)\s*\{', relay, re.S)[1]
source += '\nunsigned int CanStart(void) { return '+guard+'; }\n'
if 'StartReleaseRequired' in relay:
    cancel = re.search(r'    if\(Functionswitch.singlestart && INPUT_START && step11 == 2\)\s*Input.Stop = 1;', relay)[0]
    source += '\nvoid CancelDelay(void) { '+cancel+' }\n'
cases = r'''
unsigned int i;
Functionswitch.singlestart = 0;
x1 = 1; x2 = 0; step11 = 1;
for(i=0;i<12;i++) IORead();
x1 = 0;
for(i=0;i<35;i++) { IORead(); if(Input.Start) return 1; }
x1 = 1; x2 = 1;
for(i=0;i<15;i++) IORead();
x1 = 0;
for(i=0;i<12;i++) IORead();
if(!Input.Start) return 2;
'''
extra = ROOT/'tests/start_stop_extra.inc'
if extra.exists(): cases += extra.read_text()
harness = r'''
typedef struct { unsigned int Start, Stop, Ready; } tInput;
struct { unsigned int singlestart, FBstart; } Functionswitch;
unsigned int step11, x1, x2;
struct { unsigned int SaveParams[62]; } MainParams;
#define INPUT_START x1
#define INPUT_STOP x2
SOURCE
int main(void) {
CASES
return 0;
}
'''.replace('SOURCE', source).replace('CASES', cases)
with tempfile.TemporaryDirectory(prefix='start-stop-') as tmp:
    tmp = Path(tmp)
    (tmp/'test.c').write_bytes(harness.encode('latin1'))
    for cmd in ([str(BIN/'lcc64.exe'), '-I'+str(BIN.parent/'include64'), '-c', 'test.c'],
                [str(BIN/'lcclnk64.exe'), '-L'+str(BIN.parent/'lib64'), 'test.obj', '-o', 'test.exe'],
                [str(tmp/'test.exe')]):
        p = subprocess.run(cmd, cwd=tmp, capture_output=True, text=True)
        print(p.stdout, p.stderr, end='')
        assert p.returncode == 0, ('regression/compile failure', p.returncode)
print('PASS: production input logic, mocked pins')
