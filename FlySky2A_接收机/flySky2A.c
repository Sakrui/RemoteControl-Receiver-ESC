#include <intrins.h>
#include <stdio.h>
#include <string.h>

#include "STC15.h"

/////////////////////////////////////////////////////
// 数据类型
/////////////////////////////////////////////////////
#define u8 unsigned char
#define u16 unsigned int
#define u32 unsigned long
// typedef unsigned char u8;
// typedef unsigned int u16;
// typedef unsigned long u32;

typedef u16 tick_t;

typedef union {
	u16 raw;
	struct {
		u8 h;  // 高8位
		u8 l;  // 低8位,51里大端模式
	} parse;
} halfword_t;

/////////////////////////////////////////////////////
// 引脚
/////////////////////////////////////////////////////
sbit LED = P1 ^ 7;

// sbit PPM_OUT = P3 ^ 0;

// 不可更改
// sbit A7105_SCK	= P1^5;
// sbit A7105_SDA 	= P1^3;			//MOSI
// sbit A7105_GIO2 = P1^4;			//MISO
// sbit A7105_GIO1 = 	P1^1;

sbit A7105_CS = P1 ^ 2;

sbit CH2 = P3 ^ 7;
sbit CH1 = P3 ^ 6;
// sbit IRQ = P3 ^ 5;
sbit CH3 = P3 ^ 4;
sbit CH4 = P3 ^ 3;
sbit CH5 = P3 ^ 2;
sbit KEY = P3 ^ 1;	// sbit SBUS = P3 ^ 1;
sbit CH6 = P3 ^ 0;

/////////////////////////////////////////////////////
// 宏
/////////////////////////////////////////////////////
// #define FOSC_M 12			//晶振频率(M)
// #define FOSC_M 11.0592		//晶振频率(M)
// #define FOSC_M 30			//晶振频率(M)
// #define FOSC_M 20			//晶振频率(M)
#define FOSC_M 24  // 晶振频率(M)

// #define PWM1_Data 2	 // CH3
// #define PWM2_Data 2	 // CH4

typedef enum {
	PWM1_Data = 2,	// Data_CH3
	PWM2_Data = 2,

	CH1_Data = 0,
	CH2_Data = 0,
	CH3_Data = 0,
	CH4_Data = 4,
	CH5_Data = 4,
	CH6_Data = 5,
} CH_Data;

typedef enum {
	PWM_CH1 = 1,
	PWM_CH2 = 0,

	CH1_EN = 1,
	CH2_EN = 0,
	CH3_EN = 0,
	CH4_EN = 0,
	CH5_EN = 1,
	CH6_EN = 1,

	CH1_SW = 0,	 // 电机
	CH2_SW = 0,
	CH3_SW = 0,	 // 舵机
	CH4_SW = 1,	 // 方向
	CH5_SW = 0,	 // 其他
	CH6_SW = 0,

} CH_Ctrl;

//
#define _BIT(_bit) (1 << _bit)
#define READ_BIT(_byte, _bit) (_byte & (1 << _bit))
#define CLR_BIT(_byte, _bit) (_byte &= ~(1 << _bit))
#define SET_BIT(_byte, _bit) (_byte |= (1 << _bit))
#define gpio_setMode_IO(_port, _pin) \
	do {                             \
		CLR_BIT(P##_port##M0, _pin); \
		CLR_BIT(P##_port##M1, _pin); \
	} while (0)	 // 准双向口
#define gpio_setMode_PP(_port, _pin) \
	do {                             \
		SET_BIT(P##_port##M0, _pin); \
		CLR_BIT(P##_port##M1, _pin); \
	} while (0)	 // 推挽输出
#define gpio_setMode_FL(_port, _pin) \
	do {                             \
		CLR_BIT(P##_port##M0, _pin); \
		SET_BIT(P##_port##M1, _pin); \
	} while (0)	 // 高阻输入
#define gpio_setMode_OD(_port, _pin) \
	do {                             \
		SET_BIT(P##_port##M0, _pin); \
		SET_BIT(P##_port##M1, _pin); \
	} while (0)	 // 开漏输入

/////////////////////////////////////////////////////
// 数据类型
/////////////////////////////////////////////////////
/*****************A7105*********************/

/* Register addresses */
typedef enum {
	A7105_00_MODE = 0x00,
	A7105_01_MODE_CONTROL = 0x01,
	A7105_02_CALC = 0x02,
	A7105_03_FIFOI = 0x03,
	A7105_04_FIFOII = 0x04,
	A7105_05_FIFO_DATA = 0x05,
	A7105_06_ID_DATA = 0x06,
	A7105_07_RC_OSC_I = 0x07,
	A7105_08_RC_OSC_II = 0x08,
	A7105_09_RC_OSC_III = 0x09,
	A7105_0A_CK0_PIN = 0x0A,
	A7105_0B_GPIO1_PIN_I = 0x0B,
	A7105_0C_GPIO2_PIN_II = 0x0C,
	A7105_0D_CLOCK = 0x0D,
	A7105_0E_DATA_RATE = 0x0E,
	A7105_0F_PLL_I = 0x0F,
	A7105_0F_CHANNEL = 0x0F,
	A7105_10_PLL_II = 0x10,
	A7105_11_PLL_III = 0x11,
	A7105_12_PLL_IV = 0x12,
	A7105_13_PLL_V = 0x13,
	A7105_14_TX_I = 0x14,
	A7105_15_TX_II = 0x15,
	A7105_16_DELAY_I = 0x16,
	A7105_17_DELAY_II = 0x17,
	A7105_18_RX = 0x18,
	A7105_19_RX_GAIN_I = 0x19,
	A7105_1A_RX_GAIN_II = 0x1A,
	A7105_1B_RX_GAIN_III = 0x1B,
	A7105_1C_RX_GAIN_IV = 0x1C,
	A7105_1D_RSSI_THOLD = 0x1D,
	A7105_1E_ADC = 0x1E,
	A7105_1F_CODE_I = 0x1F,
	A7105_20_CODE_II = 0x20,
	A7105_21_CODE_III = 0x21,
	A7105_22_IF_CALIB_I = 0x22,
	A7105_23_IF_CALIB_II = 0x23,
	A7105_24_VCO_CURCAL = 0x24,
	A7105_25_VCO_SBCAL_I = 0x25,
	A7105_26_VCO_SBCAL_II = 0x26,
	A7105_27_BATTERY_DET = 0x27,
	A7105_28_TX_TEST = 0x28,
	A7105_29_RX_DEM_TEST_I = 0x29,
	A7105_2A_RX_DEM_TEST_II = 0x2A,
	A7105_2B_CPC = 0x2B,
	A7105_2C_XTAL_TEST = 0x2C,
	A7105_2D_PLL_TEST = 0x2D,
	A7105_2E_VCO_TEST_I = 0x2E,
	A7105_2F_VCO_TEST_II = 0x2F,
	A7105_30_IFAT = 0x30,
	A7105_31_RSCALE = 0x31,
	A7105_32_FILTER_TEST = 0x32,
} A7105_REG_t;

/* Register: A7105_00_MODE */
typedef enum {
	A7105_MODE_6_FECF =
		0x40,  // [0]: FEC pass. [1]: FEC error. (FECF is read only, it is
			   // updated internally while receiving every packet.)
	A7105_MODE_5_CRCF =
		0x20,  // [0]: CRC pass. [1]: CRC error. (CRCF is read only, it is
			   // updated internally while receiving every packet.)
	A7105_MODE_4_CER =
		0x10,  // [0]: RF chip is disabled. [1]: RF chip is enabled.
	A7105_MODE_3_XER = 0x08,	// [0]: Crystal oscillator is disabled. [1]:
								// Crystal oscillator is enabled.
	A7105_MODE_2_PLLER = 0x04,	// [0]: PLL is disabled. [1]: PLL is enabled.
	A7105_MODE_1_TRSR = 0x02,	// [0]: RX state. [1]: TX state. Serviceable if
								// TRER=1 (TRX is enable).
	A7105_MODE_0_TRER = 0x01,	// [0]: TRX is disabled. [1]: TRX is enabled.
} A7105_00_MODE_t;

/*  A7105 states for strobe */
typedef enum {
	A7105_Read = 0x40,
	A7105_SLEEP = 0x80,
	A7105_IDLE = 0x90,
	A7105_STANDBY = 0xA0,
	A7105_PLL = 0xB0,
	A7105_RX = 0xC0,
	A7105_TX = 0xD0,
	A7105_RST_WRPTR = 0xE0,
	A7105_RST_RDPTR = 0xF0
} A7105_state_t;

/*****************flySky2A*********************/
typedef struct {
	u8 type;
	u8 number;
	u8 valueL;
	u8 valueH;
} FS_2A_Sens_t;

typedef struct {
	u8 type;
	u32 TxID;
	u32 RxID;
	FS_2A_Sens_t sens[7];
} FS_2A_TelemetryPaket_t;

typedef struct {
	u8 type;			   // 1
	u32 TxID;			   // 5
	u32 RxID;			   // 9
	u8 state;			   // 10
	u8 reserved1;		   // 11
	u8 RF_ChannelMap[16];  //
	u8 reserved2[10];
} FS_2A_BindPaket_t;

typedef struct {
	u8 type;   // 1
	u32 TxID;  // 5
	u32 RxID;  // 9
	u8 dat[28];
} FS_2A_RcDataPaket_t;

typedef struct {
	u8 type;
	u32 TxID;
	u8 dat[16];
} FS_RcDataPaket_t;

enum {
	SENSOR_INT_V = 0x00,
	SENSOR_TEMP = 0x01,
	SENSOR_MOT_RPM = 0x02,
	SENSOR_EXT_V = 0x03,
	SENSOR_RSSI = 0xFC,
	SENSOR_ERR_RATE = 0xFE
};

typedef enum {
	FLYSKY_2A_PACKET_RC_DATA = 0x58,
	FLYSKY_2A_PACKET_BIND1 = 0xBB,
	FLYSKY_2A_PACKET_BIND2 = 0xBC,
	FLYSKY_2A_PACKET_FS_SETTINGS = 0x56,
	FLYSKY_2A_PACKET_SETTINGS = 0xAA,
	FLYSKY_2A_PACKET_TELEMETRY = 0xAA,
	FLYSKY_PACKET_RC_DATA = 0x55,
	FLYSKY_PACKET_BIND = 0xAA
} FS_2A_PacketType_t;

typedef struct {
	tick_t packet;
	tick_t firstPacket;
	tick_t syncPacket;
	tick_t telemetry;
} timings_t;

/////////////////////////////////////////////////////
// 变量
/////////////////////////////////////////////////////
#define ID_ADDR_RAM 0xF1

#define FS_2A_PAYLOAD_SIZE 37
#define FS_2A_FREQ_CHANNEL_COUNT 16
#define FS_2A_CH_COUNT_MAX 14
#define FS_2A_CH_COUNT 8

#define TX_DELAY (500 * 2)

/*********A7105****************/

#define A7105_ID 0x5475C52A
code u8 FS_2A_Regs[] = {
	0xff, 0x62, 0x00, 0x25, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x01,
	0x19, 0x05, 0x00, 0x50,	 // GIO1/GIO2 0x01/0x19
	0x9e, 0x4b, 0x00, 0x02, 0x16, 0x2b, 0x12, 0x4f, 0x62, 0x80, 0xff, 0xff,
	0x2a, 0x32, 0xc3, 0x1f, 0x1e, 0xff, 0x00, 0xff, 0x00, 0x00, 0x3b, 0x00,
	0x17, 0x47, 0x80, 0x03, 0x01, 0x45, 0x18, 0x00, 0x01, 0x0f};

// code timings_t flySky2ATimings = {3850, 4850, 5775, 57000};

// 对频参数
data u32 TxID;
data u32 RxID;
code u8 RF_BindChannels[] = {0x0D, 0x8C};
data u8 RF_ChannelMap[FS_2A_FREQ_CHANNEL_COUNT];
data u8 packet[FS_2A_PAYLOAD_SIZE];
// 通道数据,1000-2000
//[173->998],[1812->2012],[993->1500]
halfword_t rcData[FS_2A_CH_COUNT] = {1500, 1500, 1000, 1500,
									 1000, 1000, 1000, 1000};

bit sbus_busy = 0;
data u8 sbus_cnt = 0;
u8 sbus_buffer[22];	 // 22个通道数据
halfword_t sbusData[FS_2A_CH_COUNT];
data tick_t timeLastSBUSPacket;

data u8 cnt33ms = 0;	  // 32.768ms
data u8 cnt33ms_led = 0;  // 32.768ms

data u8 PWM_cnt;
data u16 temp;

bit restart;
data u8 timeBindRequest = 0;

data tick_t timeout = 0;		 // 下个包的超时时间
data tick_t timeLastPacket = 0;	 // 上一次收到包的时间
data u8 countTimeout = 0;		 // 接收超时次数
data u8 countPacket = 0;		 // 接收包计数

data u8 modeReg;
bit waitTx = 0;				// 等待发送
data tick_t timeTxRequest;	// 请求发送的时间

bit sendTelemetry = 0;	// 发送回传包请求

data u8 errorRate = 0;	// 误码率
// data u16 rssi_dBm = 0;				//

data tick_t txrx_finished_time;
// bit txrx_finished = 0;

data u8 adc_voltage = 0;

data u8 cntLastCal = 0;

/////////////////////////////////////////////////////
// common
/////////////////////////////////////////////////////
void Delay500ms()  //@24.000MHz
{
	u8 i, j, k;

	_nop_();
	_nop_();
	i = 46;
	j = 153;
	k = 245;
	do {
		do {
			while (--k);
		} while (--j);
	} while (--i);
}

void Delay100ms()  //@24.000MHz
{
	u8 i, j, k;

	_nop_();
	_nop_();
	i = 10;
	j = 31;
	k = 147;
	do {
		do {
			while (--k);
		} while (--j);
	} while (--i);
}

tick_t micros() {
	register u8 th;
	register u8 tl;
	do {
		th = CH;
		tl = CL;
	} while (th != CH);
	return (((tick_t)th << 8) + tl);
}

#define LED_flash() \
	LED = 0;        \
	Delay100ms();   \
	LED = 1;        \
	Delay100ms();   \
                    \
	LED = 0;        \
	Delay100ms();   \
	LED = 1;        \
                    \
	Delay500ms();   \
	Delay500ms();

/*********************EEPROM**************************/
// 每个扇区512字节
// STC15W408AS:		10个扇区,0000H-13FFH
// IAP15W408AS:		16个扇区,0000H-1FFFH
// IAP15W4K61S4:	122个扇区,0000H-F3FFH

#if FOSC_M < 2
#define IAP_EN 0x87	 // SYSCLK>=1 MHz
#elif FOSC_M < 3
#define IAP_EN 0x86	 // SYSCLK>=2 MHz
#elif FOSC_M < 6
#define IAP_EN 0x85	 // SYSCLK>=3 MHz
#elif FOSC_M < 12
#define IAP_EN 0x84	 // SYSCLK>=6 MHz
#elif FOSC_M < 20
#define IAP_EN 0x83	 // SYSCLK>=12 MHz
#elif FOSC_M < 24
#define IAP_EN 0x82	 // SYSCLK>=20 MHz
#elif FOSC_M < 30
#define IAP_EN 0x81	 // SYSCLK>=24 MHz
#else
#define IAP_EN 0x80	 // SYSCLK>=30 MHz
#endif

#define CMD_Idle 0	   // 空闲模式
#define CMD_Read 1	   // 字节读取
#define CMD_Program 2  // 字节编程
#define CMD_Erase 3	   // 扇区擦除

#define EEPROM_SectorSize 512			// 扇区大小,删除时会删除整个扇区
#define Address0 0 * EEPROM_SectorSize	// 用于EEPROM的起始地址

void IAP_Idle() {
	IAP_CONTR = CMD_Idle;  // 关闭IAP功能
	IAP_CMD = 0;
	IAP_TRIG = 0;
	IAP_ADDRH = 0x80;
	IAP_ADDRL = 0;
}
void EEPROM_clear(u16 address) {
	IAP_CONTR = IAP_EN;		   // 使能IAP
	IAP_CMD = CMD_Erase;	   // 设置IAP命令
	IAP_ADDRL = address;	   // 设置IAP低地址
	IAP_ADDRH = address >> 8;  // 设置IAP高地址
	IAP_TRIG = 0x5a;		   // 写触发命令(0x5a)
	IAP_TRIG = 0xa5;		   // 写触发命令(0xa5)
	_nop_();				   // 等待ISP/IAP/EEPROM操作完成
	IAP_Idle();
}

void EEPROM_write_byte(u16 address, u8 byte) {
	IAP_CONTR = IAP_EN;
	IAP_CMD = CMD_Program;
	IAP_ADDRL = address;
	IAP_ADDRH = address >> 8;
	IAP_DATA = byte;
	IAP_TRIG = 0x5a;
	IAP_TRIG = 0xa5;
	_nop_();
	IAP_Idle();
}

u8 EEPROM_read_byte(u16 address) {
	IAP_CONTR = IAP_EN;
	IAP_CMD = CMD_Read;
	IAP_ADDRL = address;
	IAP_ADDRH = address >> 8;
	IAP_TRIG = 0x5a;
	IAP_TRIG = 0xa5;
	_nop_();
	IAP_Idle();
	return IAP_DATA;
}

void EEPROM_write(u16 address, const u8* buffer, u16 lengh) {
	while (lengh--) EEPROM_write_byte(address++, *buffer++);
}

void EEPROM_read(u16 address, u8* buffer, u16 lengh) {
	while (lengh--) *buffer++ = EEPROM_read_byte(address++);
}

// addr为扇区首地址
// void EEPROM_eraseSector(u16 addr, u16 len)
// {
// 	u8 num = (len + EEPROM_SectorSize - 1) / EEPROM_SectorSize;
// 	while (num--)
// 	{
// 		EEPROM_clear(addr);
// 		addr += EEPROM_SectorSize;
// 	}
// }

/*********************SPI**************************/
// 定义寄存器位
// SPCTL
#define SSIG 0x80  // SPCTL.7
#define SPEN 0x40  // SPCTL.6
#define DORD 0x20  // [1]:LSB低位先行, [0]:MSB高位先行
#define MSTR 0x10  // SPCTL.4
#define CPOL 0x08  // [1,0]:SCLK空闲时电平
#define CPHA \
	0x04  // [1]:前沿驱动,后沿采样, [0]:后沿(SS低)驱动,前沿采样
		  // 时钟相位
//  SPSTAT
#define SPIF 0x80  // SPSTAT.7
#define WCOL 0x40  // SPSTAT.6

// SPI总线速率@15W/15F
#define SPI_SPEED_4 0	// CPU_CLK/4
#define SPI_SPEED_8 1	// CPU_CLK/8
#define SPI_SPEED_16 2	// CPU_CLK/16
#define SPI_SPEED_32 3	// CPU_CLK/32

#define SPI_WFin (SPSTAT & SPIF)  // 发送完成
#define SPI_DATA (SPDAT)		  // SPI数据

void SPI_Init() {
	SPSTAT = SPIF | WCOL;  // 标志位清零
	// SPI使能，主机，数据方向，空闲电平，时序，速度
	SPCTL = SSIG | SPEN | MSTR | SPI_SPEED_4;  // 忽略ss脚

	// SPCIL &= ~(DORD | CPOL | CPHA);
}
#define SPI_RW(_byte)         \
	{                         \
		SPI_DATA = _byte;     \
		while (!SPI_WFin);    \
		SPSTAT = SPIF | WCOL; \
	}

/********************UART*****************/
#define T2_HL 0x10000 - FOSC_M / 4 * 10
// UART1初始化
// timer2作为波特率发生器
void UartInit_SBUS() {
	SCON = 0xC8;	   // 9位可变波特率/禁止RxD,校验位(9位)初始为1
					   // bps=溢出率/4
	AUXR = 0x15;	   // 设置波特率发生器（T2 1T）
	T2L = T2_HL;	   // 100kbps
	T2H = T2_HL >> 8;  // 溢出率=sysCLK/60

	ES = 1;	 // 允许串口中断
	EA = 1;	 // 打开总中断
}

#define SBUS_PUTC(_c) \
	do {              \
		ACC = (_c);   \
		if (P)        \
			TB8 = 1;  \
		else          \
			TB8 = 0;  \
		SBUF = ACC;   \
	} while (0)
// 获取校验位
// 偶校验

/********************TIMER0*****************/
/**********************
16BIT 	最大值 	65536/F(us)
F(M)	1T(ms)	12T(ms)
8		8.192	98.304
12		5.461 	65.536
24		2.731 	32.768
35		1.872 	22.469
***********************/
#define u16_TIMER_12T_us(_) (u16)(0x10000 - (_) * (FOSC_M / 12))
#define u16_TIMER_1T_us(_) (u16)(0x10000 - _ * FOSC_M)

#define AUXR_T0x12 0x80
#define AUXR_T1x12 0x40

// 定时器0
void Timer0_Init() {
	AUXR &= ~AUXR_T0x12;  // 12T
	// AUXR |= AUXR_T0x12;	 // 1T
	TMOD &= ~(0x0F);  // 16位自动重载
	// TL0 = u16_TIMER_12T_us(400);
	// TH0 = u16_TIMER_12T_us(400) >> 8; // 4ms ??0.4ms

	PT0 = 1;  // T0中断高优先
	ET0 = 1;  // 允许T0中断
	EA = 1;	  // 打开总中断
	TR0 = 1;  // 开启T0定时器
}

/********************PCA*****************/
#define CF_EN 0x01
#define CF_DIS 0x00

void PCA_Init() {
	CCON = 0;  // 初始化PCA控制寄存器
			   // 停止PCA计数器器
			   // 清除溢出中断标志
			   // 清除模块中断标志
	CL = 0;	   // 复位PCA计数器寄存器
	CH = 0;
	P_SW1 = 0x10;  // PCA(PWM)切换到P3(.5/6/7)/Serial_1切换到P3(.0_Rx/1_Tx)
	CMOD = CF_EN;  // PCA时钟 12T/使能PCA溢出中断
				   // 16位计数器
	CR = 1;		   // 开启PCA计数器

	CCAPM0 = 0x10;				 // 下降沿捕获模式/禁止捕获中断(PCA模块0)
								 // (可测得从低电平开始的整个周期)
	PCA_PWM2 = 0x03;			 // (PWM寄存器)
	PCA_PWM1 = 0x03;			 // 8位PWM/始终低电平
	if (PWM_CH2) CCAPM2 = 0x42;	 // PWM模式(PCA模块1,2)使能
	if (PWM_CH1) CCAPM1 = 0x42;
}
/********************ADC*****************/
#define ADC_POWER 0x80	  // ADC电源控制位
#define ADC_FLAG 0x10	  // ADC完成标志
#define ADC_START 0x08	  // ADC起始控制位
#define ADC_SPEEDLL 0x00  // 540个时钟
#define ADC_SPEEDL 0x20	  // 360个时钟
#define ADC_SPEEDH 0x40	  // 180个时钟
#define ADC_SPEEDHH 0x60  // 90个时钟

#define ADC_BEGIN(_ch) ADC_CONTR = ADC_POWER | ADC_SPEEDLL | _ch | ADC_START;

void ADC_Init() {
	P1ASF = 0x02;						  // 设置P1.1口为A/D口
	ADC_RES = 0;						  // 清除结果寄存器
	ADC_CONTR = ADC_POWER | ADC_SPEEDLL;  // 开启ADC|设置速度
	ADC_BEGIN(1);						  //?
}

////////////////////////////////////////////////

void RFconfig_Load() {
	if (EEPROM_read_byte(Address0) == 0x55 &&
		EEPROM_read_byte(Address0 + 1) == 0xAA) {
		// u8 offset = 2;
		EEPROM_read(Address0 + 2, (u8*)&TxID, sizeof(TxID));
		// offset += sizeof(TxID);
		EEPROM_read(Address0 + sizeof(TxID) + 2, RF_ChannelMap,
					FS_2A_FREQ_CHANNEL_COUNT);
		// offset += FS_2A_FREQ_CHANNEL_COUNT;
	} else
		restart = 1;
}

void RFconfig_Save() {
	// u8 offset = 2;
	EEPROM_clear(Address0);
	EEPROM_write_byte(Address0, 0x55);
	EEPROM_write_byte(Address0 + 1, 0xAA);
	EEPROM_write(Address0 + 2, (u8*)&TxID, sizeof(TxID));
	// offset += sizeof(TxID);
	EEPROM_write(Address0 + sizeof(TxID) + 2, RF_ChannelMap,
				 FS_2A_FREQ_CHANNEL_COUNT);
	// offset += FS_2A_FREQ_CHANNEL_COUNT;
}
/////////////////////////////////////////////////////
// A7105
/////////////////////////////////////////////////////

#define A7105ReadReg_D(_reg, _ret) \
	A7105_CS = 0;                  \
	SPI_RW((_reg) | A7105_Read);   \
	SPI_RW(0xFF);                  \
	A7105_CS = 1;                  \
	_ret = SPI_DATA;

#define A7105WriteReg_D(_reg, _dat) \
	A7105_CS = 0;                   \
	SPI_RW((_reg));                 \
	SPI_RW(_dat);                   \
	A7105_CS = 1;

u8 A7105ReadReg(u8 reg) {
	A7105_CS = 0;
	SPI_RW(reg | A7105_Read);
	SPI_RW(0xFF);
	A7105_CS = 1;
	return SPI_DATA;
}
void A7105WriteReg(u8 reg, u8 dat) {
	A7105_CS = 0;
	SPI_RW(reg);
	SPI_RW(dat);
	A7105_CS = 1;
}

#define A7105Strobe(_s) \
	A7105_CS = 0;       \
	SPI_RW(_s);         \
	A7105_CS = 1;

#define A7105WriteID(id)      \
	A7105_CS = 0;             \
	SPI_RW(A7105_06_ID_DATA); \
	SPI_RW(id >> 24);         \
	SPI_RW(id >> 16);         \
	SPI_RW(id >> 8);          \
	SPI_RW(id);               \
	A7105_CS = 1;

bit A7105ReadID() {
	u32 id;
	A7105_CS = 0;
	SPI_RW(A7105_06_ID_DATA | A7105_Read);
	SPI_RW(0xFF);
	id = SPI_DATA;
	SPI_RW(0xFF);
	id = (id << 8) | SPI_DATA;
	SPI_RW(0xFF);
	id = (id << 8) | SPI_DATA;
	SPI_RW(0xFF);
	id = (id << 8) | SPI_DATA;
	A7105_CS = 1;
	return (id == A7105_ID) ? 1 : 0;
}

void A7105WriteFIFO(u8* DATA_IN, u8 lengh) {
	A7105Strobe(A7105_RST_WRPTR);  // reset write pointer
	A7105_CS = 0;
	SPI_RW(A7105_05_FIFO_DATA);
	while (lengh--) SPI_RW(*DATA_IN++);
	A7105_CS = 1;
}
void A7105ReadFIFO(u8* DATA_OUT, u8 lengh) {
	A7105Strobe(A7105_RST_RDPTR);  // reset read pointer
	A7105_CS = 0;
	SPI_RW(A7105_05_FIFO_DATA | A7105_Read);
	while (lengh--) {
		SPI_RW(0xFF);
		*DATA_OUT++ = SPI_DATA;
	}
	A7105_CS = 1;
}

#define A7105SoftReset() A7105WriteReg(A7105_00_MODE, 0);

void A7105Config() {
	u8 i;
	for (i = 0; i < sizeof(FS_2A_Regs); i++) {
		if (FS_2A_Regs[i] != 0xFF) A7105WriteReg(i, FS_2A_Regs[i]);
	}
	A7105Strobe(A7105_STANDBY);

	A7105WriteReg(A7105_02_CALC, 0x01);		  // IF FilterBank校准
	while (A7105ReadReg(A7105_02_CALC) != 0)  //&&t--
		;
	// A7105ReadReg(A7105_22_IF_CALIB_I);//&10

	A7105WriteReg(A7105_24_VCO_CURCAL, 0x13);
	A7105WriteReg(A7105_25_VCO_SBCAL_I, 0x09);
	A7105Strobe(A7105_STANDBY);
}

void A7105_Init() {
	A7105_CS = 1;
	A7105SoftReset();
	A7105WriteID(A7105_ID);
	A7105Config();
	while (~A7105ReadID())	// 无线模块异常,双闪
	{
		LED_flash();
		A7105SoftReset();
		A7105WriteID(A7105_ID);
	};
}
/////////////////////////////////////////////////////
// flySky2A
/////////////////////////////////////////////////////
u8 stepChannel(u8 step) {
	static data u8 channel_CNT;
	channel_CNT = (channel_CNT + step) & 0x0F;
	return RF_ChannelMap[channel_CNT];
}

#define resetTimeout(_ts)       \
	do {                        \
		timeLastPacket = (_ts); \
		timeout = 4850 * 2;     \
		countTimeout = 0;       \
		countPacket++;          \
	} while (0)
// void resetTimeout(tick_t timeStamp)
//{
//     timeLastPacket = timeStamp;
//		timeout = 4850*2;
//     countTimeout = 0;
//     countPacket++;
// }

// txId和rxId校验
// bit isValidPacket(const u8 *packet)
//{
//     //const FS_2A_RcDataPaket_t *rcPacket = (const FS_2A_RcDataPaket_t*)
//     packet;
//     //return (rcPacket->RxID == RxID && rcPacket->TxID == TxID);
//		return 1;
// }

void buildAndWriteTelemetry(u8* packet) {
	if (packet) {
		static data u8 bytesToWrite =
			FS_2A_PAYLOAD_SIZE;	 // first time write full packet to buffer a7105
		FS_2A_TelemetryPaket_t* telemertyPacket =
			(FS_2A_TelemetryPaket_t*)packet;
		// FIXME:BAT_ADC
		halfword_t voltage;
		voltage.raw = (u32)adc_voltage * 330 * 3 / 256 * 1;
		telemertyPacket->type = FLYSKY_2A_PACKET_TELEMETRY;
		telemertyPacket->sens[0].type = SENSOR_INT_V;
		telemertyPacket->sens[0].number = 0;
		telemertyPacket->sens[0].valueL = voltage.parse.l;
		telemertyPacket->sens[0].valueH = voltage.parse.h;

		// rssi_dBm = 0;
		telemertyPacket->sens[1].type = SENSOR_RSSI;
		telemertyPacket->sens[1].number = 0;
		telemertyPacket->sens[1].valueL = 0;  // rssi_dBm & 0xFF;
		telemertyPacket->sens[1].valueH = 0;  //(rssi_dBm >> 8) & 0xFF;

		telemertyPacket->sens[2].type = SENSOR_ERR_RATE;
		telemertyPacket->sens[2].number = 0;
		telemertyPacket->sens[2].valueL = errorRate & 0xFF;
		telemertyPacket->sens[2].valueH = (errorRate >> 8) & 0xFF;

		memset(&telemertyPacket->sens[3], 0xFF, 4 * sizeof(FS_2A_Sens_t));

		A7105WriteFIFO(packet, bytesToWrite);

		bytesToWrite =
			9 +
			3 * sizeof(FS_2A_Sens_t);  // next time write only bytes that could
									   // change, the others are already set as
									   // 0xFF in buffer a7105
	}
}

void FS_2A_Connect() {
	RF_ChannelMap[0] = 0;
	A7105WriteReg(A7105_0F_CHANNEL, RF_BindChannels[0]);
	A7105Strobe(A7105_RX);
	while (RF_ChannelMap[0] == 0) {
		// LED_flash(100);
		LED = 0;
		Delay100ms();
		LED = 1;
		Delay100ms();
		if (CCF0) {
			CCF0 = 0;
			A7105ReadFIFO(packet, FS_2A_PAYLOAD_SIZE - 10);
			switch (packet[0]) {
				case FLYSKY_2A_PACKET_BIND1:
				case FLYSKY_2A_PACKET_BIND2:
					// data flySky2ABindPkt_t data *bindPacket;
					// bindPacket = (flySky2ABindPkt_t *)packet;
					// if (packet[11] != 0xFF)
					memcpy(RF_ChannelMap, &packet[11],
						   FS_2A_FREQ_CHANNEL_COUNT);  // get TX channels
					TxID = *(u32*)&packet[1];
					*(u32*)&packet[5] = RxID;
					memset(&packet[11], 0xFF,
						   FS_2A_FREQ_CHANNEL_COUNT +
							   10);	 // erase channelMap and 10 bytes after it
					A7105WriteFIFO(packet, FS_2A_PAYLOAD_SIZE);
					break;
				default:
					A7105Strobe(A7105_RX);
					break;
			}  // 接收数据错误情况处理:wait
		}
	}
	RFconfig_Save();
	A7105Strobe(A7105_TX);
	while (~CCF0)  // 发后不管(待)
		;
	CCF0 = 0;
	// A7105WriteReg_D(A7105_0F_CHANNEL, stepChannel(1));
	// A7105Strobe(A7105_RX);
}

void FS_2A_Init() {
	KEY = 1;  // 对频按键
	CH6 = 0;
	RxID = *((u32*)ID_ADDR_RAM);  // 使用STC的ID号前4个字节作为rxID
	RFconfig_Load();
	if (restart | ~KEY) FS_2A_Connect();
	A7105WriteReg(A7105_0F_CHANNEL, stepChannel((restart) ? 1 : 0));
	A7105Strobe(A7105_RX);	// start listening

	resetTimeout(0);
}

////////////////////////////////////////////////
void PIN_Init() {
	CH1 = 0, CH2 = 0, CH3 = 0;
	CH4 = 0, CH5 = 0, CH6 = 0;
	P3M0 = 0xDD;
	P1M1 = 0x02;
}

#define initial()    \
	UartInit_SBUS(); \
	ADC_Init();      \
	PCA_Init();      \
	Timer0_Init();   \
	SPI_Init();      \
	A7105_Init();    \
	FS_2A_Init();    \
	PIN_Init();

////////////////////////////////////////////////

void main() {
	Delay500ms();
	initial();

	timeLastSBUSPacket = micros();

	while (1) {
		static data tick_t tick_now;
		bit signalReceived = 0;	 // 收到通道数据

		// 非CCP方案修改(待)
		if (CCF0)  // 下降沿捕获标志
		{
			CCF0 = 0;
			txrx_finished_time = (CCAP0H << 8) + CCAP0L;  // 捕获时间

			A7105ReadReg_D(A7105_00_MODE, modeReg);
			switch (modeReg & (A7105_MODE_5_CRCF | A7105_MODE_1_TRSR |
							   A7105_MODE_0_TRER)) {
				case A7105_MODE_1_TRSR:
					A7105WriteReg_D(A7105_0F_CHANNEL, stepChannel(1));
					break;
				case 0x00:
					A7105ReadFIFO(packet, (9 + 2 * FS_2A_CH_COUNT));
					switch (packet[0]) {
						case FLYSKY_2A_PACKET_RC_DATA:
							// if (isValidPacket(packet)) 		//包校验
							{
								resetTimeout(txrx_finished_time);
								rcData[0].raw = (packet[10] << 8) | packet[9];
								rcData[1].raw = (packet[12] << 8) | packet[11];
								rcData[2].raw = (packet[14] << 8) | packet[13];
								rcData[3].raw = (packet[16] << 8) | packet[15];
								rcData[4].raw = (packet[18] << 8) | packet[17];
								rcData[5].raw = (packet[20] << 8) | packet[19];
								rcData[6].raw = (packet[22] << 8) | packet[21];
								rcData[7].raw = (packet[24] << 8) | packet[23];

								if (sendTelemetry) {
									buildAndWriteTelemetry(packet);
									timeTxRequest = txrx_finished_time;
									waitTx = 1;
									sendTelemetry = 0;
								}
								signalReceived = 1;

								if (!waitTx) {
									A7105WriteReg_D(A7105_0F_CHANNEL,
													stepChannel(1));
								}
							}
							break;
						case FLYSKY_2A_PACKET_SETTINGS:		// receiver settings
						case FLYSKY_2A_PACKET_FS_SETTINGS:	// failsafe settings
						default:
							break;
					}
					break;
				default:
					break;
			}

			if (!waitTx) {
				A7105Strobe(A7105_RX);
			}
		}

		if (waitTx &&
			(micros() - timeTxRequest) > TX_DELAY)	// 请求之后500us发一个包
		{
			A7105Strobe(A7105_TX);
			waitTx = 0;
		}

		tick_now = micros();

		// 接收包超时处理
		if ((tick_now - timeLastPacket) > timeout) {
			u16 stepOver = (tick_now - timeLastPacket) /
						   (3850 * 2);	// flySky2ATimings.packet;
			timeLastPacket =
				(stepOver > 1) ? (tick_now) : (timeLastPacket + timeout);

			A7105Strobe(A7105_STANDBY);
			A7105WriteReg(A7105_0F_CHANNEL,
						  stepChannel(stepOver % FS_2A_FREQ_CHANNEL_COUNT));
			A7105Strobe(A7105_RX);

			if (countTimeout > 31) {  // 连续丢了32个包
				timeout = 5775 * 2;	  // flySky2ATimings.syncPacket;
			} else {
				timeout = 3850 * 2;	 // flySky2ATimings.packet;
				countTimeout++;
			}
		}

		// 101包的时间,统计误码率,并启动发送回传包
		if ((cnt33ms - cntLastCal) >= 12)  // 3.85*101=388.85/32.768=11.867
		{
			cntLastCal = cnt33ms;

			// 误码率统计
			errorRate = (countPacket >= 100) ? (0) : (100 - countPacket);
			countPacket = 0;

			// 获取一次电压
			adc_voltage = ADC_RES;
			ADC_BEGIN(1);
			// 发送回传包
			sendTelemetry = 1;
		}

		//
		if (errorRate > 80)	 // 错误率达80%
		{
			if (cnt33ms_led >= 400 / 33)  // 250ms慢闪，信号丢失
			{
				cnt33ms_led = 0;
				LED = !LED;
			}
		} else	// 通信正常，常亮
		{
			LED = 0;
		}

		// 14ms发一次sbus数据
		if ((tick_now - timeLastSBUSPacket) > 14000 * 2) {
			timeLastSBUSPacket = tick_now;

			if (signalReceived) {
				sbusData[0].raw = (rcData[0].raw * 16) / 10 - 1408;
				sbusData[1].raw = (rcData[1].raw * 16) / 10 - 1408;
				sbusData[2].raw = (rcData[2].raw * 16) / 10 - 1408;
				sbusData[3].raw = (rcData[3].raw * 16) / 10 - 1408;
				sbusData[4].raw = (rcData[4].raw * 16) / 10 - 1408;
				sbusData[5].raw = (rcData[5].raw * 16) / 10 - 1408;
				sbusData[6].raw = (rcData[6].raw * 16) / 10 - 1408;
				sbusData[7].raw = (rcData[7].raw * 16) / 10 - 1408;

				sbus_buffer[0] = sbusData[0].parse.l;
				sbus_buffer[1] = sbusData[0].parse.h | (sbusData[1].parse.l)
														   << 3;
				sbus_buffer[2] =
					((sbusData[1].raw) >> 5) | (sbusData[2].parse.l << 6);
				sbus_buffer[3] = ((sbusData[2].raw) >> 2);
				sbus_buffer[4] =
					((sbusData[2].raw) >> 10) | (sbusData[3].parse.l << 1);
				sbus_buffer[5] =
					((sbusData[3].raw) >> 7) | (sbusData[4].parse.l << 4);
				sbus_buffer[6] =
					((sbusData[4].raw) >> 4) | (sbusData[5].parse.l << 7);
				sbus_buffer[7] = ((sbusData[5].raw) >> 1);
				sbus_buffer[8] =
					((sbusData[5].raw) >> 9) | (sbusData[6].parse.l << 2);
				sbus_buffer[9] =
					((sbusData[6].raw) >> 6) | (sbusData[7].parse.l << 5);
				sbus_buffer[10] = ((sbusData[7].raw) >> 3);
			}

			// 启动SBUS第一个字节
			SBUS_PUTC(0x0F);
			sbus_cnt = 0;
			sbus_busy = 1;
		}
	}
}
/////////////////////////////////////////////////////////////////////////////////
// 中断
/////////////////////////////////////////////////////////////////////////////////
void uart_isr() interrupt 4 {
	if (TI)	 // 发送完成
	{
		TI = 0;
		if (sbus_cnt < 22) {
			SBUS_PUTC(sbus_buffer[sbus_cnt]);
			sbus_cnt++;
		} else if (sbus_cnt == 22)	//
		{
			SBUS_PUTC(0x00);
			sbus_cnt++;
		} else if (sbus_cnt == 23)	// endbyte
		{
			SBUS_PUTC(0x00);
			sbus_cnt++;
		} else {
			sbus_busy = 0;
		}
	}

	if (RI) {
		RI = 0;
	}
}
/* PPM
//@24M,12T
#define GET_CHANNEL_HT(_us) (0x10000 - (((_us) << 1) - 800))
#define GET_CHANNEL_LT(_us) (0x10000 - ((_us) << 1))
void tim0_isr() interrupt 1
{
	data halfword_t ppm_ht;
	static bit next_level = 0;
	static data u8 ppm_cnt = 0;
	PPM_OUT = next_level;

	if (next_level) // 当前输出1
	{
		TL0 = GET_CHANNEL_LT(400);
		TH0 = GET_CHANNEL_LT(400) >> 8;
		next_level = 0;
	}
	else // 当前输出0
	{
		if (ppm_cnt < 8)
		{
			ppm_ht.raw = GET_CHANNEL_HT(rcData[ppm_cnt].raw);
			ppm_cnt++;
		}
		else
		{
			ppm_ht.raw = GET_CHANNEL_LT(3000); // 3ms同步电平
			ppm_cnt = 0;
		}
		TL0 = ppm_ht.parse.l, TH0 = ppm_ht.parse.h;
		next_level = 1;
	}
}
*/

void ET0_ISR() interrupt 1	// 定时器0用作信号输出
{
	if (PWM_CH2)  // PWM输出 256*1/2us ~7.8KHz
	{
		PCA_PWM2 = (rcData[PWM1_Data].raw < 1010) ? 0x03 : 0x00;  // 死区10(1%)
		CCAP2H =
			(rcData[PWM1_Data].raw > 1990)
				? 0x00
				: ~((rcData[PWM1_Data].raw - 1000) * 32 / 125);	 // 1%~99%(100%)
																 // CCAP2L
	}
	if (PWM_CH1) {
		PCA_PWM1 = (rcData[PWM2_Data].raw < 1010) ? 0x03 : 0x00;
		CCAP1H = (rcData[PWM2_Data].raw > 1990)
					 ? 0x00
					 : ~((rcData[PWM2_Data].raw - 1000) * 32 / 125);
	}

	PWM_cnt++;
	switch (PWM_cnt) {
		case 1:
			if (PWM_CH1)
				;
			else if (CH1_SW)  // 输出电平信号
				CH1 = (rcData[CH1_Data].raw < 1500) ? 0 : 1;
			else  // 输出舵量
				CH1 = 1;
			// u16_TIMER_12T_us(2500-rcData[CH1_Data].raw)
			temp = 0x20000 - 2500 * 2 - temp;  // 2500us*8/周期
			TL0 = temp, TH0 = temp >> 8;	   // 1000~2000/脉宽
			break;

		case 2:
			if (!CH1_SW && !PWM_CH1)  //!&&
				CH1 = 0;

			temp = u16_TIMER_12T_us(rcData[CH2_Data].raw);	// 1000~2000/值
			TL0 = temp, TH0 = temp >> 8;
			break;

		case 3:
			if (PWM_CH2 || !CH2_EN)
				;
			else if (CH2_SW)
				CH2 = (rcData[CH2_Data].raw < 1500) ? 0 : 1;
			else
				CH2 = 1;

			temp = 0x20000 - 2500 * 2 - temp;
			TL0 = temp, TH0 = temp >> 8;
			break;

		case 4:
			if (!CH2_SW && !PWM_CH2 && CH2_EN) CH2 = 0;

			temp = u16_TIMER_12T_us(rcData[CH3_Data].raw * 2 - 1501);
			TL0 = temp, TH0 = temp >> 8;
			break;

		case 5:
			if (CH3_SW)
				CH3 = (rcData[CH3_Data].raw < 1500) ? 0 : 1;
			else
				CH3 = 1;

			temp = 0x20000 - 2500 * 2 - temp;
			TL0 = temp, TH0 = temp >> 8;
			break;

		case 6:
			if (!CH3_SW) CH3 = 0;

			temp = u16_TIMER_12T_us(rcData[CH4_Data].raw);
			TL0 = temp, TH0 = temp >> 8;
			break;

		case 7:
			if (CH4_SW)
				CH4 = (rcData[CH4_Data].raw < 1500) ? 0 : 1;
			else
				CH4 = 1;

			temp = 0x20000 - 2500 * 2 - temp;
			TL0 = temp, TH0 = temp >> 8;
			break;

		case 8:
			if (!CH4_SW) CH4 = 0;

			temp = u16_TIMER_12T_us(rcData[CH5_Data].raw);
			TL0 = temp, TH0 = temp >> 8;
			break;

		case 9:
			if (CH5_SW)
				CH5 = (rcData[CH5_Data].raw < 1500) ? 0 : 1;
			else
				CH5 = 1;

			temp = 0x20000 - 2500 * 2 - temp;
			TL0 = temp, TH0 = temp >> 8;
			break;

		case 10:
			if (!CH5_SW) CH5 = 0;

			temp = u16_TIMER_12T_us(rcData[CH6_Data].raw);
			TL0 = temp, TH0 = temp >> 8;
			break;

		case 11:
			if (CH6_SW)
				CH6 = (rcData[CH6_Data].raw < 1500) ? 0 : 1;
			else
				CH6 = 1;

			temp = 0x20000 - 2500 * 2 * 3 - temp;
			TL0 = temp, TH0 = temp >> 8;
			break;

		case 12:
			if (!CH6_SW) CH6 = 0;

			temp = u16_TIMER_12T_us(rcData[CH1_Data].raw);
			TL0 = temp, TH0 = temp >> 8;
			PWM_cnt = 0;
			break;

			// case 13:
			// 	if (CH7_SW)
			// 		CH7 = (rcData[6] < 500) ? 0 : 1;
			// 	else
			// 		CH7 = 1;

			// 	temp = u16_TIMER_12T_us(rcData[0].raw);
			// 	TL0 = temp, TH0 = temp >> 8;
			// 	break;

			// case 14:
			// 	if (!CH7_SW)
			// 		CH7 = 0;

			// 	temp = 64725 - rcData[7] * 27 / 20;
			// 	TL0 = temp, TH0 = temp >> 8;
			// 	break;

			// case 15:
			// 	if (CH8_SW)
			// 		CH8 = (rcData[7] < 500) ? 0 : 1;
			// 	else
			// 		CH8 = 1;

			// 	temp = u16_TIMER_12T_us(2500 - rcData[].raw);
			// 	TL0 = temp, TH0 = temp >> 8;
			// 	break;

			// case 16:
			// 	if (!CH8_SW)
			// 		CH8 = 0;

			// 	temp = 64725 - rcData[0] * 27 / 20;
			// 	TL0 = temp, TH0 = temp >> 8;
			// 	PWM_cnt = 0;
			// 	break;
	}
}

void PCA_isr() interrupt 7 {
	CF = 0;	 // 清除中断标志
	cnt33ms++;
	cnt33ms_led++;
}
