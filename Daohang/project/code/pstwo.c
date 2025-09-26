#include "pstwo.h"

#define DELAY_TIME system_delay_us(5); // 延时5微秒，PS2通信时序要求

// 全局变量定义
uint16 PS2_Handkey;															// 按键值读取，临时存储
uint8 Comd[2] = {0x01, 0x42};												// 开始命令，请求数据
uint8 PS2_Data[9] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; // 数据存储数组
uint8 PS2_LX, PS2_LY, PS2_RX, PS2_RY, PS2_KEY; // PS2手柄数据

uint16 PS2_MASK[] = {
	PSB_SELECT,
	PSB_L3,
	PSB_R3,
	PSB_START,
	PSB_PAD_UP,
	PSB_PAD_RIGHT,
	PSB_PAD_DOWN,
	PSB_PAD_LEFT,
	PSB_L2,
	PSB_R2,
	PSB_L1,
	PSB_R1,
	PSB_GREEN,
	PSB_RED,
	PSB_BLUE,
	PSB_PINK};
/**************************************************************************
函数功能：PS2接收器模块的初始化代码
入口参数：无
返回参数：无
**************************************************************************/
void ps2_init(void)
{
	// 初始化GPIO引脚
	gpio_init(PS2_DI, GPI, 1, GPI_PULL_DOWN); // 使用下拉输入

	// DO, CS, CLK设置为推挽输出
	gpio_init(PS2_DO, GPO, 1, GPO_PUSH_PULL);
	gpio_init(PS2_CS, GPO, 1, GPO_PUSH_PULL);
	gpio_init(PS2_CLK, GPO, 1, GPO_PUSH_PULL);

	// PS2通信前的正确初始状态
	gpio_set_level(PS2_CS, 1);	// CS必须为高电平
	gpio_set_level(PS2_CLK, 1); // CLK必须为高电平
	gpio_set_level(PS2_DO, 1);	// DO初始为高电平（与PS2协议一致）
}
/**************************************************************************
函数功能：PS2与手柄通信 发送命令
入口参数：cmd  发送的命令
返回  值：接收到的字节
**************************************************************************/
uint8 ps2_cmd(uint8 cmd)
{
	volatile uint16 ref = 0x01;
	PS2_Data[1] = 0;
	for (ref = 0x01; ref < 0x0100; ref <<= 1)
	{
		if (ref & cmd)
		{
			DO_H; // 输出一位控制位
		}
		else
			DO_L;

		CLK_H; // 时钟拉高
		DELAY_TIME;
		CLK_L;
		DELAY_TIME;
		CLK_H;
		if (DI)
			PS2_Data[1] = ref | PS2_Data[1];
	}
	system_delay_us(16);
	return PS2_Data[1];
}
/**************************************************************************
函数功能：判断是否为红灯模式,0x41=模拟绿灯，0x73=模拟红灯
入口参数：无
返回  值：1，红灯模式  0，其他模式
**************************************************************************/
uint8 ps2_red_light(void)
{

	CS_L;
	ps2_cmd(Comd[0]); // 开始命令
	ps2_cmd(Comd[1]); // 请求数据
	CS_H;
	if (PS2_Data[1] == 0X73)
		return 0;
	else
		return 1;
}
/**************************************************************************
函数功能：读取PS2手柄数据
入口参数：无
返回  值：无
**************************************************************************/
void ps2_read_data(void)
{

	volatile uint8 byte = 0;
	volatile uint16 ref = 0x01;
	CS_L;
	ps2_cmd(Comd[0]);				 // 开始命令
	ps2_cmd(Comd[1]);				 // 请求数据
	for (byte = 2; byte < 9; byte++) // 开始接受数据
	{
		for (ref = 0x01; ref < 0x100; ref <<= 1)
		{
			CLK_H;
			DELAY_TIME;
			CLK_L;
			DELAY_TIME;
			CLK_H;
			if (DI)
				PS2_Data[byte] = ref | PS2_Data[byte];
		}
		system_delay_us(16);
	}
	CS_H;
}
/**************************************************************************
函数功能：获取按下的按键编号
入口参数：无
返回  值：返回按下的按键编号(1-16)，无按键按下返回0
**************************************************************************/
uint8 ps2_data_key()
{
	uint8 index;

	ps2_clear_data();
	ps2_read_data();

	PS2_Handkey = (PS2_Data[4] << 8) | PS2_Data[3]; // 这是16个按键  按下为0， 未按下为1
	for (index = 0; index < 16; index++)
	{
		if ((PS2_Handkey & (1 << (PS2_MASK[index] - 1))) == 0)
			return index + 1;
	}
	return 0; // 没有任何按键按下
}

/**************************************************************************
函数功能：判断按键是否按下
入口参数：button   要判断的按键值
返回  值：按下返回1，未按下返回0
**************************************************************************/
uint8 ps2_button_pressed(uint16 button)
{
	ps2_read_data();
	PS2_Handkey = (PS2_Data[4] << 8) | PS2_Data[3]; // 这是16个按键 按下为0，未按下为1
	if ((PS2_Handkey & button) == 0)
		return 1;
	else
		return 0;
}

/**************************************************************************
函数功能：读取摇杆位置
入口参数：button   要读取的摇杆值
返回  值：摇杆位置值 (范围0~256)
**************************************************************************/
uint8 ps2_anolog_data(uint8 button)
{
	// ps2_read_data();
	return PS2_Data[button];
}

/**************************************************************************
函数功能：清除数据缓冲区
入口参数：无
返回  值：无
**************************************************************************/
void ps2_clear_data()
{
	uint8 a;
	for (a = 0; a < 9; a++)
		PS2_Data[a] = 0x00;
}
/******************************************************
函数功能: 手柄震动函数
入口参数: motor1:右侧小震动电机 0x00关，其他开
		motor2:左侧大震动电机 0x00~0xFF 电机开的力度
返回  值:无
******************************************************/
void ps2_vibration(uint8 motor1, uint8 motor2)
{

	CS_L;
	system_delay_us(16);

	ps2_cmd(0x01); // 开始命令
	ps2_cmd(0x42); // 请求数据
	ps2_cmd(0X00);
	ps2_cmd(motor1);
	ps2_cmd(motor2);
	ps2_cmd(0X00);
	ps2_cmd(0X00);
	ps2_cmd(0X00);
	ps2_cmd(0X00);
	CS_H;
	system_delay_us(16);
}
/**************************************************************************
函数功能：short poll
 * @brief 执行PS2设备的短轮询操作
 * 该函数通过发送特定的命令序列来与PS2设备进行通信，
 * 用于获取设备的基本状态信息。整个过程包括拉低片选信号、
 * 发送命令序列、拉高片选信号，并在适当的时间进行延时。
**************************************************************************/

void ps2_short_poll(void)
{
	CS_L;
	system_delay_us(16);

	ps2_cmd(0x01);
	ps2_cmd(0x42);
	ps2_cmd(0X00);
	ps2_cmd(0x00);
	ps2_cmd(0x00);
	CS_H;
	system_delay_us(16);
}
/**************************************************************************
函数功能：进入配置
入口参数：无
返回  值：无
**************************************************************************/
void ps2_enter_config(void)
{
	CS_L;
	system_delay_us(16);
	ps2_cmd(0x01);
	ps2_cmd(0x43);
	ps2_cmd(0X00);
	ps2_cmd(0x01);
	ps2_cmd(0x00);
	ps2_cmd(0X00);
	ps2_cmd(0X00);
	ps2_cmd(0X00);
	ps2_cmd(0X00);
	CS_H;
	system_delay_us(16);
}
/**************************************************************************
函数功能：发送模式设置
入口参数：无
返回  值：无
**************************************************************************/
void ps2_turn_on_analog_mode(void)
{
	CS_L;
	ps2_cmd(0x01);
	ps2_cmd(0x44);
	ps2_cmd(0X00);
	ps2_cmd(0x01); // analog=0x01;digital=0x00  软件设置发送模式
	ps2_cmd(0x03); // Ox03锁存设置，即不可通过按键"MODE"设置模式。
				   // 0xEE不锁存软件设置，可通过按键"MODE"设置模式。
	ps2_cmd(0X00);
	ps2_cmd(0X00);
	ps2_cmd(0X00);
	ps2_cmd(0X00);
	CS_H;
	system_delay_us(16);
}
/**************************************************************************
函数功能：振动设置
入口参数：无
返回  值：无
**************************************************************************/
void ps2_vibration_mode(void)
{
	CS_L;
	system_delay_us(16);

	ps2_cmd(0x01);
	ps2_cmd(0x4D);
	ps2_cmd(0X00);
	ps2_cmd(0x00);
	ps2_cmd(0X01);
	CS_H;
	system_delay_us(16);
}
/**************************************************************************
函数功能：完成并保存配置
入口参数：无
返回  值：无
**************************************************************************/
void ps2_exit_config(void)
{
	CS_L;
	system_delay_us(16);

	ps2_cmd(0x01);
	ps2_cmd(0x43);
	ps2_cmd(0X00);
	ps2_cmd(0x00);
	ps2_cmd(0x5A);
	ps2_cmd(0x5A);
	ps2_cmd(0x5A);
	ps2_cmd(0x5A);
	ps2_cmd(0x5A);
	CS_H;
	system_delay_us(16);
}

/**************************************************************************
函数功能：手柄配置初始化
入口参数：无
返回  值：无
**************************************************************************/
void ps2_set_init(void)
{
	ps2_short_poll();
	ps2_short_poll();
	ps2_short_poll();
	ps2_enter_config();		   // 进入配置模式
	ps2_turn_on_analog_mode(); //"红绿灯"配置模式，并选择是否保存
	// ps2_vibration_mode();	//开启震动模式
	ps2_exit_config(); // 完成并保存配置
}
