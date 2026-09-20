"""Execute production CurrentCheck using the C30 simulator and controlled time."""
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BIN = Path(r'C:/Program Files (x86)/Microchip/mplabc30/v3.25/bin')

def run(args, **kwargs):
    result = subprocess.run(args, capture_output=True, text=True, **kwargs)
    if result.returncode:
        raise RuntimeError(result.stdout + result.stderr)
    return result.stdout

source = (ROOT/'src/Current.c').read_bytes().decode('latin1')
prefix = source[:source.index('void AdcDescend(void)')]
prefix = '\n'.join(line for line in prefix.splitlines() if not line.startswith('#include'))
body = source[source.index('void CurrentCheck(void)'):]
harness = r'''
#include "variable.h"
PREFIX
BODY
volatile unsigned int CurrentTick10ms;
tAdcParams AdcParams;
tMainParams MainParams;
tProtectParams ProtectParams;
tStartParams StartParams;
tStartState StartState;
tFunctionswitch Functionswitch;
tProtectswitch Protectswitch;
unsigned int step11;
volatile unsigned int test_result;
void test_done(void) { for (;;) { asm("nop"); } }
void reset(void)
{
    step11 = 0;
    CurrentCheck();
    step11 = 3;
    StartState.TurnRunF = 0;
    StartParams.I_increase = 150;
    ProtectParams.RatingCurrent = 100;
    MainParams.Ua = MainParams.Uc = 100;
    MainParams.Ia = MainParams.Ic = 0;
    StartParams.Data = 1000000UL;
    StartParams.Ugmin = 1000;
    StartParams.LoopData = 1;
    StartParams.K1 = 1;
    StartParams.t5 = 0;
}
int main(void)
{
    unsigned int i;
    reset();
    CurrentTick10ms = 100;
    MainParams.Ia = 400;
    MainParams.Ic = 500;
    CurrentCheck();
    if (AdcParams.MaxIa != 400 || AdcParams.MaxIc != 500) test_result |= 1;
    MainParams.Ia = 180;
    MainParams.Ic = 200;
    CurrentTick10ms = 249;
    CurrentCheck();
    if (StartState.UpCarIaF || StartState.UpCarIcF) test_result |= 2;
    CurrentTick10ms = 250;
    CurrentCheck();
    if (!StartState.UpCarIaF || !StartState.UpCarIcF) test_result |= 4;
    for (i=0; i<3; ++i) CurrentCheck();
    if (!StartState.TurnRunF) test_result |= 8;
    MainParams.Ia = MainParams.Ic = 0;
    CurrentCheck();
    if (!StartState.UpCarIaF || !StartState.UpCarIcF) test_result |= 16;
    reset();
    CurrentTick10ms = 1000;
    MainParams.Ia = MainParams.Ic = 200;
    CurrentCheck();
    CurrentTick10ms = 1100;
    MainParams.Ia = 100;
    CurrentCheck();
    CurrentTick10ms = 1150;
    MainParams.Ia = 200;
    CurrentCheck();
    if (StartState.UpCarIaF || !StartState.UpCarIcF) test_result |= 32;
    CurrentTick10ms = 1299;
    CurrentCheck();
    if (StartState.UpCarIaF) test_result |= 64;
    CurrentTick10ms = 1300;
    CurrentCheck();
    if (!StartState.UpCarIaF) test_result |= 128;
    reset();
    CurrentTick10ms = 65500;
    MainParams.Ia = MainParams.Ic = 200;
    CurrentCheck();
    CurrentTick10ms = 113;
    CurrentCheck();
    if (StartState.UpCarIaF || StartState.UpCarIcF) test_result |= 256;
    CurrentTick10ms = 114;
    CurrentCheck();
    if (!StartState.UpCarIaF || !StartState.UpCarIcF) test_result |= 512;
    reset();
    if (AdcParams.MaxIa || AdcParams.MaxIc || StartState.UpCarIaF || StartState.UpCarIcF)
        test_result |= 1024;
    test_result |= 0x8000;
    test_done();
    return 0;
}
'''.replace('PREFIX', prefix).replace('BODY', body)
with tempfile.TemporaryDirectory(prefix='current-check-') as temp:
    temp = Path(temp)
    (temp/'test.c').write_bytes(harness.encode('latin1'))
    run([str(BIN/'pic30-gcc.exe'), '-mcpu=30F5011', '-I'+str(ROOT/'h'),
         str(temp/'test.c'), '-Wl,-T'+str(ROOT/'gld/p30f5011.gld'), '-o', str(temp/'test.cof')])
    symbols = run([str(BIN/'pic30-nm.exe'), str(temp/'test.cof')])
    def addr(name):
        return re.search(r'^([0-9a-fA-F]+)\s+\w\s+_'+name+r'$', symbols, re.M)[1]
    commands = '\n'.join(['lc test.cof', 'ps '+addr('_reset'), 'bs '+addr('test_done'),
                          'e', 'df '+addr('test_result'), 'q', ''])
    out = run([str(BIN/'sim30.exe')], input=commands, cwd=temp, timeout=30)
    print(out[out.index('RAM Locations'):])
    assert re.search(r'Loc <0*'+addr('test_result').lstrip('0')+r'>\s+8000\b', out, re.I), 'Current qualification failed'
    print('PASS: early peaks, 150-tick boundary, sparse calls, independent phases, dropout, latch, wrap, restart, descent request')
