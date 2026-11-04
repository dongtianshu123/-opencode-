                                                      #include <p30F5011.h>
#include "variable.h"	//ϵͳȫ�ֱ����������ֲ������ڶ�Ӧ�ļ�������
#include "UserParams.h"
#include "Function.h"

#define START_DELAY_CNT 100
#define STARTCOMPARE 50
#define RUN_OPEN_PULSE_CNT 300
unsigned int startDelayCnt;
unsigned int startcompare;
unsigned int stopDelayCnt;
unsigned int stopFlowCnt = 0;
unsigned int stopAppCnt = 0;
unsigned int runOpenCmd = 0;
unsigned int runOpenCnt = 0;
unsigned int runCloseCnt = 0;
unsigned int orderClose;
unsigned int orderCloseCnt;
unsigned int orderOpen;
unsigned int turnRunCnt;
unsigned int runfeedbackcnt=0;
extern unsigned int feedBackACnt;
extern unsigned int feedBackBCnt;
extern unsigned int feedBackCCnt;
extern unsigned int PULSEWidth;
extern unsigned int PULSEWidth1;
extern unsigned int pwturnflag;

unsigned int step11=0; //�𶯲���
unsigned int step12=0; //���з�����ⲽ��?

unsigned int normalstopCnt;


unsigned int stopFlag;
extern unsigned int step3;
extern unsigned int StartOFTOK;
extern unsigned int  step4;
extern unsigned int  step5;

extern unsigned int uaCnt1;
extern unsigned int ubCnt1;
extern unsigned int ucCnt1;
extern unsigned int uaCnt3;
extern unsigned int ubCnt3;
extern unsigned int ucCnt3;
extern unsigned int overIaCnt1;
extern unsigned int overIcCnt1;
extern unsigned int overTCnt1;
extern unsigned int LowerIaCnt1;
extern unsigned int LowerIcCnt1;
extern unsigned int RoverIaCnt1;
extern unsigned int RoverIaCnt2;
extern unsigned int RoverIcCnt1;
extern unsigned int overInCnt1;
extern unsigned int unbalanceICnt1;
extern unsigned int noPowerCnt1;


eSysStatus SysStatus;
tRelay Relay;

/* ÿ����ȷ�ϵ�ѹб�²����������������ñ���Test��־��
 * ѡ����Ա����������̷����壬����ԭ��������PulseF�����벽��3�� */
void StartDataIni(void)
{	
    /* Latch test selection for this start; Ua units are 0.01 kV. */
    StartState.Test = (lowVoltageTest == 0xaaaa &&
                       StartParams.ControlMode == 0 && MainParams.Ua < 50);
    PULSEWidth1=600;
    pwturnflag=0;
	StartState.PulseF = 0;
    StartState.stopflag=0;

	StartState.StartNormF = 0;
	StartState.TurnRunF = 0;
	StartState.UpCarIaF = 0;
	StartState.UpCarIbF = 0;
	StartState.UpCarIcF = 0;


	StartParams.RunCount = 0;
    runCloseCnt = 0;
  if(StartParams.ControlMode<=2)
{StartParams.Data = StartParams.BeginVoltage;}
else if (StartParams.ControlMode==3)
{StartParams.Data = StartParams.Vb_data;}
else
{}
	step3=0;
	StartParams.RunCount = 0;
	StartParams.StartTimeCount = 0;
	StartParams.StartTime1s = 0;
	StartParams.OverTime = 0;
	StartParams.StartCurrentOld = 0;

	Fault.Bits.UnnormalStart = 0;
	Fault.Bits.StartTO = 0;
	
	Relay.NoPowerF = 0;
	Relay.RunCloseF = 0;
	Relay.RunOPenF = 0;

	AdcParams.CarDescendTimesIa = 0;
	AdcParams.CarUpTimesIa = 0;
	AdcParams.MaxIa = 0;
	AdcParams.AgoIa = 0;

	AdcParams.CarDescendTimesIb = 0;
	AdcParams.CarUpTimesIb = 0;	
	AdcParams.MaxIb = 0;
	AdcParams.AgoIb = 0;

	AdcParams.CarDescendTimesIc = 0;
	AdcParams.CarUpTimesIc = 0;	
	AdcParams.MaxIc = 0;
	AdcParams.AgoIc = 0;

    uaCnt1 =0;
    ubCnt1 =0;
    ucCnt1 =0;
    uaCnt3 =0;
    ubCnt3 =0;
    ucCnt3 =0;
    overIaCnt1 =0;
    overIcCnt1 =0;
    overTCnt1  =0;
    LowerIaCnt1=0;
    LowerIcCnt1=0;
    RoverIaCnt1=0;
    RoverIaCnt2=0;
    RoverIcCnt1=0;
    overInCnt1=0;
    unbalanceICnt1=0;
    noPowerCnt1=0;
    StartParams.FirstReachFlag = 0;
		
}
void StopFlow(void)
{
/* ԭֹͣ�����йرղ���ר��ʱ�������壬���ִ��ԭֹͣ�Ͳ���λ�� */
    if(TestPulseActive) {StopTestPulse();}
	StartState.PulseF = 0;
    StartState.stopflag=0;
    Uart2.commandtest=0;
//	Delay60ms();
	OUTPUT_START = 0;
	//OUTPUT_TRIGGER = 0;
 
			IFS1bits.IC4IF = 0;
			IC4CONbits.ICM = 3;
			IEC1bits.IC4IE = 1;
	OUTPUT_PA = 0;
	OUTPUT_PB = 0;
	OUTPUT_PC = 0;
     InitTmr2();   
     step4=0;
     step5=0;
}

void RequestRunOpenPulse(void)
{
	if((!runOpenCmd) && (!Relay.RunOPenF))
	{
		runOpenCmd = 1;
		runOpenCnt = 0;
		Relay.RunOPenF = 0;
	}
}

void RunOpenPulse(void)
{
	if(runOpenCmd)
	{
		OUTPUT_RUN_ON = 0;
		OUTPUT_RUN_OFF = 1;
		runOpenCnt++;
		if(runOpenCnt > RUN_OPEN_PULSE_CNT)
		{
			OUTPUT_RUN_OFF = 0;
			runOpenCnt = 0;
			runOpenCmd = 0;
			Relay.RunOPenF = 1;
		}
	}
}
 void RunClose(void)/*10ms*/
{	
	if(!Relay.RunCloseF)
	{
		Relay.RunOPenF = 0;
        if(INPUT_STOP)
        {
            OUTPUT_RUN_OFF = 0;
            OUTPUT_RUN_ON = 1;
        }
        else
        {
            OUTPUT_RUN_ON = 0;
        }
		runCloseCnt++;
		if(runCloseCnt > 500)
		{    
			OUTPUT_RUN_ON = 0;
			runCloseCnt = 0;
			Relay.RunCloseF = 1;
			StartState.TurnRunF = 0;	
			StopFlow();
			EEWrLastStartTime();
           
			StartParams.StartTime1s = 0;
            
			if((!Input.RunCheck)&&(Functionswitch.Runcheckswitch==1)&&Protectswitch.runcheckswitch)
			{Fault.Bits.RunCheck = 1;}
		}
	}

}
/*
*********************************************************************************************************
*********************************************************************************************************
*/
void NormalStop(void)
{
	StartParams.StartTimeCount=0;
              step3=0;
        Relay.Sco=1;
        Relay.Scc=0;
		OUTPUT_RUN_ON = 0;
		StartState.TurnRunF = 0;
		StopFlow();/*60ms*/
		RequestRunOpenPulse();
       if(Functionswitch.stoptrip==1)
       { OUTPUT_EXTERN_TRIP =1;	 }
                normalstopCnt++;
	   if (normalstopCnt>300) 
           {    normalstopCnt=0;
             OUTPUT_EXTERN_TRIP =0;
		     Relay.RunOPenF= 1;
		if((Input.RunCheck)&&(Functionswitch.Runcheckswitch==1)&&Protectswitch.runcheckswitch)
		{Fault.Bits.RunCheck = 1;}
		//Input.RunCheck = 0;
		SysStatus = WAIT;
             step11=0;
           
	}
}
/*
*********************************************************************************************************
*********************************************************************************************************
*/



/***********************************���߼�*****************************************/
void RelayFlow(void)
{
    /*
     * 故障处理提前至函数顶部，并用 return 提前退出：
     * - 故障具有最高优先级，一旦发生应立即停止一切正常流�?
     * - 使用 if(step11 != 7) 防止每周期重复执�?StopFlow() �?EEPROM 擦写
     * - 旧代码将故障处理放在函数末尾，导致故障周期内仍执行部分正常流�?
     * - RunOpenPulse() 必须�?return 前调用：RequestRunOpenPulse() 只设标志位，
     *   RunOpenPulse() 才是真正执行分闸脉冲时序的函数，缺少会导致故障时接触器无法断开
     */
    /* Cancel single-wire start delay before any gate pulse can be enabled. */
    if(Functionswitch.singlestart && INPUT_START && step11 == 2)
        Input.Stop = 1;
    if(Fault.Byte != 0)
    {
        if(step11 != 7)
        {
            RequestRunOpenPulse();
            StopFlow();
            OUTPUT_READY = 0;
            OUTPUT_EXTERN_READY = 0;
            OUTPUT_ALARM = 1;
            OUTPUT_EXTERN_ALARM = 1;
            Relay.Sco = 1;
            Relay.Scc = 0;
            if(OUTPUT_RUN_ON == 0)
            {
                OUTPUT_EXTERN_TRIP = 1;
            }
            EEWrFaultLastTime();
            StartParams.StartTime1s = 0;
            EEWrLastStartTime();
            ProtectParams.faultflag = 1;
            SysStatus = WAIT;
            step11 = 7;
        }
       else
        {
   	        if (Uart2.commandreset==1)
              {ResetStartCommands();
               ProtectParams.faultflag=0;
               Relay.Sco=1;
               Fault.Byte=0;
               Uart2.commandreset=0;
               OUTPUT_ALARM=0;
               OUTPUT_EXTERN_TRIP=0;
               OUTPUT_EXTERN_ALARM = 0;
               OUTPUT_RUN_OFF =0;
               step11=0;
              }
       }
        RunOpenPulse(); // 必须在return前执行：完成分闸脉冲时序，确保故障时接触器可靠断开
        return;
    }

   	if(step11==0 && AdcZeroReady && Input.Ready && (ProtectParams.faultflag==0) && (StartOFTOK==1)&&(Functionswitch.FBstart==0))

				{

						SysStatus = READY;
                         step11=1;
						OUTPUT_READY = 1;
						OUTPUT_EXTERN_READY = 1;
                        OUTPUT_ALARM=0;
                        OUTPUT_EXTERN_TRIP=0;
                        OUTPUT_EXTERN_ALARM	 = 0;
                        ProtectParams.phase=0; //��������0

						
				 }

   else if(step11==1)   //����
            {
                if(!Input.Ready)
				{
					SysStatus = WAIT;
                    step11=0;
					OUTPUT_READY = 0;
					OUTPUT_EXTERN_READY = 0;	
				}

                if(Functionswitch.FBstart==1)
                {	SysStatus = WAIT;
                    step11=0;
					OUTPUT_READY = 0;
					OUTPUT_EXTERN_READY = 0;
                 }

				
				if(Input.Start && !Input.Stop && INPUT_STOP && !StartReleaseRequired &&
                   Input.Ready && !Functionswitch.FBstart &&
                   (!Functionswitch.singlestart || !INPUT_START))
				{   
                    if(Functionswitch.Contactor==1)
                    {Relay.Scc=1;} //�𶯽Ӵ����պ�����
					SysStatus = START_DELAY;
                    feedBackACnt = 0;
		            feedBackBCnt = 0;
		            feedBackCCnt = 0;
                    step11=2;
					startDelayCnt = 0;
					OUTPUT_START = 1;
					//OUTPUT_TRIGGER = 1;	
					OUTPUT_READY = 0;
					OUTPUT_EXTERN_READY = 0;
					StateInit();
					StartDataIni();	
                   if(ProtectParams.intevalmin>StartParams.StartOverFre)
                   {Fault.Bits.StartOverFreProtection=1;}
                 ProtectParams.intevalsec=0;
                 ProtectParams.class_overload=0;
                AdcParams.pfmax[2]=AdcParams.pfmax[1];
                AdcParams.pfmax[1]=AdcParams.pfmax[0]; 
                AdcParams.pfmax[0]=AdcParams.acos_max;
                AdcParams.acos_max=0;
	            AdcParams.Imax=0;
                AdcParams.Laststarttime=0;
                
				}
            }
  else  if (step11==2)   //����ʱ
      {	         
        startDelayCnt++;
		if(startDelayCnt > START_DELAY_CNT )
		{
           if(phasecompareError==1&&(lowVoltageTest!=0xaaaa)&&Functionswitch.phasecompareswitch==1)
		      {
 
               Fault.Bits.phasecompareError=1;
		      }
           else
             {
               AdcParams.Umax=MainParams.Ua;
               Fault.Bits.phasecompareError=0;
               SysStatus = START;
			   startDelayCnt = 0;
               startcompare=0;
               step11=3;
               zeroCrossCnt1 = 1;
  
             }

  					
		}
      }

  else if (step11==15)
                    { if(Functionswitch.Step==1)            
                       {step11=8;}
                     else
                       {step11=3;}
      

                   } 
   else if (step11==3) //��
      {
		        StartState.PulseF = 1;
                
                StartState.stopflag=0;               
                 ProtectParams.intevalmin=MainParams.SaveParams[18];//���𶯹�Ƶʱ��д���𶯼�����������?

                 ProtectParams.intevalsec=0;
                 StartOFTOK=0;

            



      }
   else if (step11==5) //����ͣ��
       {NormalStop();
   
       }

  else if (step11==7)  //����
     {
   	   if (Uart2.commandreset==1)
         {ResetStartCommands();
               ProtectParams.faultflag=0;
          Relay.Sco=1;
          Fault.Byte=0;
          Uart2.commandreset=0;
          OUTPUT_ALARM=0;
          OUTPUT_EXTERN_TRIP=0;
          OUTPUT_EXTERN_ALARM = 0;
          OUTPUT_RUN_OFF =0;
          step11=0;
         }


     }
 else if (step11==8)  //ͻ��
   {
		   StartState.PulseF = 1;
                StartState.stopflag=0;               
                 ProtectParams.intevalmin=MainParams.SaveParams[18];//���𶯹�Ƶʱ��д���𶯼�����������?
                 ProtectParams.intevalsec=0;
                 StartOFTOK=0;

        StartParams.Data =((8000 - MainParams.SaveParams[0])*(100-StartParams.StepVoltage)/100+StartParams.Ugmin);//װ��ͻ����ѹ
	 StartParams.OutData = StartParams.Data >> 10;

           if(StartParams.StartTimeCount>(StartParams.StepDelay*10))//2s��ͨ�ǻص���ʼ��ѹ
             {step11=3;
              StartParams.Data = StartParams.BeginVoltage;
             }

   }
 
  else if (step11==10)  // ȷ����ͣ
    {
        OUTPUT_START = 1;
		//OUTPUT_TRIGGER = 1;
		stopDelayCnt++;
		if(stopDelayCnt > 200)	
		{
			StateInit();
			stopFlag = 55;
			StartParams.Data = StartParams.StopHead;
			StartParams.StartTimeCount = 0;
			SysStatus = STOP;
                   step11=11;
             }
   }
 else if (step11==11) //���뵼ͨ�Ǽ�С�߼��������߼�1msɨ������   SoftStop1Ms()
   {  step11=12;
   } 
else if (step11==17)
   {    
        OUTPUT_START = 1;
		//OUTPUT_TRIGGER = 1;
		stopDelayCnt++;
		if(stopDelayCnt > 20)	
		{
			StateInit();
			stopFlag = 55;
			StartParams.Data = StartParams.Datastore;
            if(StartParams.StartTimeCount>=StartParams.StopTime)
            {StartParams.Stoptimestore=StartParams.StartTimeCount;}
            else
            {StartParams.Stoptimestore=StartParams.StopTime;}
			StartParams.StartTimeCount = 0;
            SysStatus = STOP;
            step11=18;
         }

    }

else if (step11==13)
   {NormalStop();}

  else {}

/******************�����߼�***********************************/
  	       if(Input.RunCheck==0 && step12 ==0)
			{step12=1;}
             /*
              * 运行切入条件增强：在原有 RunCheck 基础上增加三重安全校�?
              * - Fault.Byte==0      : 有故障时禁止切入运行
              * - faultflag==0       : 保护已触发时禁止切入运行
              * - !Input.Stop        : 有停止信号时禁止切入运行
              * 旧代码仅检�?RunCheck==1，存在故障态误入运行的风险
              */
             if ((Input.RunCheck==1)&&(Functionswitch.Runcheckswitch==1)&&(Fault.Byte==0)&&(ProtectParams.faultflag==0)&&(!Input.Stop) && step12 ==1)
                  {
                step12=2;
				SysStatus = RUN;
                step11=4;
 
				Relay.RunOPenF = 0;
               if(Functionswitch.Contactor==1)
                    {Relay.Sco=1;} 
			}
             if (Input.RunCheck==0 && step12 ==2)
                  {step12=0;
                    

                  }
            /*
             * 起动中切入运行条件增强：�?step12==1 路径使用相同的安全校�?
             * 增加 Fault.Byte/faultflag/!Stop 三重检查，防止故障态误入运�?
             */
            if ((Input.RunCheck==1)&&(Functionswitch.Runcheckswitch==1)&&(Fault.Byte==0)&&(ProtectParams.faultflag==0)&&(!Input.Stop) && step11 <=3)
            {
				SysStatus = RUN;
                step11=4;
 
				Relay.RunOPenF = 0;
               if(Functionswitch.Contactor==1)
                    {Relay.Sco=1;} 
             }
            else
             {}

/*******************停止逻辑************************************/
    /*
     * 停止逻辑分为三个分支，按优先级排列：
     * 1. 运行�?+ 配置软停时间 �?走软停流�?(step11=10)
     * 2. 起动�?+ 配置软停时间 �?保存当前值后再进入软�?(step11=17)
     * 3. 未配置软停时�?StopTime==0) �?直接进入立即停机分支 (step11=5)
     */
 if (Input.Stop==1 && step11==4 && StartParams.StopTime!=0) // 运行中且配置了软停时间：走软停流�?
    {           step3=0;
                
                StartParams.StartTimeCount=0;
                SysStatus = 60;	
		   stopDelayCnt = 0;
		   stopFlag = 0;
           step11=10;
           OUTPUT_READY = 0;
		   OUTPUT_EXTERN_READY = 0;
    }
else if (Input.Stop==1 && step11>=2 && step11<=3 && StartParams.StopTime!=0) // 起动中且配置了软停时间：先保存当前值再进入软停
    {
              
              step11=17;  
          	OUTPUT_READY = 0;
			OUTPUT_EXTERN_READY = 0;
          StartParams.Datastore=StartParams.Data;
          
   }
else if  (Input.Stop==1 &&  StartParams.StopTime==0 && step11 >=2 && step11 <=4) // 未配置软停时间：直接进入立即停机分支
    {
            RequestRunOpenPulse();
            step11=5;   
            OUTPUT_READY = 0;
			OUTPUT_EXTERN_READY = 0;
    }

  else
   {}







/******************�����߼�***********************************/

/*************************************************************/

	if(StartState.TurnRunF)
	{
		if(!Input.Stop)
	  {RunClose();}		
	}
    RunOpenPulse();
    if(step11==4)
    { 			
      if((!Input.RunCheck)&&(Functionswitch.Runcheckswitch==1)&&Protectswitch.runcheckswitch)
		{runfeedbackcnt++;
          if(runfeedbackcnt>500)
          {Fault.Bits.RunCheck = 1;
           runfeedbackcnt=0;
          } 
        }
      else
        {runfeedbackcnt=0;}
    

    }

    if((SysStatus == WAIT)||(SysStatus == READY))    //����ģʽ
    {
    if ((Input.NoUse==1)||(Uart2.commandtest==1))
     {lowVoltageTest = 0xaaaa;
     }
	else
     {lowVoltageTest = 0;
     }	
    }

	



	


    }			

/*
*********************************************************************************************************
*********************************************************************************************************
*/
void EEWrFaultLastTime()
{
	if(MainParams.FaultLastTime != Fault.Byte)
	{
        unsigned int savedIPL;
		SET_AND_SAVE_CPU_IPL(savedIPL, 7);	
		EEPROMADDR = 0xFC00 + 2*30;
		EraseEE(__builtin_tblpage(&EPConfigS[0]),EEPROMADDR, WORD);
		WriteEE(&Fault.Byte,__builtin_tblpage(&EPConfigS[0]),EEPROMADDR, WORD);
		MainParams.FaultLastTime = Fault.Byte;
		RESTORE_CPU_IPL(savedIPL);	
	}
}
/*
*********************************************************************************************************
*********************************************************************************************************
*/
void EEWrLastStartTime()
{
	if(MainParams.LastStartTime != StartParams.StartTime1s)
	{
        unsigned int savedIPL;
		SET_AND_SAVE_CPU_IPL(savedIPL, 7);	
		EEPROMADDR = 0xFC00 + 2*31;
		EraseEE(__builtin_tblpage(&EPConfigS[0]),EEPROMADDR, WORD);
		WriteEE(&StartParams.StartTime1s,__builtin_tblpage(&EPConfigS[0]),EEPROMADDR, WORD);
		MainParams.LastStartTime = StartParams.StartTime1s;
		RESTORE_CPU_IPL(savedIPL);
	}
}


	

