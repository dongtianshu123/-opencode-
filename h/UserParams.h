//�差������ҵ���ƹɷ����޹�˾����ѹ��̬��װ�ã�DSPIC30F5011ϵͳ
//�û�ϵͳ���ã��������弰����ֵ UserParms.h


#ifndef UserParams_H
#define UserParams_H

//**************  Oscillator ������ **************
#define dFoscExt        4000000					// �ⲿ����Ƶ��(Hz)
#define dPLL            8						// PLL����
#define dTimer1         0.001					// ��ʱ��1�ж�ʱ��(s)

//*************   Derived   *****************************
#define dFosc       	(dFoscExt*dPLL)     					// �ڲ�ʱ��Ƶ��					
#define dFcy        	(dFosc/4)           					// ָ��Ƶ��						
#define dTcy        	(1.0/dFcy)          					// ָ������ʱ��					
#define dTImer1Tcy  	(int)(dTimer1*dFcy) 					// ��ʱ��1����ֵ
#define dTImer2Tcy  	(int)(dFcy*8) 							// ��ʱ��2Ƶ��ֵ


//****************** EEPROM �洢��Ԫ���� ***********************
#define 				WORD    		1						//EEPROM��д����
#define 				ROW     		16
#define 				ALL_EEPROM      0xFFFF
#define 				ERROREE 		-1						//EEPROM��д��������


//************** ϵͳ��������ϵ�� **************
#define		dFcyTime3		(dFcy/8)
#define		ActiveTime		0.004
#define		ActivePWM		(ActiveTime * dFcyTime3)

#define		UgMinTime		(0.02 * 60 / 360) 
#define		UgMin			(UgMinTime * dFcyTime3 * 375)

#define		MAXSTEP_TIME	2000  //2������
#define		MINANGLE_TIME	2000  //�ѵ���С�ǶȺ�����?

//************** ϵͳIO���� **************
#define		INPUT_START			PORTDbits.RD7	
#define		INPUT_STOP			PORTFbits.RF0
#define		INPUT_READY			PORTFbits.RF1
#define		INPUT_RUN_CHECK		PORTGbits.RG1
#define		INPUT_NO_USE		PORTGbits.RG0
#define		INPUT_ZA			PORTDbits.RD11



#define       INPUT_in6                  PORTCbits.RC13
#define       INPUT_in7                 PORTCbits.RC14
#define       INPUT_in8                  PORTBbits.RB2
#define       INPUT_in9                  PORTBbits.RB3
#define       INPUT_in10                  PORTBbits.RB4

#define		OUTPUT_READY			LATGbits.LATG14	
#define		OUTPUT_START			LATGbits.LATG12
#define		OUTPUT_TRIGGER			LATGbits.LATG13
#define		OUTPUT_RUN_ON			LATGbits.LATG15
#define		OUTPUT_RUN_OFF			LATCbits.LATC1
#define		OUTPUT_ALARM			LATCbits.LATC2
#define		OUTPUT_K8			LATGbits.LATG6
#define		OUTPUT_K5		    LATGbits.LATG7
#define		OUTPUT_K6		    LATGbits.LATG8
#define		OUTPUT_K7		    LATGbits.LATG9

#define		OUTPUT_PA			LATDbits.LATD3
#define		OUTPUT_PB			LATDbits.LATD2
#define		OUTPUT_PC			LATDbits.LATD1


#define		FEEDBACK_A			PORTDbits.RD6
#define		FEEDBACK_B			PORTDbits.RD5
#define		FEEDBACK_C			PORTDbits.RD4

//************** �汾��Ϣ **************

//************** �汾��Ϣ **************

#define Version  2018

#endif


