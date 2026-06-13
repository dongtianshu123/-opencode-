/*
*********************************************************************************************************
* MPS SOURCE

*********************************************************************************************************
*/

/* �Ĵ�����ַ���� - ӳ�䵽�������ڲ����� */
#define REG_SYS_STATUS    0x0000  // ϵͳ״̬ (ֻ��)
#define REG_FAULT_CODE    0x0001  // ���ϴ��� (ֻ��)
#define REG_CURRENT_A     0x0002  // A����� (ֻ��)
#define REG_VOLTAGE_A     0x0003  // A���ѹ (ֻ��)
#define REG_START_CMD     0x0064  // 0x64: Զ����ͣ���� (��д)
#define REG_STOP_CMD      0x0065  // 0x65: Զ��ֹͣ����

#define MB_REG_MAX        128     // �Ĵ����ش�С
#define MB_BUF_SIZE       128
#define MB_MAX_READ_REGS  ((MB_BUF_SIZE - 5) / 2)
#define MB_MAX_WRITE_REGS ((MB_BUF_SIZE - 9) / 2)
unsigned int Modbus_Regs[MB_REG_MAX]; 
extern unsigned int StartOFTOK;
extern unsigned int inputBits;
extern unsigned int outputBits;
    unsigned long ulTempCalc;  // 32λ�м��������ֹ�˷����
    unsigned long  uSpan;       // �����������

/*
*********************************************************************************************************
* Uart1 OPERATIONS  
* Filename : PWMTest.c
* Version : V1.0
* Programmer(s) : JOE
* FGK
*********************************************************************************************************
* Note(s) : (1)OC4 is used , it is used to be pulse phase A for MPS;20110216
* (2) 
*********************************************************************************************************
/*
*********************************************************************************************************
* INCLUDE FILES
*********************************************************************************************************
*/
#include <p30fxxxx.h>
#include "UniversalDef.h"
#include "UserParams.h"	
#include "Function.h"	
#include "Variable.h"
/*
*********************************************************************************************************
* LOCAL DEFINES
*********************************************************************************************************
*/
#define BAUD_RATE    	((dFcy/16/StartParams.modbusbaud)-1)	/*Low speed = Fcy/16;else Fcy/4/*/
#define RX_INTERVER_TIME    	10			/*unit (10ms)*/
/*
*********************************************************************************************************
* LOCAL VARIABLES
*********************************************************************************************************
*/
/*
*********************************************************************************************************
* GLOBAL VARIABLES
*********************************************************************************************************
*/



/*
*********************************************************************************************************
*********************************************************************************************************
* LOCAL FUNCTIONS
*********************************************************************************************************
*********************************************************************************************************
*/
void __attribute__((__interrupt__)) _U1RXInterrupt (void);
void __attribute__((__interrupt__)) _U1TXInterrupt (void);
//void Uart1RxApp(void);
//void Uart1RxErrApp(void);
void Modbus_Slave_App(void);
//void Uart1App(void);
//void Uart1TxModbus(void);
//void Uart1TxCRCerr(void);
void InitUart1(void);
unsigned int CRC16_Check(unsigned char *Pushdata,unsigned char length);
void Modbus_Start_Transmit(unsigned char len);

void Update_Modbus_Registers(void);
void Write_Modbus_Command(void);
/*
*********************************************************************************************************
*********************************************************************************************************
*********************************************************************************************************
*********************************************************************************************************
*/
//tU1TxRx	U1TxRx;
/*
*********************************************************************************************************
*********************************************************************************************************
*/

/*
*********************************************************************************************************
*********************************************************************************************************
*/
/*
/*
*********************************************************************************************************
* ��������: Modbus_Slave_App
* ��������: Modbus��վЭ��������� - ������(03)��д(06)����д(16)
* �Ż��ص�: ���� 0x64/65/66/67 ң��ң���߼���ǿ��д�밲ȫ��У��
*********************************************************************************************************
*/
void Modbus_Slave_App(void)
{
    unsigned int startAddr, regNum, i;
    unsigned int crcCalc, crcRecv;
    unsigned int writeVal;
    unsigned int byteCnt;
    
    if (MB.FrameReady == 0) return; // ������֡���˳�

    // 1. վ���볤�Ȼ���У��
    if (MB.RxBuf[0] != StartParams.modbusaddr || MB.RxCnt < 4) goto RESET_MB;

    // 2. CRC У�� (�������ṩ�� CRC16_Check)
    crcCalc = CRC16_Check((unsigned char *)MB.RxBuf, MB.RxCnt - 2);
    crcRecv = (unsigned int)MB.RxBuf[MB.RxCnt - 2] << 8 | MB.RxBuf[MB.RxCnt - 1];
    if (crcCalc != crcRecv) goto RESET_MB;

    // 3. ���������
    switch (MB.RxBuf[1]) 
    {
        case 0x03: // --- �����ּĴ��� ---
            if (MB.RxCnt != 8) break;
            startAddr = (unsigned int)MB.RxBuf[2] << 8 | MB.RxBuf[3];
            regNum    = (unsigned int)MB.RxBuf[4] << 8 | MB.RxBuf[5];
            
            if (regNum == 0 || regNum > MB_MAX_READ_REGS) break;
            if (startAddr >= MB_REG_MAX || regNum > (MB_REG_MAX - startAddr)) break;

            MB.TxBuf[0] = StartParams.modbusaddr;
            MB.TxBuf[1] = 0x03;
            MB.TxBuf[2] = (unsigned char)(regNum * 2);
            for (i = 0; i < regNum; i++) {
                MB.TxBuf[3 + i * 2] = (unsigned char)(Modbus_Regs[startAddr + i] >> 8);
                MB.TxBuf[4 + i * 2] = (unsigned char)(Modbus_Regs[startAddr + i] & 0xFF);
            }
            Modbus_Start_Transmit(3 + regNum * 2);
            break;

        case 0x06: // --- д�����Ĵ��� (ң��/ң��) ---
            if (MB.RxCnt != 8) break;
            startAddr = (unsigned int)MB.RxBuf[2] << 8 | MB.RxBuf[3];
            writeVal  = (unsigned int)MB.RxBuf[4] << 8 | MB.RxBuf[5];
            
            if (startAddr < MB_REG_MAX) {
                // �����ݴ���ӳ���
                Modbus_Regs[startAddr] = writeVal;

                // �����ң��ִ���߼�
                switch (startAddr)
                {
                    case 0x0064: // ң����
                        if (writeVal == 0x00AA) {
                            Input.Start = 1; // �������߼�
                        }
                        break;

                    case 0x0065: // ң��ֹͣ
                        if (writeVal == 0x00BB) {
                            Input.Stop = 1;  // ����ֹͣ�߼�
                        }
                        break;

                    case 0x0066: // ң�ع��ϸ�λ
                        if (writeVal == 0x00CC) {
                            // ִ�й�������߼�
                            Fault.Byte = 0;
                            Input.reset = 1; 
                        }
                        break;

                    case 0x0067: // Զ��ң��дָ��
                        // ֱ��д�������������Χ 0-0xFFFF
                        StartParams.AdjustData = writeVal; 
                        break;
                    case 0x0068: // ����ָ���ʱ��ģʽ������4
                        // 
                        StartParams.ControlMode=4; 
                        break;
                       

                    default:
                        // ������д�Ĵ����߼�
                        break;
                }
                
                // ���� Modbus ��׼��06 ��������Ӧԭ����
                for(i = 0; i < 6; i++) MB.TxBuf[i] = MB.RxBuf[i];
                Modbus_Start_Transmit(6);
            }
            break;

        case 0x10: // --- д����Ĵ��� ---
            if (MB.RxCnt < 9) break;
            startAddr = (unsigned int)MB.RxBuf[2] << 8 | MB.RxBuf[3];
            regNum    = (unsigned int)MB.RxBuf[4] << 8 | MB.RxBuf[5];
            byteCnt   = MB.RxBuf[6];
            if (regNum == 0 || regNum > MB_MAX_WRITE_REGS) break;
            if (byteCnt != regNum * 2) break;
            if (MB.RxCnt != byteCnt + 9) break;
            if (startAddr >= MB_REG_MAX || regNum > (MB_REG_MAX - startAddr)) break;
            for (i = 0; i < regNum; i++) {
                Modbus_Regs[startAddr + i] = (unsigned int)MB.RxBuf[7 + i * 2] << 8 | MB.RxBuf[8 + i * 2];
            }
            for(i = 0; i < 6; i++) MB.TxBuf[i] = MB.RxBuf[i];
            Modbus_Start_Transmit(6);
            break;

        default:
            break;
    }

RESET_MB:
    MB.RxCnt = 0;
    MB.FrameReady = 0;
}

/*
*********************************************************************************************************
*********************************************************************************************************
*/
/*
*********************************************************************************************************
*********************************************************************************************************
*/

/*
*********************************************************************************************************
*********************************************************************************************************
*/
void InitUart1(void)
{
    // 1. �������ŷ��� (48���� 5011 ר��)
    TRISFbits.TRISF2 = 1;     // RF2 ��Ϊ U1RX ����
    TRISFbits.TRISF3 = 0;     // RF3 ��Ϊ U1TX ���
    
    // 2. ���׹رճ�ͻ����
    SPI1STATbits.SPIEN = 0;   // ȷ�� SPI1 û����ռ RF2/RF3

    // 3. ���ò����� (���� Fcy=7.3728M, 9600bps ��Ϊ 11, �� Fcy=29.49M ��Ϊ 191)
    U1BRG = BAUD_RATE; 

    // 4. ����ģʽ
    U1MODE = 0;
    U1MODEbits.UARTEN = 1;    // ���� UART
    U1MODEbits.ALTIO = 0;     // 48�ŷ�װ: 0 ʹ�� RF2/RF3; 1 ʹ�ñ�������(����)
    
    // 5. ����״̬���ж�
    U1STA = 0;
    U1STAbits.UTXEN = 1;      // ����ʹ��
    
    IFS0bits.U1RXIF = 0;
    IEC0bits.U1RXIE = 1;      // �����ж�ʹ��
    
    // 6. RS485 ���� (��ѹ���𶯰�ͨ�� 0 Ϊ�գ�1 Ϊ��)
    TRISFbits.TRISF6 = 0;
    LATFbits.LATF6 = 1;       // Ĭ�Ͻ������ģʽ
}

/*
*********************************************************************************************************
*********************************************************************************************************
*/
/* UART �����ж� */
void __attribute__((__interrupt__)) _U1RXInterrupt (void)
{
    unsigned char temp_byte;

    // --- 1. Ӳ�������� (������ȼ�) ---
    if (U1STAbits.OERR == 1) 
    {
        // �����������ͨ������Ϊ CPU �������������ȼ��ж�̫�ã�û���ü��� FIFO
        U1STAbits.OERR = 0;   // Ӳ���淶���������� OERR ���ܼ�������
        MB.ErrorCount++;      // ��¼���������ֳ�ͨѶ�ȶ�������
    }
    
    if (U1STAbits.FERR == 1)
    {
        // ����֡����ͨ���ǵ�Ÿ��ţ�dv/dt������������ƫ��
        U1STAbits.FERR = 0;   // ������󣬶�����ǰ�����ֽ�
    }

    // --- 2. ���� FIFO ���� ---
    // ʹ�� while ѭ��ȷ������Ӳ����������������ֽ�
    while (U1STAbits.URXDA) 
    {
        temp_byte = U1RXREG;  // ��ȡӲ���Ĵ���

        // --- 3. ״̬���뱣���߼� ---
        if (MB.FrameReady == 0) 
        {
            // ����״̬�����������У�������������
            if (MB.RxCnt < MB_BUF_SIZE)
            {
                MB.RxBuf[MB.RxCnt] = temp_byte;
                MB.RxCnt++;
                
                // �յ��Ϸ��ֽڣ����� 3.5T ��ʱ��
                // ע�⣺������������ã���ר�ŵ� Timer �жϸ����ۼӺ��жϳ�ʱ
                MB.Timer35T = 0; 
            }
            else 
            {
                // �쳣����֡���ĳ����˶���Ļ���������
                // ���ԣ�ͨ��ѡ�����ü��������ȴ���һ֡�����߼�¼����
                MB.RxCnt = 0; 
            }
        }
        else 
        {
            // �쳣����ѭ����δ��������һ֡�����ֽھ͵�����
            // ���ԣ��ڸ�ѹ MPS �����£�Ϊ�˱�֤��ǰ���ڴ���ָ��������ԣ�
            // ����ѡ��������ֽڣ�������ԭ�л���������ֹ CRC У���ڼ����б��۸ģ�
            MB.ErrorCount++; 
        }
    }

    // --- 4. ����жϱ�־ ---
    IFS0bits.U1RXIF = 0;
}



/* �������ͺ��� */
void Modbus_Start_Transmit(unsigned char len)
{
    unsigned int crc;
    unsigned int i;
    
    if (len > (MB_BUF_SIZE - 2)) {
        MB.ErrorCount++;
        return;
    }

    crc = CRC16_Check((unsigned char *)MB.TxBuf, len);
    MB.TxBuf[len] = (unsigned char)(crc >> 8);
    MB.TxBuf[len + 1] = (unsigned char)(crc & 0xFF);
    
    MB.TxLen = len + 2;
    MB.TxPtr = 0;
    
    // �л�������ģʽ (�û�Ӳ���߼���0 Ϊ����)
    LATFbits.LATF6 = 0; 
    
    // ����ѭ�����ͣ���ֹ�ж�Ƕ�׵����߼�����
    for(i = 0; i < MB.TxLen; i++)
    {
        while(U1STAbits.UTXBF); // �ȴ�Ӳ�� FIFO �ռ�
        U1TXREG = MB.TxBuf[i];
    }
    
    // *** �ؼ����ȴ���λ�Ĵ�����գ�ȷ�����һ�� Stop Bit �뿪���� ***
    while(!U1STAbits.TRMT); 
    
    // --- Ӱ���������� (��� RS485 �Է�����) ---
    {
        unsigned char dummy;
        while(U1STAbits.URXDA) dummy = U1RXREG; // ���շ��Ͳ����Ļ�������
        U1STAbits.OERR = 0;                     // ǿ�Ƹ�λ�������
        IFS0bits.U1RXIF = 0;                    // ������յ��µ��жϱ�־
    }
    
    // �л��ؽ���ģʽ (�û�Ӳ���߼���1 Ϊ����)
    LATFbits.LATF6 = 1;
}

/* UART �����ж� */
void __attribute__((__interrupt__)) _U1TXInterrupt (void)
{
    IFS0bits.U1TXIF = 0;
    if (MB.TxPtr < MB.TxLen) 
      {
        U1TXREG = MB.TxBuf[MB.TxPtr++];
      } 
    else {
        // �ȴ�Ӳ����λ�Ĵ�������������� DE����ֹĩβ�ֽڽض�
        while(!U1STAbits.TRMT); 
        LATFbits.LATF6 = 1; // �л��ؽ���ģʽ
    }
}
/*
*********************************************************************************************************
*********************************************************************************************************
*/
/*
*********************************************************************************************************
* ��������: Update_Modbus_Registers
* ��������: ��ϵͳ����ͬ���� Modbus �Ĵ���ӳ��� (Modbus_Regs[])
* ��ע: �ϸ��Ӧ���� Uart2 �ı����߼���ʵ�����ݿ�Э��ͬ��
*********************************************************************************************************
*/
void Update_Modbus_Registers(void)
{
    unsigned int inputBits = 0;
    unsigned int outputBits = 0;
    unsigned int SystemStatusBits = 0;
    unsigned int tempStatus = 0;

    // --- 1. ������� (��/����״̬����ʾ��ʵֵ����������) ---
    if ((SysStatus == START) || (SysStatus == RUN))
    {
        Modbus_Regs[0] = ADI.Ia; 
        Modbus_Regs[1] = ADI.Ib; 
        Modbus_Regs[2] = ADI.Ic; 
    }
    else
    {
        Modbus_Regs[0] = 0;
        Modbus_Regs[1] = 0;
        Modbus_Regs[2] = 0;
    }

    // --- 2. �����ѹ ---
    Modbus_Regs[3] = MainParams.Ua;
    Modbus_Regs[4] = MainParams.Ub;
    Modbus_Regs[5] = MainParams.Uc;

    // --- 3. IO�����״̬��� (�߼�ȡ��: 0Ϊ��Ч) ---
    if(INPUT_START == 0)    inputBits |= 0x0001;
    if(INPUT_STOP == 0)     inputBits |= 0x0002;
    if(INPUT_READY == 0)    inputBits |= 0x0004;
    if(INPUT_RUN_CHECK == 0)inputBits |= 0x0008;
    if(INPUT_NO_USE == 0)   inputBits |= 0x0010;
    if(INPUT_in6 == 0)      inputBits |= 0x0020;
    if(INPUT_in7 == 0)      inputBits |= 0x0040;
    if(INPUT_in8 == 0)      inputBits |= 0x0080;
    if(INPUT_in9 == 0)      inputBits |= 0x0100;
    if(INPUT_in10 == 0)     inputBits |= 0x0200;
    if(Functionswitch.FWD_REV == 1) inputBits |= 0x8000; // 1Ϊ��ת
    Modbus_Regs[6] = inputBits;

    // --- 4. IO�����״̬��� (�߼�: 1Ϊ��Ч) ---
    if(OUTPUT_READY == 1)   outputBits |= 0x0001;
    if(OUTPUT_START == 1)   outputBits |= 0x0002;
    if(OUTPUT_TRIGGER == 1) outputBits |= 0x0004;
    if(OUTPUT_RUN_ON == 1)  outputBits |= 0x0008;
    if(OUTPUT_RUN_OFF == 1) outputBits |= 0x0010;
    if(OUTPUT_ALARM == 1)   outputBits |= 0x0020;
    if(OUTPUT_K5 == 1)      outputBits |= 0x0040;
    if(OUTPUT_K6 == 1)      outputBits |= 0x0080;
    if(OUTPUT_K7 == 1)      outputBits |= 0x0100;
    if(OUTPUT_K8 == 1)      outputBits |= 0x0200;
    Modbus_Regs[7] = outputBits;

    // --- 5. ϵͳ����״̬ӳ�� ---
    tempStatus = SysStatus;
    if (tempStatus == 0 || tempStatus == 1) 
    {
        if (lowVoltageTest == 0xaaaa) Modbus_Regs[8] = 4; // ��ѹ����״̬
        else Modbus_Regs[8] = tempStatus;
    }
    else if (tempStatus == 2 || tempStatus == 3) Modbus_Regs[8] = 2; // ����/��������
    else if (tempStatus == 4) Modbus_Regs[8] = 3; // ��ͣ
    else if (tempStatus == 5) Modbus_Regs[8] = 5; // ����
    else Modbus_Regs[8] = 0;

    // --- 6. ϵͳʵʱ���� ---
    Modbus_Regs[9]  = MainParams.Temperature;
    Modbus_Regs[10] = Fault.Byte;
    Modbus_Regs[11] = StartParams.StartTime1s;
    Modbus_Regs[12] = MainParams.frequency;
    Modbus_Regs[13] = Version;
    Modbus_Regs[14] = compareACnt;
    Modbus_Regs[15] = ProtectParams.intevalmin;

    // --- 7. ϵͳ״̬λ SystemStatusBits ---
    if(phasecompareError == 1) SystemStatusBits |= 0x0001; 
    if(Input.Ready == 1)       SystemStatusBits |= 0x0002; 
    if(StartOFTOK == 1)        SystemStatusBits |= 0x0004; 
    if(MainParams.Temperature < ProtectParams.Temperature || Functionswitch.TDetection == 0)
                               SystemStatusBits |= 0x0008; 
    Modbus_Regs[16] = SystemStatusBits;

    // --- 8. ��չ ADC ���� ---
    if (Functionswitch.Delay_Zero == 0) Modbus_Regs[17] = LT;
    else Modbus_Regs[17] = MainParams.In;

    Modbus_Regs[18] = StartParams.OutData;
    Modbus_Regs[19] = step11;
    Modbus_Regs[20] = AdcParams.pf;
    Modbus_Regs[21] = AdcParams.acos_max;
    Modbus_Regs[22] = AdcParams.Imax;
    Modbus_Regs[23] = AdcParams.Laststarttime;
    Modbus_Regs[24] = AdcParams.Ud;

  }

void Write_Modbus_Command(void)
 {

    unsigned int begin;
    unsigned int ugmin;

    // 1. ��ȡ��λ���·���ԭʼ���� (���� Modbus �Ĵ��� 0x0067)
    // ���� Modbus_Slave_App �Ѿ�������д�� StartParams.AdjustData
    
    // 2. ����Ŀ������Ŀ�� (Span)
    // ���ӷ����Ա�̣�ȷ�����޴������ޣ���ֹ���ָ�������ӳ��
    if (StartParams.Ugmin < StartParams.BeginVoltage)
    {
        ugmin=StartParams.Ugmin>>10;
        begin=StartParams.BeginVoltage>>10;
        uSpan = begin-ugmin;

        // 3. �������ż���: Y = A + (X * Span) / 27648
        // ǿ��ת��Ϊ unsigned long ȷ�� 32 λ�˷�ִ��
        ulTempCalc = (unsigned long)StartParams.AdjustData * uSpan;
        
        // ִ�г�����ȡ����һ��
        // ���� 13824 (�� 27648/2) ��ʵ����������Ч������߿��ƾ���
        StartParams.Data_remote = StartParams.Ugmin + (unsigned long)(((ulTempCalc + 13824) / 27648)<<10);

        // 远程目标值必须限制在起动范围内，避免旧值或异常值引起跳变
        if(StartParams.Data_remote < StartParams.Ugmin)
        {
            StartParams.Data_remote = StartParams.Ugmin;
        }
        if(StartParams.Data_remote > StartParams.BeginVoltage)
        {
            StartParams.Data_remote = StartParams.BeginVoltage;
        }
    }

    else
    {
        // ��������ȵ����
        StartParams.Data_remote = StartParams.BeginVoltage;
    }

     
 }
/*
*********************************************************************************************************
*********************************************************************************************************
*/
//���ֽڵ�λ��������ֽڸ�λ���
unsigned int CRC16_Check(unsigned char *Pushdata,unsigned char length)  
{  
  unsigned int  Reg_CRC = 0xffff;  
  unsigned char Temp_reg = 0x00;  
  unsigned char i,j;   
 	
  for( i = 0; i<length ;i++)
   {  
   Reg_CRC^= *Pushdata++;  
   for (j = 0; j<8; j++)  
   {       
   	if (Reg_CRC & 0x0001)  
   	Reg_CRC=Reg_CRC>>1^0xA001;  
	else  
	Reg_CRC >>=1;  
   }    
   }  
   Temp_reg=Reg_CRC>>8;  
   return (Reg_CRC<<8|Temp_reg);  
} 


