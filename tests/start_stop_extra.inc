/* Defer mode changes while active; apply in READY and discard old commands. */
step11 = 3; MainParams.SaveParams[29] = 8;
IORead();
if(Functionswitch.singlestart) return 3;
step11 = 1; inputStartCnt3 = 5; inputStopCnt4 = 5;
IORead();
if(!Functionswitch.singlestart || Input.Start || Input.Stop ||
   inputStartCnt3 || inputStopCnt4 || !StartReleaseRequired) return 4;
for(i=0;i<15;i++) IORead();
if(Input.Start || !StartReleaseRequired) return 5;
/* X1 must be stably released after switching. */
x1 = 1;
for(i=0;i<6;i++) IORead();
if(StartReleaseRequired) return 6;
x1 = 0;
for(i=0;i<6;i++) IORead();
if(!Input.Start) return 7;
/* Single-wire withdrawal is recognized in START_DELAY, not just START. */
step11 = 2; x1 = 1;
for(i=0;i<6;i++) IORead();
if(!Input.Stop || Input.Start) return 8;
/* X2 overrides a held X1 in single mode. */
ResetStartCommands(); step11 = 1; x1 = 1; x2 = 1;
for(i=0;i<6;i++) IORead();
x1 = 0; x2 = 0;
for(i=0;i<20;i++) { IORead(); if(Input.Start) return 9; }
if(!Input.Stop) return 10;
/* Fault reset cannot reuse a held start, including remote commands. */
step11 = 7; IORead(); ResetStartCommands(); step11 = 1; x2 = 1;
for(i=0;i<20;i++) { Input.Start = 1; IORead(); if(Input.Start) return 11; }
if(!StartReleaseRequired) return 12;
x1 = 1;
for(i=0;i<15;i++) IORead();
x1 = 0;
for(i=0;i<6;i++) IORead();
if(!Input.Start) return 13;
/* Reverse mode change also requires release and clears all counters. */
MainParams.SaveParams[29] = 0; IORead();
if(Functionswitch.singlestart || Input.Start || !StartReleaseRequired) return 14;
/* Exercise the actual RelayFlow entry guard and pre-delay cancellation. */
Input.Ready = 1; Input.Start = 1; Input.Stop = 0; x2 = 1;
if(CanStart()) return 15;
StartReleaseRequired = 0;
if(!CanStart()) return 16;
x2 = 0;
if(CanStart()) return 17;
x2 = 1; Input.Stop = 1;
if(CanStart()) return 18;
Input.Stop = 0; Functionswitch.singlestart = 1; x1 = 1; step11 = 2;
CancelDelay();
if(!Input.Stop) return 19;
