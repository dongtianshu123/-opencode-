"""C30/sim30 tests of the production trigger source, with hardware events injected."""
from pathlib import Path
import re, subprocess, tempfile
ROOT=Path(__file__).resolve().parents[1]
BIN=Path(r"C:/Program Files (x86)/Microchip/mplabc30/v3.25/bin")
def run(args, **kw):
    p=subprocess.run(args,capture_output=True,text=True,**kw)
    if p.returncode: raise RuntimeError(p.stdout+p.stderr)
    return p.stdout
source=(ROOT/'src/PhyVol.c').read_bytes().decode('latin1')
source=source.replace('__attribute__((__interrupt__))','')
source=re.sub(r'_(IC4|T2|T4|T5|CN)Interrupt',r'Test\1Interrupt',source)
source=source.replace('INPUT_ZA', 'test_za').replace('FEEDBACK_A', 'test_fa')
harness=r"""
volatile unsigned int test_za, test_fa;
SOURCE
unsigned int PULSEWidth, PULSEWidth1=600, phaseACnt, LT=3333, step11, lowVoltageTest;
unsigned int OUTPUT_EXTERN_TRIGGER;
tMainParams MainParams;
tStartParams StartParams;
tStartState StartState;
tFunctionswitch Functionswitch;
tFault Fault;
tInput Input;
tzcd_mgr zcd_mgr;
volatile unsigned int result;
void done(void) { for(;;) asm("nop"); }
int main(void)
{
 unsigned int i;
 SRbits.IPL=7;
 InitTmr2();
 MainParams.Ua=38;
 StartParams.ControlMode=0;
 StartParams.OutData=3000;
 StartState.Test=1;
 StartState.PulseF=1;
 step11=3;
 ServiceTestPulse();
 if(!TestPulseActive || !T4CONbits.TON || PR4!=19999) result|=1;
 for(i=0;i<2;++i)
 {
   test_za=i;
   TestT4Interrupt();
   if(step4!=1) result|=2;
   TestT5Interrupt();
   if(step4!=3 || PR5!=3000) result|=4;
   TestT5Interrupt();
   if(!OUTPUT_PA || !OUTPUT_PB) result|=8;
 }
 Fault.Bits.UnnormalStart=1;
 TestT2Interrupt();
 if(OUTPUT_PA || OUTPUT_PB || OUTPUT_PC || T4CONbits.TON) result|=16;
 Fault.Byte=0;
 StartState.Test=0;
 ServiceTestPulse();
 if(TestPulseActive) result|=32;
 InitTmr2();
 StartState.Test=1;
 StartState.PulseF=1;
 Functionswitch.Fre=1;
 LT=2777;
 ServiceTestPulse();
 if(PR4!=16666) result|=64;
 Input.Stop=1;
 TestT4Interrupt();
 if(TestPulseActive || OUTPUT_PA || OUTPUT_PB || OUTPUT_PC) result|=128;
 Input.Stop=0;
 StartState.Test=0;
 InitTmr2();
 ServiceTestPulse();
 if(T4CONbits.TON) result|=256;
 StartState.Test=1;
 StartState.PulseF=1;
 Functionswitch.FWD_REV=1;
 ServiceTestPulse();
 TestT4Interrupt(); TestT5Interrupt();
 if(step4!=11) result|=1024;
 MainParams.Ua=50;
 TestT5Interrupt();
 if(TestPulseActive || !Fault.Bits.UnnormalStart || OUTPUT_PA || OUTPUT_PB || OUTPUT_PC) result|=2048;
 Fault.Byte=0;StartState.Test=0;
 /* CN must update feedback during start without changing phase direction. */
 step6=0;
 SysStatus=START;
 MainParams.Ua=1000;
 feedBackACnt=100;
 Feedback.A=0;
 test_fa=1;
 TestCNInterrupt();
 if(feedBackACnt || !Feedback.A || step6) result|=512;
 result|=0x8000;
 done();
 return 0;
}
""".replace('SOURCE',source)
harness=harness.replace('volatile unsigned int result;', 'eSysStatus SysStatus;\nvolatile unsigned int result;')
with tempfile.TemporaryDirectory(prefix='trigger-test-') as folder:
 d=Path(folder); (d/'test.c').write_bytes(harness.encode('latin1'))
 run([str(BIN/'pic30-gcc.exe'),'-mcpu=30F5011','-I'+str(ROOT/'h'),str(d/'test.c'),'-Wl,-T'+str(ROOT/'gld/p30f5011.gld'),'-o',str(d/'test.cof')])
 symbols=run([str(BIN/'pic30-nm.exe'),str(d/'test.cof')])
 def addr(n): return re.search(r'^([0-9a-fA-F]+)\s+\w\s+_'+n+r'$',symbols,re.M)[1]
 commands='\n'.join(['lc test.cof','ps '+addr('_reset'),'bs '+addr('done'),'e','df '+addr('result'),'q',''])
 out=run([str(BIN/'sim30.exe')],input=commands,cwd=d,timeout=30)
 print(out[out.index('RAM Locations'):])
 assert re.search(r'Loc <0*'+addr('result').lstrip('0')+r'>\s+8000\b',out,re.I)
 print('PASS: 50/60Hz test pulses, static ZA high/low, stop/fault, normal cold boot, CN feedback')
