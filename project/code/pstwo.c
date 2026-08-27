#include "pstwo.h"

#define DELAY_TIME system_delay_us(5); // 延时5微秒，PS2通信时序要求

// 全局变量定义
uint16 PS2_Handkey;															// 按键值读取，临时存储
uint8 Comd[2] = {0x01, 0x42};												// 开始命令，请求数据
uint8 PS2_Data[9] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; // 数据存储数组
uint8 PS2_LX, PS2_LY, PS2_RX, PS2_RY, PS2_KEY;								// PS2手柄数据
uint8 PS2_START_FLAG = 0;													// PS2手柄启动标志
uint8 PS2_Navigation_FLAG = 0;												// 导航开启标志
uint8 PS2_SERVO_FLAG = 0;													// 舵机任务标志

uint16 PS2_servo1_duty = 400; // 舵机1角度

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
函数功能：读取PS2手柄数据到PS2_Data[]数组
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

/**************************************************************************
函数功能：读取手柄数据到全局变量-uint8 PS2_LX, PS2_LY, PS2_RX, PS2_RY, PS2_KEY;

ps2_get_data这个函数只有放在主函数中是正常的，放在任何中断都会导致主函数异常:

中断上下文问题：
	当 ps2_get_data() 在中断服务程序中被调用时，它会调用 system_delay_us() 函数。
	如果主循环中也在使用 SysTick 定时器（例如通过 system_delay_ms() 函数），就会产生冲突。

SysTick 定时器冲突：
	主循环中使用 system_delay_ms() 函数时，会配置并使用 SysTick 定时器
	在中断中调用 ps2_get_data() 时，system_delay_us() 也会配置和使用同一个 SysTick 定时器
	这两个函数对同一个定时器的配置和使用会产生冲突，导致延时功能异常
**************************************************************************/
void ps2_get_data(void)
{
	PS2_KEY = ps2_data_key();  // 获取按键值
	PS2_LX = PS2_Data[PSS_LX]; // 获取左摇杆X轴数据
	PS2_LY = PS2_Data[PSS_LY]; // 获取左摇杆Y轴数据
	PS2_RX = PS2_Data[PSS_RX]; // 获取右摇杆X轴数据
	PS2_RY = PS2_Data[PSS_RY]; // 获取右摇杆Y轴数据

	// printf("PS2_LX: %d, PS2_LY: %d, PS2_RX: %d, PS2_RY: %d, PS2_KEY: %d\n",PS2_LX, PS2_LY, PS2_RX, PS2_RY, PS2_KEY);
}

/**************************************************************************
 * 函数功能：PS2手柄运动控制
 * 入口参数：无
 * 返回  值：无
 **************************************************************************/
void ps2_control(void)
{
	// 定义死区阈值，防止手柄微小抖动影响
	const int DEAD_ZONE = 10; // 死区阈值，可根据实际需要调整
	int motor_L, motor_R;	  // 左右电机输出值

	// 计算摇杆偏差（中心点校准）
	int ly_diff = 127 - PS2_LY;
	int lx_diff = 128 - PS2_RX;

	// 应用死区：在死区内则视为零输入
	if (ly_diff <= DEAD_ZONE && ly_diff >= -DEAD_ZONE)
		ly_diff = 0;
	if (lx_diff <= DEAD_ZONE && lx_diff >= -DEAD_ZONE)
		lx_diff = 0;

	// 计算左右电机输出值（差速驱动模型）
	motor_L = ly_diff * PS2_speed - lx_diff * PS2_turn;
	motor_R = ly_diff * PS2_speed + lx_diff * PS2_turn;

	// 限制电机输出在有效范围内 (-10000 到 10000)
	if (motor_L > 10000)
		motor_L = 10000;
	if (motor_L < -10000)
		motor_L = -10000;
	if (motor_R > 10000)
		motor_R = 10000;
	if (motor_R < -10000)
		motor_R = -10000;

	Motor_Out(motor_L, motor_R);
	// // 舵机控制
	// servo_set_duty(SERVO1, 250 + (PS2_RX * 4)); // 右摇杆X轴控制舵机1
	// servo_set_duty(SERVO2, 250 + (PS2_RY * 4)); // 右摇杆Y轴控制舵机2
}

/**************************************************************************
 * 函数功能：PS2按键任务调度
 * 入口参数：无
 * 返回  值：无
 **************************************************************************/
void ps2_key_task(void)
{
	switch (PS2_KEY)
	{
	case PSB_START:						  // 4
		PS2_START_FLAG = !PS2_START_FLAG; // 切换启动标志
		beep_set(1, 100);
		// printf("PSB_START\n");
		break;
	case PSB_SELECT: // 1
		// printf("PSB_SELECT\n");
		break;
	case PSB_L3: // 2
		// printf("PSB_L3\n");
		break;
	case PSB_R3: // 3
		// printf("PSB_R3\n");
		break;
	case PSB_PAD_UP:		// 5
		PS2_SERVO_FLAG = 2; // 舵机任务2--抓取
		beep_set(3, 100);
		// printf("PSB_UP\n");
		break;
	case PSB_PAD_RIGHT: // 6
		// printf("PSB_RIGHT\n");
		break;
	case PSB_PAD_DOWN: // 7
		beep_set(1, 500);
		servo_guiwei(); // 归位
		// printf("PSB_DOWN\n");
		break;
	case PSB_PAD_LEFT:		// 8
		PS2_SERVO_FLAG = 1; // 舵机任务1--扫描
		beep_set(2, 100);
		// printf("PSB_LEFT\n");
		break;
	case PSB_L2: // 9
		// printf("PSB_L2\n");

		PS2_Navigation_FLAG = 1; // 导航开启标志

		break;
	case PSB_R2: // 10
		// printf("PSB_R2\n");
		while (1)
		{
			BEEP_ON;
			TB6612_stop();
		}

		break;
	case PSB_L1: // 11
		// printf("PSB_L1\n");
		break;
	case PSB_R1:		  // 12
		beep_set(1, 200); // 短鸣响
		// printf("PSB_R1\n");
		break;
	case PSB_TRIANGLE:		// 13
		
		beep_set(1, 100);
		// servo_zhuaqv(); // 抓取
		servo_set_angle(SERVO4, 135);
		// printf("PSB_TRIANGLE\n");
		break;
	case PSB_CIRCLE: // 14
		PS2_servo1_duty -= 15;
		if (PS2_servo1_duty < 250)
			PS2_servo1_duty = 250;
		servo_set_duty(SERVO1, PS2_servo1_duty);
		// beep_set(1, 200); // 短鸣响

		// printf("PSB_CIRCLE\n");
		break;
	case PSB_CROSS: // 15
		beep_set(1, 100);//
		servo_set_angle(SERVO4, 90);//松开
		// printf("PSB_CROSS\n");
		break;
	case PSB_SQUARE: // 16
		PS2_servo1_duty += 15;
		if (PS2_servo1_duty > 1250)
			PS2_servo1_duty = 1250;
		servo_set_duty(SERVO1, PS2_servo1_duty);
		// beep_set(1, 200); // 短鸣响

		// printf("PSB_SQUARE\n");
		break;
	default:
		break;
	}
}