#include "UserParams.h"	//�û�ϵͳ���ã��������弰����ֵ
#include "Function.h"	//ϵͳ�ⲿ���ú����������ڲ����ú����ڶ�Ӧ�ļ�������
#include "variable.h"	//ϵͳȫ�ֱ����������ֲ������ڶ�Ӧ�ļ�������
#include "math.h"

#define COF_U 780
#define COF_I 77// KZX 3.0/3.1 -161  KZX 3.3/3.4 -77
#define COF_IN 165
#define COF_TEMPRATURE 2000
#define	I_DECREASE		100
#define	I_INCREASE		100


/* CarUpTimesIa/Ic are timing-active markers (0/1), reset by StartDataIni. */
static unsigned int above_since_ia;
static unsigned int above_since_ic;

unsigned int Delay2sCnt1;
unsigned int Delay2sCnt2;
unsigned int samcnt1;
unsigned int reducecnt1;
unsigned int reducecnt2;

unsigned long ulCofTemp1;
unsigned int TemporaryAdcDescend;
unsigned int pwturnflag;
unsigned int PULSEWidth1;//�������»���
extern unsigned int PULSEWidth;
extern unsigned int pwturnflag;
static unsigned int pf_angle_bypass_count;
static unsigned char pf_angle_bypass_ready;

static void UpdatePfAngleBypassConfirm(void)
{
    if(Protectswitch.sampletest == 1
        && AdcParams.delaylimit > 0
        && (unsigned int)(StartParams.Data >> 10) < AdcParams.delaylimit)
    {
        if(pf_angle_bypass_count < 2)
        {pf_angle_bypass_count++;}
    }
    else
    {pf_angle_bypass_count = 0;}

    pf_angle_bypass_ready = (pf_angle_bypass_count >= 2);
}

static unsigned char IsPfAngleBypassReady(void)
{
    return pf_angle_bypass_ready;
}

void AdcDescend(void)
{   
   
    AdcParams.Uab_value=sqrt(AdcParams.siAdTemp4/AdcParams.FILTER_N1);
    AdcParams.Ubc_value=sqrt(AdcParams.siAdTemp12/AdcParams.FILTER_N1);
    AdcParams.Uca_value=sqrt(AdcParams.siAdTemp13/AdcParams.FILTER_N1);
    

    AdcParams.Ia_value=sqrt(AdcParams.siAdTemp5/AdcParams.FILTER_N1);
    AdcParams.Ic_value=sqrt(AdcParams.siAdTemp7/AdcParams.FILTER_N1);
    AdcParams.Ib_value=sqrt(AdcParams.siAdTemp6/AdcParams.FILTER_N1);
    AdcParams.In_value=sqrt(AdcParams.siAdTemp8/AdcParams.FILTER_N1);

    AdcParams.Ps_value=__builtin_mulss(AdcParams.Uab_value, AdcParams.Ia_value);//���ڹ���
    if(AdcParams.Ps_value > 0)
    {
      signed long limittemp;
      AdcParams.cos_value=(double)AdcParams.siAdTemp10/(AdcParams.FILTER_N1*AdcParams.Ps_value);
      if(AdcParams.cos_value > 1.0)
        {AdcParams.cos_value = 1.0;}
      else if(AdcParams.cos_value < -1.0)
        {AdcParams.cos_value = -1.0;}
      AdcParams.acos_int=(signed int)(acos(AdcParams.cos_value)*100.0);
      limittemp=__builtin_mulss(AdcParams.acos_int,3185);
      AdcParams.delaylimit=__builtin_divsd(limittemp,100)+100;
      AdcParams.pf_int=(signed int)(AdcParams.cos_value*100.0);
    }
    else
    {
      AdcParams.cos_value = 0;
      AdcParams.acos_int = 0;
      AdcParams.delaylimit = 0;
      AdcParams.pf_int = 0;
    }
    
  if((MainParams.Ia> ProtectParams.RatingCurrent
			|| MainParams.Ib> ProtectParams.RatingCurrent
			|| MainParams.Ic> ProtectParams.RatingCurrent)&&Protectswitch.sampletest==1)            //�жϹ���������������𶯵������ڶ������Ϊ��ֵ����?s�ж��𶯹���
  {
   if(AdcParams.pf<0)
   {samcnt1++;
    if(samcnt1>100)
     {Fault.Bits.UnnormalStart = 1;}
   }
   else
   {samcnt1=0;}
  }


   
    if(AdcParams.pf_int>1 && step11==3&& StartState.TurnRunF==0)
       {
        if(StartParams.StartTime1s==1)
          {AdcParams.acos_min=AdcParams.pf_int;}
        if(AdcParams.pf_int<AdcParams.acos_min) 
          {AdcParams.acos_min=AdcParams.pf_int;}
        if(AdcParams.pf_int>AdcParams.acos_max) 
         {AdcParams.acos_max=AdcParams.pf_int;}
        if(MainParams.Ia>AdcParams.Imax)
         {AdcParams.Imax=MainParams.Ia;
          AdcParams.Umin=MainParams.Ua;
          AdcParams.Ud=AdcParams.Umax-AdcParams.Umin;
          AdcParams.Ud= __builtin_muluu(AdcParams.Ud,100);
          AdcParams.Ud= __builtin_divud(AdcParams.Ud,AdcParams.Umax);

         }
        if(MainParams.Ic>AdcParams.Imax)
         {AdcParams.Imax=MainParams.Ic;} 
          
        if(StartParams.StartTime1s!=AdcParams.Laststarttime)
         {AdcParams.Laststarttime=StartParams.StartTime1s;}
           

        AdcParams.pf=AdcParams.pf_int;  
       }
    
        
	ulCofTemp1 = __builtin_muluu(AdcParams.CofI, AdcParams.Ia_value);  //A�����?
	MainParams.Ia = __builtin_divud(ulCofTemp1,COF_I);
    
	ulCofTemp1 = __builtin_muluu(AdcParams.CofI, AdcParams.Ib_value);  //B�����?
	MainParams.Ib = __builtin_divud(ulCofTemp1,COF_I);

	ulCofTemp1 = __builtin_muluu(AdcParams.CofI, AdcParams.Ic_value);  //C�����?
	MainParams.Ic = __builtin_divud(ulCofTemp1,COF_I);

	ulCofTemp1 = __builtin_muluu(AdcParams.CofI_zero, AdcParams.In_value);  //�������?
	MainParams.In = __builtin_divud(ulCofTemp1,COF_I);

//	ulCofTemp1 = __builtin_muluu(AdcParams.CofI, ADI.IcOri);
//	ADI.Ic = __builtin_divud(ulCofTemp1,COF_IN);
 //   MainParams.Ic=ADI.Ic;

//    MainParams.Ib = (MainParams.Ia+MainParams.Ic)/2;
 //   ADI.Ib=(ADI.Ia+ADI.Ic)/2;
 //  MainParams.Ib=ADI.Ib;

     ADI.Ia=MainParams.Ia;
     ADI.Ib=MainParams.Ib;
     ADI.Ic=MainParams.Ic;

	ulCofTemp1 = __builtin_muluu(AdcParams.CofU, AdcParams.Uab_value);
	MainParams.Ua = __builtin_divud(ulCofTemp1,COF_U);
    //ulCofTemp1 = __builtin_muluu(AdcParams.CofU, AdcParams.Ubc_value);
	MainParams.Ub = MainParams.Ua;
    //ulCofTemp1 = __builtin_muluu(AdcParams.CofU, AdcParams.Uca_value);
	MainParams.Uc = MainParams.Ua;

//	ulCofTemp1 = __builtin_muluu(AdcParams.CofU, AdcParams.UbOrigin);
//	MainParams.Ub = __builtin_divud(ulCofTemp1,COF_U);
//
//	ulCofTemp1 = __builtin_muluu(AdcParams.CofU, AdcParams.UcOrigin);
//	MainParams.Uc = __builtin_divud(ulCofTemp1,COF_U);

//	ulCofTemp1 = __builtin_muluu(AdcParams.CofU, AdcParams.UoutOrigin);
//	MainParams.Uo = __builtin_divud(ulCofTemp1,COF_U);
	MainParams.Uo = 0;

	ulCofTemp1 = __builtin_muluu(314, AdcParams.TemperatureOrigin);
	MainParams.Temperature = __builtin_divud(ulCofTemp1,9985);	
//	MainParams.Temperature = 25;

}
void CurrentCheck(void)
  {
    unsigned int now = CurrentTick10ms;
	
	if((step11==3)&&(StartState.stopflag==0))  //�����л���������ģʽ�ºͷ���ͣģʽ�²��ж�
	{
        UpdatePfAngleBypassConfirm();
		if(MainParams.Ia> ProtectParams.RatingCurrent
			|| MainParams.Ib> ProtectParams.RatingCurrent
			|| MainParams.Ic> ProtectParams.RatingCurrent)
		{StartState.StartNormF = 1;}
			
		StartParams.StartCurrent = MainParams.Ia;
		StartParams.StartUpCurrent = StartParams.StartCurrent - StartParams.StartCurrentOld;
		StartParams.StartDownCurrent = StartParams.StartCurrentOld - StartParams.StartCurrent;
		StartParams.StartCurrentOld = StartParams.StartCurrent;
			
        /* Preserve the starting peak before qualification completes. */
        if(MainParams.Ia > AdcParams.MaxIa)
        {AdcParams.MaxIa = MainParams.Ia;}

        if(!StartState.UpCarIaF)
        {
            if(MainParams.Ia > ProtectParams.RatingCurrent)
            {
                if(AdcParams.CarUpTimesIa == 0)
                {
                    above_since_ia = now;
                    AdcParams.CarUpTimesIa = 1;
                }
                /* Unsigned subtraction handles the 16-bit clock rollover. */
                if((unsigned int)(now - above_since_ia) >= StartParams.I_increase)
                {StartState.UpCarIaF = 1;}
            }
            else
            {AdcParams.CarUpTimesIa = 0;}
        }

        if(StartState.UpCarIaF)// ������ʷ������
          {
		    if (MainParams.Ia < AdcParams.MaxIa )
		       {
           
			    if(StartState.UpCarIaF && MainParams.Ua>50 )
			       {
				    TemporaryAdcDescend = AdcParams.MaxIa >> 1;

				    if((MainParams.Ia < TemporaryAdcDescend)&&(Functionswitch.Ieswitch==0))
				        {
                             reducecnt1++;
                             if(reducecnt1>2)
                               {
                                  PULSEWidth1=2777;
                                  if(StartParams.Data > StartParams.Ugmin)
                                     {
                                      StartParams.Data = StartParams.Data - (StartParams.LoopData<<StartParams.K1); // ÿ 10ms ��С K1������ƽ��ȫ��
                                     }
                                  else
                                     {
                                      StartParams.Data = StartParams.Ugmin;
                                      }
                                  Delay2sCnt1++;
				                  if(Delay2sCnt1 > StartParams.t5&& Protectswitch.sampletest==0)
				                     {StartState.TurnRunF= 1;}
                               } 

				         }
				     else if(MainParams.Ia < ProtectParams.RatingCurrent &&(Functionswitch.Ieswitch==1)&& MainParams.Ua>20)
				         {
					             Delay2sCnt1++;
				              if(Delay2sCnt1 > 2&& Protectswitch.sampletest==0)
				                {StartState.TurnRunF= 1;}
                              if(IsPfAngleBypassReady())
                                 {StartState.TurnRunF= 1;}
				          }

                      else if(IsPfAngleBypassReady())
                          {StartState.TurnRunF= 1;}
			           	 else
				           {
                              Delay2sCnt1=0;
                              reducecnt1=0;
                           }
			          }
		          }
            }


		


			
/***************************************************************************************************/	
/***************************************************************************************************/
/***************************************************************************************************/
/***************************************************************************************************/			
			
      /* Preserve the starting peak before qualification completes. */
        if(MainParams.Ic > AdcParams.MaxIc)
        {AdcParams.MaxIc = MainParams.Ic;}

        if(!StartState.UpCarIcF)
        {
            if(MainParams.Ic > ProtectParams.RatingCurrent)
            {
                if(AdcParams.CarUpTimesIc == 0)
                {
                    above_since_ic = now;
                    AdcParams.CarUpTimesIc = 1;
                }
                /* Unsigned subtraction handles the 16-bit clock rollover. */
                if((unsigned int)(now - above_since_ic) >= StartParams.I_increase)
                {StartState.UpCarIcF = 1;}
            }
            else
            {AdcParams.CarUpTimesIc = 0;}
        }

        if(StartState.UpCarIcF)// ������ʷ������
         {
		        if (MainParams.Ic < AdcParams.MaxIc )
		          {
           
			        if(StartState.UpCarIcF && MainParams.Uc>50 )
			           {
				        TemporaryAdcDescend = AdcParams.MaxIc >> 1;

				        if((MainParams.Ic < TemporaryAdcDescend)&&(Functionswitch.Ieswitch==0))
				            {
                             reducecnt2++;
                             if(reducecnt2>2)
                                {
                                  PULSEWidth1=2777;
                                  if(StartParams.Data > StartParams.Ugmin)
                                     {
                                      StartParams.Data = StartParams.Data - (StartParams.LoopData<<StartParams.K1); // ÿ 10ms ��С K1������ƽ��ȫ��
                                     }
                                  else
                                     {
                                      StartParams.Data = StartParams.Ugmin;
                                      }
                                  Delay2sCnt2++;
				                  if(Delay2sCnt2 > StartParams.t5&& Protectswitch.sampletest==0)
				                     {StartState.TurnRunF= 1;}
                                } 

				             }
				         else if(MainParams.Ic < ProtectParams.RatingCurrent &&(Functionswitch.Ieswitch==1)&& MainParams.Ua>20)
				             {
					             Delay2sCnt2++;
				              if(Delay2sCnt2 > 2&& Protectswitch.sampletest==0)
				                {StartState.TurnRunF= 1;}
                              if(IsPfAngleBypassReady())
                                 {StartState.TurnRunF= 1;}
				             }

                         else if(IsPfAngleBypassReady())
                               {StartState.TurnRunF= 1;}
			           	 else
				               {
                                 Delay2sCnt2=0;
                                 reducecnt2=0;
                               }
			             }
		           }
            }
	

	}
	else
	{
          AdcParams.CarUpTimesIa=0;
          AdcParams.CarUpTimesIc=0;
          StartState.UpCarIaF=0;
          StartState.UpCarIcF=0;
          reducecnt1=0;
          reducecnt2=0;
          Delay2sCnt1=0;
          Delay2sCnt2=0;
          AdcParams.MaxIa=0;
          AdcParams.MaxIc=0;
          pf_angle_bypass_count=0;
          pf_angle_bypass_ready=0;

    }
	
}
