#include <reg51.h>
#include <intrins.h>
#define u8 unsigned char
#define u16 unsigned int

#define FOSC_M 12

// 15系列新增寄存器
sfr IAP_DATA = 0xc2;
sfr IAP_ADDRH = 0xc3;
sfr IAP_ADDRL = 0xc4;
sfr IAP_CMD = 0xc5;
sfr IAP_TRIG = 0xc6;
sfr IAP_CONTR = 0xc7;

sfr AUXR = 0x8e;
sfr T2H = 0xd6;
sfr T2L = 0xd7;
sfr IE2 = 0xaf;
sfr P1ASF = 0x9d;
sfr ADC_CONTR = 0xbc;
sfr ADC_RES = 0xbd;
sfr ADC_RESL = 0xbe;

sfr P5 = 0xc8;
sfr P0M0 = 0x94;
sfr P1M0 = 0x92;
sfr P2M0 = 0x96;
sfr P3M0 = 0xb2;
sfr P4M0 = 0xb4;
sfr P1M1 = 0x91;

sfr P_SW1 = 0xA2; // 外设功能切换寄存器1
sfr CMOD = 0xd9;
sfr CCON = 0xd8;
sfr CCAPM0 = 0xda;
sfr CCAPM1 = 0xdb;
sfr CCAPM2 = 0xdc;
sfr CCAP0H = 0xfa;
sfr CCAP1H = 0xfb;
sfr CCAP2H = 0xfc;
sfr CL = 0xe9;
sfr CH = 0xf9;
sfr PCA_PWM0 = 0xf2;
sfr PCA_PWM1 = 0xf3;
sfr PCA_PWM2 = 0xf4;

sbit CH1 = P1 ^ 0; // 定义8个通道输出
sbit CH2 = P1 ^ 1;
sbit CH3 = P1 ^ 2;
sbit CH4 = P1 ^ 3;
sbit CH5 = P1 ^ 4;
sbit CH6 = P1 ^ 5;
sbit CH7 = P1 ^ 6;
sbit CH8 = P1 ^ 7;

sbit MDO = P1 ^ 5; // 定义无线模块的管脚
sbit SCK = P5 ^ 4;
sbit CE = P5 ^ 5;
sbit IRQ = P1 ^ 4;
sbit MDI = P1 ^ 3;
sbit CSN = P1 ^ 2;

u16 temp1, temp2; // u16
u8 t_output;
u16 Global[8] = {1023};
u16 data Data[8] = {1023};
u16 idata Idata[8] = {1023};
u16 xdata Xdata[8] = {1023};
u8 Timer_t;
u16 CH_data[8] = {512, 0, 658, 731, 804, 877, 950, 1023};
u8 key;

void UART_send(u8 byte)
{
    SBUF = byte; // 将要发送的字节写入到串口数据寄存器 SBUF
    while (!TI)
        ;   // 等待发送完成
    TI = 0; // 发送完成后清零发送完成标志 TI
}
void CH_Init()
{
    CH1 = 0;
    CH2 = 0;
    CH3 = 0;
    CH4 = 0;
    CH5 = 0;
    CH6 = 0;
    CH7 = 0;
    CH8 = 0;
    // delay_ms(200);
    P1M0 = 0xff;
}
void T0_Init()
{
    IP = 0x02; // T0高优先(定时器0)
    IE = 0x82; // 允许T0中断
    // TMOD = 0x01; // 不自动重装模式
    TR0 = 1; // 打开T0定时器 时钟12T
}

#define Timer_16Bit_1T_us(_us) (u16)(0x10000 - (_us) * FOSC_M)

void UART_Init()
{
    // bps=溢出率/4
    // 溢出率=sysCLK/[H,L]
    SCON = 0x40;
    T2L = 0xE6;
    T2H = 0xFF;
    AUXR |= 0x15; // T2为Serial_1波特率发生器
                  // T2时钟为1T
}

main()
{
    u16 mainData[8] = {1023};
    CH_Init();
    T0_Init();
    UART_Init();

    while (1)
    {
        (key == 9) ? key = 1 : key++;
        UART_send(key);
    }
}

void ET0_isr() interrupt 1 // 定时器0用作信号输出
{
    // u16 Local[8] = {1023};

    // CH1 = 1;
    // temp1 = Local[0];
    // CH1 = 0;

    t_output++;

    switch (t_output)
    {
    case 1:
        CH1 = 1;
        // temp2 = 0x1F63C - temp1;
        //  TL0 = temp2, TH0 = temp2 >> 8; // 2500
        temp1 = 0xFE0C - CH_data[7] - CH_data[7] * 61 / 64;
        CH1 = 0;
        TH0 = 0xff, TL0 = 0xff;
        break;

        // case 2:
        //     CH1 = 1;
        //     // temp1 = 0xFE0C - CH_data[7] / 64 * 125;
        //     // TL0 = temp1, TH0 = temp1 >> 8;
        //     temp1 = mianData[0];
        //     CH1 = 0;
        //     TH0 = 0xfe, TL0 = 0x0c;
        //     break;

    case 2:
        CH2 = 1;
        temp1 = 0xFE0C - CH_data[7] * 3 / 2 - CH_data[7] * 29 / 64;
        CH2 = 0;
        TH0 = 0xff, TL0 = 0xff;
        break;
    case 3:
        CH3 = 1;
        // temp1 = 0xFE0C - (CH_data[7] * 25 >> 1) * 5 >> 5;
        CH3 = 0;
        TH0 = 0xff, TL0 = 0xff;
        break;
    case 4:
        CH4 = 1;
        temp1 = 0xFE0C - CH_data[7] * 2 + CH_data[7] * 3 / 64;
        CH4 = 0;
        //  TH0 = 0xff, TL0 = 0xff;
        TL0 = temp1, TH0 = temp1 >> 8;
        // CH4 = 0;
        break;
    case 5:
        CH5 = 1;
        // temp1 = Xdata[0];
        // CH5 = 0;
        // t_output = 0;
        TH0 = 0xf6, TL0 = 0x3c;
        break;
    case 6:
        CH5 = 0;
        t_output = 0;
        TH0 = 0xff, TL0 = 0xff;
        break;
    }

    // switch (t_output)
    // {
    // case 1:
    //     // 输出舵量
    //     CH1 = 1;

    //     temp2 = 0x1F63C - temp1;
    //     TL0 = temp2, TH0 = temp2 >> 8; // 280~1661/脉宽
    //     break;

    // case 2:
    //     CH1 = 0;

    //     // temp1 = 64725 - CH_data[1] * 27 / 20; // 0~1382/值
    //     temp1 = 0xFE0C - CH_data[1] * 2 + CH_data[1] * 3 / 64;
    //     TL0 = temp1, TH0 = temp1 >> 8; // 125/64 500~2498(2500)/脉宽
    //     break;

    // case 3:

    //     CH2 = 1;

    //     temp2 = 0x1F63C - temp1; // 2500us*8/周期
    //     TL0 = temp2, TH0 = temp2 >> 8;
    //     break;

    // case 4:

    //     CH2 = 0;

    //     temp1 = 0xFE0C - CH_data[2] * 2 + CH_data[2] * 3 / 64;
    //     TL0 = temp1, TH0 = temp1 >> 8;
    //     break;

    // case 5:

    //     CH3 = 1;

    //     temp2 = 0x1F63C - temp1;
    //     TL0 = temp2, TH0 = temp2 >> 8;
    //     break;

    // case 6:

    //     CH3 = 0;

    //     temp1 = 0xFE0C - CH_data[3] * 2 + CH_data[3] * 3 / 64;
    //     TL0 = temp1, TH0 = temp1 >> 8;
    //     break;

    // case 7:

    //     CH4 = 1;

    //     temp2 = 0x1F63C - temp1;
    //     TL0 = temp2, TH0 = temp2 >> 8;
    //     break;

    // case 8:

    //     CH4 = 0;

    //     temp1 = 0xFE0C - CH_data[4] * 2 + CH_data[4] * 3 / 64;
    //     TL0 = temp1, TH0 = temp1 >> 8;
    //     break;

    // case 9:

    //     CH5 = 1;

    //     temp2 = 0x1F63C - temp1;
    //     TL0 = temp2, TH0 = temp2 >> 8;
    //     break;

    // case 10:

    //     CH5 = 0;

    //     temp1 = 0xFE0C - CH_data[5] * 2 + CH_data[5] * 3 / 64;
    //     TL0 = temp1, TH0 = temp1 >> 8;
    //     break;

    // case 11:

    //     CH6 = 1;

    //     temp2 = 0x1F63C - temp1;
    //     TL0 = temp2, TH0 = temp2 >> 8;
    //     break;

    // case 12:
    //     CH6 = 0;

    //     temp1 = 0xFE0C - CH_data[6] * 2 + CH_data[6] * 3 / 64;
    //     TL0 = temp1, TH0 = temp1 >> 8;
    //     break;

    // case 13:
    //     CH7 = 1;

    //     temp2 = 0x1F63C - temp1;
    //     TL0 = temp2, TH0 = temp2 >> 8;
    //     break;

    // case 14:
    //     CH7 = 0;

    //     temp1 = 0xFE0C - CH_data[7] * 2 + CH_data[7] * 3 / 64;
    //     TL0 = temp1, TH0 = temp1 >> 8;
    //     break;

    // case 15:
    //     CH8 = 1;

    //     temp2 = 0x1F63C - temp1;
    //     TL0 = temp2, TH0 = temp2 >> 8;
    //     break;

    // case 16:
    //     CH8 = 0;

    //     temp1 = 0xFE0C - CH_data[0] * 2 + CH_data[0] * 3 / 64;
    //     TL0 = temp1, TH0 = temp1 >> 8;
    //     t_output = 0;
    //     break;
    // }
}