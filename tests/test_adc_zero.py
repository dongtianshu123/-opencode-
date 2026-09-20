"""Run the actual ADC ISR C code on Microchip sim30 (16-bit int/32-bit long)."""
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BIN = Path(r'C:/Program Files (x86)/Microchip/mplabc30/v3.25/bin')

def run(args, **kw):
    result = subprocess.run(args, text=True, capture_output=True, **kw)
    if result.returncode:
        print(result.stdout, result.stderr)
        result.check_returncode()
    return result

with tempfile.TemporaryDirectory(prefix='adc-zero-') as tmp:
    tmp = Path(tmp)
    source = (ROOT / 'src/ADInterrupt.c').read_bytes().decode('latin1')
    source = source.replace('__attribute__((__interrupt__))', '').replace('_ADCInterrupt', 'TestAdcSample')
    source = re.sub(r'\bADCBUF([0-7])\b', r'test_adc[\1]', source)
    source = source.replace('ADCON1bits.ADON = 1;', 'ADCON1bits.ADON = 0;')
    source = source.replace('IEC0bits.ADIE = 1;', 'IEC0bits.ADIE = 0;')
    harness = '''
volatile unsigned int test_adc[8];
SOURCE

tAdcParams AdcParams;
tFunctionswitch Functionswitch;
tProtectswitch Protectswitch;
volatile unsigned int test_result;
void test_done(void) { for (;;) { asm("nop"); } }

void sample(int a, int c)
{
    test_adc[4] = (unsigned int)a;
    test_adc[6] = (unsigned int)c;
    TestAdcSample();
}
int main(void)
{
    unsigned int i;
    AdcParams.FILTER_N = 100;
    AdcParams.FILTER_N1 = 50;
    InitAD();
    /* Independent negative and >19-count positive offsets, zero-mean noise. */
    for (i=0; i<255; ++i) sample(-12 + ((i & 1) ? 2 : -2), 35);
    if (AdcParams.ad_z != 0 || AdcZeroReady) test_result |= 8;
    sample(-10, 35);
    if (AdcParams.ad_z != -12 || AdcZeroReady) test_result |= 16;
    for (i=0; i<49; ++i) sample(-12, 35);
    if (AdcZeroReady) test_result |= 32;
    sample(-12, 35);
    if (!AdcZeroReady || AdcParams.siAdTemp5 != 0 || AdcParams.siAdTemp7 != 0)
        test_result |= 64;
    if (AdcParams.Ia_Iv != 0 || AdcParams.Ic_Iv != 0) test_result |= 1;
    /* Load must not be learned as a new zero. */
    for (i=0; i<600; ++i) sample(88, -15);
    if (AdcParams.Ia_Iv != 100 || AdcParams.Ic_Iv != -50 ||
        AdcParams.Ib_Iv != -50) test_result |= 2;
    /* Reinitialization resets calibration; accept zero and negative fractions. */
    InitAD();
    for (i=0; i<256; ++i) sample(0, (i & 1) ? -1 : -2);
    sample(0, -1);
    if (AdcParams.Ia_Iv != 0 || AdcParams.Ic_Iv != 0) test_result |= 4;
    /* Full ADC range, 60 Hz filter window, and saturated filter count. */
    AdcParams.FILTER_N = 84;
    AdcParams.FILTER_N1 = 42;
    InitAD();
    if (AdcZeroReady) test_result |= 128;
    for (i=0; i<256; ++i) sample(-2048, 2047);
    for (i=0; i<41; ++i) sample(-2048, 2047);
    if (AdcZeroReady) test_result |= 128;
    sample(-2048, 2047);
    if (!AdcZeroReady || AdcParams.Ia_Iv != 0 || AdcParams.Ic_Iv != 0 ||
        AdcParams.Count != 84) test_result |= 128;
    test_result |= 0x8000;
    test_done();
    return 0;
}
'''.replace('SOURCE', source)
    cfile = tmp / 'test.c'
    cfile.write_bytes(harness.encode('latin1'))
    cof = tmp / 'test.cof'
    result = run([str(BIN/'pic30-gcc.exe'), '-mcpu=30F5011', '-I'+str(ROOT/'h'),
                  str(cfile), '-Wl,-T'+str(ROOT/'gld/p30f5011.gld'), '-o', str(cof)])
    symbols = run([str(BIN/'pic30-nm.exe'), str(cof)]).stdout
    def addr(name):
        return re.search(r'^([0-9a-fA-F]+)\s+\w\s+_'+name+r'$', symbols, re.M)[1]
    # sim30's generic device cannot execute the device-specific reset vector.
    # Enter the linked C runtime startup directly; all C initialization still runs.
    commands = '\n'.join(['lc test.cof', 'af 8000000', 'ps '+addr('_reset'), 'bs '+addr('test_done'), 'e',
                          'df '+addr('test_result'), 'q', ''])
    out = run([str(BIN/'sim30.exe')], input=commands, timeout=30, cwd=tmp).stdout
    print(out[out.index('RAM Locations'):])
    assert re.search(r'Loc <0*'+addr('test_result').lstrip('0')+r'>\s+8000\b', out, re.I), 'ADC zero calibration regression failed (expected result 8000)'
    print('PASS: signed/independent offsets, frozen zero, reinitialization, truncation toward zero, exact 256 samples, filter flush, 60 Hz, ADC limits')







