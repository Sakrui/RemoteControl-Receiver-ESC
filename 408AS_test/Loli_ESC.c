#include <reg51.h>
#include <intrins.h>
#define u8 unsigned char
#define u16 unsigned int

//----------------------------------------------------------
// STC15寄存器声明

sfr P3M1 = 0xb1;
sfr P3M0 = 0xb2;
sfr AUXR = 0x8e;
sfr T2H = 0xd6;
sfr T2L = 0xd7;
sfr IE2 = 0xaf;

//----------------------------------------------------------
// 引脚定义
sbit AL = P3 ^ 4;
sbit BL = P3 ^ 3;

sbit IN1 = P3 ^ 0;
sbit IN2 = P3 ^ 1;

sbit MIX_PIN = P3 ^ 5;

//----------------------------------------------------------
// MOS开关宏定义

#define AL_ON AL = 1
#define AL_OFF AL = 0
#define BL_ON BL = 1
#define BL_OFF BL = 0

main()
{
    AL_OFF, BL_OFF;
    P3M0 = 0x18;

    IE = 0x80;
    IE2 = 0x04;
    T2L = 0xF6;
    T2H = 0xFF;
    AUXR = 0x10;
}

void T2_isr() interrupt 12
{
}