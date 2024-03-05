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

sbit IN_MIX = P3 ^ 5;

//----------------------------------------------------------
// MOS开关宏定义

#define AL_ON AL = 1
#define AL_OFF AL = 0
#define BL_ON BL = 1
#define BL_OFF BL = 0

//----------------------------------------------------------
// 软件PWM

u8 PWM_count;
u8 PWM_duty_A;
u8 PWM_duty_B;

u8 PWM_value;

//----------------------------------------------------------
// 控制

u16 timer1, timer2;

u16 pulse;
u8 lose_A, lose_B;

u16 IN1_H_time, IN2_H_time;
bit IN1_last, IN2_last;

bit get_pulse1, get_pulse2;
bit get_new;

int pulse1, pulse2;
int mix_x, mix_y;

bit mix_en;

void delay_ms(u16 ms) // STC15 @12.000MHz
{
	u16 i;

	do
	{
		i = 12000000 / 13022;

		_nop_(), _nop_(), _nop_();
		while (--i)
			;
	} while (--ms);
}

main()
{

	AL_OFF; // 上电关闭输出
	BL_OFF;
	P3M0 = 0x18; // IO推挽输出

	delay_ms(400);

	IE = 0x80;
	IE2 = 0x04;	 // 允许T2中断
	T2L = 0xF6;	 // 开启软件PWM
	T2H = 0xFF;	 // 10us 100KHz
	AUXR = 0x10; // 使能T2 12T

	mix_en = IN_MIX; // 混控模式引脚

	while (1)
	{

		if (get_pulse1)
		{
			get_pulse1 = 0;

			pulse = IN1_H_time;
			IN1_H_time = 0;

			if (pulse > 85 && pulse < 215) // 只受理合理舵量范围
			{
				timer1 = 0;

				if (pulse < 105) // 1.05~1.95ms脉宽
					pulse = 105; // 舵量限幅 1050~1950
				if (pulse > 195)
					pulse = 195;

				if (lose_A)
					lose_A--; // 丢信号重连保护
				else
					get_new = 1, pulse1 = pulse;
			}
		}

		if (get_pulse2)
		{
			get_pulse2 = 0;

			pulse = IN2_H_time;
			IN2_H_time = 0;

			if (pulse > 85 && pulse < 215)
			{
				timer2 = 0;

				if (pulse < 105)
					pulse = 105;
				if (pulse > 195)
					pulse = 195;

				if (lose_B)
					lose_B--; // 丢信号重连保护
				else
					get_new = 1, pulse2 = pulse;
			}
		}

		if (get_new)
		{
			get_new = 0;

			if (mix_en) // 引脚高电平 使能混控
			{
				if (pulse2 > 152 || pulse2 < 148) // 通道2为差向输入，中位死区
				{
					mix_x = pulse1 + pulse2 - 150;
					mix_y = pulse1 - pulse2 + 150;
				}
				else
				{
					mix_x = pulse1; // 通道1为同向输入，
					mix_y = pulse1;
				}
			}
			else // 引脚低电平 两通道独立
			{
				mix_x = pulse1;
				mix_y = pulse2;
			}

			if (mix_x < 105)
				mix_x = 105;
			if (mix_x > 195)
				mix_x = 195;

			if (mix_y < 105)
				mix_y = 105;
			if (mix_y > 195)
				mix_y = 195;

			PWM_duty_A = (mix_x - 105) * 10 / 9; // 更新PWM占空比
			PWM_duty_B = (mix_y - 105) * 10 / 9;
		}
	}
}

void T2_isr() interrupt 12
{

	if (IN1) // 通道1脉宽检测 /非占空比
	{
		IN1_last = 1;
		IN1_H_time++;
	}
	else
	{
		if (IN1_last)
			get_pulse1 = 1; // 下降沿触发
		IN1_last = 0;
	}

	if (IN2) // 通道2脉宽检测
	{
		IN2_last = 1;
		IN2_H_time++;
	}
	else
	{
		if (IN2_last)
			get_pulse2 = 1;
		IN2_last = 0;
	}

	PWM_count++;		  // 软件PWM 1Khz
	if (PWM_count == 100) // 100级分辨率
	{
		PWM_count = 0;

		timer1++;
		if (timer1 > 500) // 0.5S无信号保护
		{
			timer1 = 0;
			lose_A = 30;

			pulse1 = 103, get_new = 1;
		}

		timer2++;
		if (timer2 > 500) // 0.5S无信号保护
		{
			timer2 = 0;
			lose_B = 30;

			if (mix_en)
				pulse2 = 150, get_new = 1;
			else
				pulse2 = 103, get_new = 1;
		}
	}

	if (PWM_duty_A > PWM_count)
		AL_ON;
	else
		AL_OFF;

	if (PWM_duty_B > PWM_count)
		BL_ON;
	else
		BL_OFF;
}