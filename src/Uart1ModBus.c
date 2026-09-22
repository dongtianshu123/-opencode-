/*
*********************************************************************************************************
* MPS SOURCE

*********************************************************************************************************
*/

/* 寄存器地址映射 - 映射到Modbus内部寄存器 */
#define REG_SYS_STATUS    0x0000  // 系统状态 (只读)
#define REG_FAULT_CODE    0x0001  // 故障代码 (只读)
#define REG_CURRENT_A     0x0002  // A相电流 (只读)
#define REG_VOLTAGE_A     0x0003  // A相电压 (只读)
#define REG_START_CMD     0x0064  // 0x64: 远程起动命令 (可写)
#define REG_STOP_CMD      0x0065  // 0x65: 远程停止命令

#define MB_REG_MAX        128     // 寄存器区大小
#define MB_BUF_SIZE       128
#define MB_MAX_READ_REGS  ((MB_BUF_SIZE - 5) / 2)
#define MB_MAX_WRITE_REGS ((MB_BUF_SIZE - 9) / 2)
unsigned int Modbus_Regs[MB_REG_MAX];
extern unsigned int StartOFTOK;
extern unsigned int inputBits;
extern unsigned int outputBits;
    unsigned long ulTempCalc;  // 32位中间变量，防止乘法溢出
    unsigned long  uSpan;       // 输出电压跨度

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
*/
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

/* 通信监测参数 */
#define MB_COMM_TIMEOUT_10MS  1000       /* 通信中断判定时间 (10ms单位, 200=2s) */
#define MB_COMM_FAST_STEP     20000UL   /* 通信中断后快速斜坡步进 (<<10缩放单位, 约1~1.3s走完全程) */
/*
*********************************************************************************************************
* LOCAL VARIABLES
*********************************************************************************************************
*/
static unsigned int  Modbus_CommTimer;  /* 通信空闲计时器 (10ms单位) */
static unsigned char Modbus_CommLost;   /* 通信中断标志: 0=正常 1=中断 */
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
*********************************************************************************************************
* 函数名称: Modbus_Slave_App
* 函数功能: Modbus从站协议处理函数 - 读取(03)写入(06)多写(16)
* 优化要点: 处理 0x64/65/66/67 远程启停逻辑及强制写安全校验
* 新增功能: 通信监测 - 收到本站有效帧时复位通信看门狗, 判定通信恢复
*********************************************************************************************************
*/
void Modbus_Slave_App(void)
{
    unsigned int startAddr, regNum, i;
    unsigned int crcCalc, crcRecv;
    unsigned int writeVal;
    unsigned int byteCnt;

    if (MB.FrameReady == 0) return; // 无完整帧则退出

    // 1. 站号与长度基础校验
    if (MB.RxBuf[0] != StartParams.modbusaddr || MB.RxCnt < 4) goto RESET_MB;

    // 2. CRC 校验 (调用库提供的 CRC16_Check)
    crcCalc = CRC16_Check((unsigned char *)MB.RxBuf, MB.RxCnt - 2);
    crcRecv = (unsigned int)MB.RxBuf[MB.RxCnt - 2] << 8 | MB.RxBuf[MB.RxCnt - 1];
    if (crcCalc != crcRecv) goto RESET_MB;

    /* 通信正常: 复位通信监测计时, 并清除通信中断标志 */
    Modbus_CommTimer = 0;
    if (Modbus_CommLost)
    {
        Modbus_CommLost = 0;                /* 通信恢复 */
        StartParams.FirstReachFlag = 0;     /* 让 SoftStart 重新缓动逼近新目标 */
    }

    // 3. 功能码处理
    switch (MB.RxBuf[1])
    {
        case 0x03: // --- 读取多个寄存器 ---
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

        case 0x06: // --- 写入单个寄存器 (远程/遥控) ---
            if (MB.RxCnt != 8) break;
            startAddr = (unsigned int)MB.RxBuf[2] << 8 | MB.RxBuf[3];
            writeVal  = (unsigned int)MB.RxBuf[4] << 8 | MB.RxBuf[5];

            if (startAddr < MB_REG_MAX) {
                // 更新数据到寄存器映射区
                Modbus_Regs[startAddr] = writeVal;

                // 处理远程控制执行逻辑
                switch (startAddr)
                {
                    case 0x0064: // 远程起动
                        if (writeVal == 0x00AA) {
                            Input.Start = 1; // 置位起动逻辑
                        }
                        break;

                    case 0x0065: // 远程停止
                        if (writeVal == 0x00BB) {
                            Input.Stop = 1;  // 置位停止逻辑
                        }
                        break;

                    case 0x0066: // 远程故障复位
                        if (writeVal == 0x00CC) {
                            // 执行故障复位逻辑
                            Fault.Byte = 0;
                            Input.reset = 1;
                        }
                        break;

                    case 0x0067: // 远程遥控写指令
                        // 直接写入数据，覆盖范围为 0-0xFFFF
                        StartParams.AdjustData = writeVal;
                        break;
                    case 0x0068: // 模式指令，临时控制模式为4
                        //
                        StartParams.ControlMode=4;
                        break;


                    default:
                        // 其他写寄存器逻辑
                        break;
                }

                // 按 Modbus 标准对06 功能码执行原样回显
                for(i = 0; i < 6; i++) MB.TxBuf[i] = MB.RxBuf[i];
                Modbus_Start_Transmit(6);
            }
            break;

        case 0x10: // --- 写入多个寄存器 ---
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
    // 1. 配置引脚方向 (48引脚 5011 专用)
    TRISFbits.TRISF2 = 1;     // RF2 设为 U1RX 输入
    TRISFbits.TRISF3 = 0;     // RF3 设为 U1TX 输出

    // 2. 先关闭冲突外设
    SPI1STATbits.SPIEN = 0;   // 确保 SPI1 没有占用 RF2/RF3

    // 3. 设置波特率 (晶振 Fcy=7.3728M, 9600bps 为 11, 当 Fcy=29.49M 为 191)
    U1BRG = BAUD_RATE;

    // 4. 配置模式
    U1MODE = 0;
    U1MODEbits.UARTEN = 1;    // 开启 UART
    U1MODEbits.ALTIO = 0;     // 48脚封装: 0 使用 RF2/RF3; 1 使用备用引脚(异步)

    // 5. 配置状态控制中断
    U1STA = 0;
    U1STAbits.UTXEN = 1;      // 发送使能

    IFS0bits.U1RXIF = 0;
    IEC0bits.U1RXIE = 1;      // 接收中断使能

    // 6. RS485 方向 (接收器驱动通过 0 为收，1 为发)
    TRISFbits.TRISF6 = 0;
    LATFbits.LATF6 = 1;       // 默认接收模式
}

/*
*********************************************************************************************************
*********************************************************************************************************
*/
/* UART 接收中断 */
void __attribute__((__interrupt__)) _U1RXInterrupt (void)
{
    unsigned char temp_byte;

    // --- 1. 硬件错误处理 (最高优先级) ---
    if (U1STAbits.OERR == 1)
    {
        // 过载错误：通信波特率或者 CPU 中断优先级太高，没有设置硬件 FIFO
        U1STAbits.OERR = 0;   // 硬件规范要求必须软件清零 OERR 才能继续接收
        MB.ErrorCount++;      // 记录错误次数，现场通讯稳定性参考
    }

    if (U1STAbits.FERR == 1)
    {
        // 帧错误通常是因为电磁干扰，dv/dt 过大，数据传输偏移
        U1STAbits.FERR = 0;   // 清除标志，丢弃当前错误字节
    }

    // --- 2. 读取 FIFO 数据 ---
    // 使用 while 循环确保处理硬件接收到的所有字节
    while (U1STAbits.URXDA)
    {
        temp_byte = U1RXREG;  // 读取硬件寄存器

        // --- 3. 状态机与保护逻辑 ---
        if (MB.FrameReady == 0)
        {
            // 空闲状态，正在接收中，无完整帧
            if (MB.RxCnt < MB_BUF_SIZE)
            {
                MB.RxBuf[MB.RxCnt] = temp_byte;
                MB.RxCnt++;

                // 收到合法字节，重置 3.5T 计时器
                // 注意：当前未使用，专门的 Timer 中断负责累加和判断超时
                MB.Timer35T = 0;
            }
            else
            {
                // 异常处理：帧的长度超过规定的缓冲区长度
                // 策略：通过清空数据并等待下一帧，或者记录异常
                MB.RxCnt = 0;
            }
        }
        else
        {
            // 异常：接收过程中，如果未处理完一帧，有新的字节到来
            // 策略：在高压 MPS 环境下，为了保证当前指令处理的一致性，
            // 选择丢弃新的字节，避免破坏原有的缓冲区，防止 CRC 校验在计算中被篡改
            MB.ErrorCount++;
        }
    }

    // --- 4. 清除中断标志 ---
    IFS0bits.U1RXIF = 0;
}



/* 数据发送函数 */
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

    // 切换到发送模式 (用户硬件逻辑：0 为发送)
    LATFbits.LATF6 = 0;

    // 采用循环发送，防止中断嵌套导致逻辑错误
    for(i = 0; i < MB.TxLen; i++)
    {
        while(U1STAbits.UTXBF); // 等待硬件 FIFO 空出空间
        U1TXREG = MB.TxBuf[i];
    }

    // *** 关键：等待移位寄存器清空，确保最后一个 Stop Bit 离开总线 ***
    while(!U1STAbits.TRMT);

    // --- 影响接收清理 (兼做 RS485 方向切换) ---
    {
        unsigned char dummy;
        while(U1STAbits.URXDA) dummy = U1RXREG; // 清除发送回环接收到的垃圾数据
        U1STAbits.OERR = 0;                     // 强制清除溢出标志
        IFS0bits.U1RXIF = 0;                    // 防止响应新的中断标志
    }

    // 切换回接收模式 (用户硬件逻辑：1 为接收)
    LATFbits.LATF6 = 1;
}

/* UART 发送中断 */
void __attribute__((__interrupt__)) _U1TXInterrupt (void)
{
    IFS0bits.U1TXIF = 0;
    if (MB.TxPtr < MB.TxLen)
      {
        U1TXREG = MB.TxBuf[MB.TxPtr++];
      }
    else {
        // 等待硬件移位寄存器清空并撤销 DE，防止末尾字节截断
        while(!U1STAbits.TRMT);
        LATFbits.LATF6 = 1; // 切换回接收模式
    }
}
/*
*********************************************************************************************************
*********************************************************************************************************
*/
/*
*********************************************************************************************************
* 函数名称: Update_Modbus_Registers
* 函数功能: 将系统状态同步到 Modbus 寄存器映射区 (Modbus_Regs[])
* 备注: 严格对应，需在 Uart2 的波特率逻辑及数据帧协议同步
*********************************************************************************************************
*/
void Update_Modbus_Registers(void)
{
    unsigned int inputBits = 0;
    unsigned int outputBits = 0;
    unsigned int SystemStatusBits = 0;
    unsigned int StartProcessBits = 0;
    unsigned int tempStatus = 0;

    // --- 1. 电流量 (启动/运行状态，显示真实值) ---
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

    // --- 2. 电网电压 ---
    Modbus_Regs[3] = MainParams.Ua;
    Modbus_Regs[4] = MainParams.Ub;
    Modbus_Regs[5] = MainParams.Uc;

    // --- 3. IO输入状态映射 (逻辑取反: 0为有效) ---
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
    if(Functionswitch.FWD_REV == 1) inputBits |= 0x8000; // 1为反转
    Modbus_Regs[6] = inputBits;

    // --- 4. IO输出状态映射 (逻辑: 1为有效) ---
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

    // --- 5. 系统运行状态映射 ---
    tempStatus = SysStatus;
    if (tempStatus == 0 || tempStatus == 1)
    {
        if (lowVoltageTest == 0xaaaa) Modbus_Regs[8] = 4; // 低压测试状态
        else Modbus_Regs[8] = tempStatus;
    }
    else if (tempStatus == 2 || tempStatus == 3) Modbus_Regs[8] = 2; // 起动/停止状态
    else if (tempStatus == 4) Modbus_Regs[8] = 3; // 停止
    else if (tempStatus == 5) Modbus_Regs[8] = 5; // 运行
    else Modbus_Regs[8] = 0;

    // --- 6. 系统实时数据 ---
    Modbus_Regs[9]  = MainParams.Temperature;
    Modbus_Regs[10] = Fault.Byte;
    Modbus_Regs[11] = StartParams.StartTime1s;
    Modbus_Regs[12] = MainParams.frequency;
    Modbus_Regs[13] = Version;
    Modbus_Regs[14] = compareACnt;
    Modbus_Regs[15] = ProtectParams.intevalmin;

    // --- 7. 系统状态位 SystemStatusBits ---
    if(phasecompareError == 1) SystemStatusBits |= 0x0001;
    if(Input.Ready == 1)       SystemStatusBits |= 0x0002;
    if(StartOFTOK == 1)        SystemStatusBits |= 0x0004;
    if(MainParams.Temperature < ProtectParams.Temperature || Functionswitch.TDetection == 0)
                               SystemStatusBits |= 0x0008;
    Modbus_Regs[16] = SystemStatusBits;

    // --- 8. 扩展 ADC 数据 ---
    if (Functionswitch.Delay_Zero == 0) Modbus_Regs[17] = LT;
    else Modbus_Regs[17] = MainParams.In;

    Modbus_Regs[18] = StartParams.OutData;
    Modbus_Regs[19] = step11;
    Modbus_Regs[20] = AdcParams.pf;
    Modbus_Regs[21] = AdcParams.acos_max;
    Modbus_Regs[22] = AdcParams.Imax;
    Modbus_Regs[23] = AdcParams.Laststarttime;
    Modbus_Regs[24] = AdcParams.Ud;
    Modbus_Regs[25] = Modbus_CommLost;   // 通信中断标志: 1=已中断, 0=正常
    Modbus_Regs[26] = AdcParams.delaylimit;

    if(StartState.UpCarIaF == 1) StartProcessBits |= 0x0001;
    if(StartState.UpCarIbF == 1) StartProcessBits |= 0x0002;
    if(StartState.UpCarIcF == 1) StartProcessBits |= 0x0004;
    if(StartState.StartNormF == 1) StartProcessBits |= 0x0008;
    if(StartState.TurnRunF == 1) StartProcessBits |= 0x0010;
    if(StartState.PulseF == 1) StartProcessBits |= 0x0020;
    if(StartState.stopflag == 1) StartProcessBits |= 0x0040;
    if(Input.Ready == 1) StartProcessBits |= 0x0080;
    if(StartOFTOK == 1) StartProcessBits |= 0x0100;
    if(StartState.ZeroOk == 1) StartProcessBits |= 0x0200;
    if(MainParams.Temperature < ProtectParams.Temperature || Functionswitch.TDetection == 0) StartProcessBits |= 0x0400;
    Modbus_Regs[27] = StartProcessBits;

  }

void Write_Modbus_Command(void)
 {

    unsigned int begin;
    unsigned int ugmin;

    /* ===================== 通信监测 =====================
     * 该函数每 10ms 被主循环调用一次, 兼作通信看门狗:
     * - Modbus_Slave_App 在收到本站有效帧时复位 Modbus_CommTimer
     * - 超过 MB_COMM_TIMEOUT_10MS 未收到有效帧, 判定通信中断
     * ==================================================== */
    if (Modbus_CommTimer < 0xFF00) Modbus_CommTimer++;          /* 空闲计时累加 */
    if (Modbus_CommTimer > MB_COMM_TIMEOUT_10MS)
    {
        Modbus_CommLost = 1;                                    /* 判定通信中断 */
    }

    if (Modbus_CommLost)
    {
        /* 仅远程设定模式(ControlMode==4)需要强制降低触发角输出 */
        if (StartParams.ControlMode == 4)
        {
            /* 目标: 物理输出最低, 即触发延时最大(BeginVoltage) */
            StartParams.Data_remote = StartParams.BeginVoltage;
            /* 重新进入斜坡逼近, 避免 SoftStart 直接赋值造成角度突变 */
            StartParams.FirstReachFlag = 0;
            /* 快速斜坡: 每 10ms 步进逼近目标, 约 1~1.3 秒走完全程 */
            if (StartParams.Data < StartParams.Data_remote)
            {
                StartParams.Data += MB_COMM_FAST_STEP;
                if (StartParams.Data > StartParams.Data_remote)
                {
                    StartParams.Data = StartParams.Data_remote;
                }
            }
        }
        return;                                                 /* 中断期间不再采用 PLC 目标 */
    }

    // 1. 获取当前斜坡阶段原始数据 (来自 Modbus 寄存器 0x0067)
    // 说明 Modbus_Slave_App 已经完成写入 StartParams.AdjustData

    // 2. 计算目标输出的目标 (Span)
    // 将远程目标值必须限制在起动范围内，防止错误数据引起输出跳变
    if (StartParams.Ugmin < StartParams.BeginVoltage)
    {
        ugmin=StartParams.Ugmin>>10;
        begin=StartParams.BeginVoltage>>10;
        uSpan = begin-ugmin;

        // 3. 远程斜坡计算: Y = A + (X * Span) / 27648
        // 强制转换为 unsigned long 确保 32 位乘法执行
        ulTempCalc = (unsigned long)StartParams.AdjustData * uSpan;

        // 执行舍入，取约为一圈
        // 加上 13824 (即 27648/2) 以实现四舍五入，提高控制精度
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
        // 电压相等的情况
        StartParams.Data_remote = StartParams.BeginVoltage;
    }


 }
/*
*********************************************************************************************************
*********************************************************************************************************
*/
/* CRC16 校验函数: Modbus RTU 结果低字节在前 */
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
