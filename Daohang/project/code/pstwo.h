#ifndef _pstwo_h_
#define _pstwo_h_

#include "zf_common_headfile.h"

// PS2 手柄引脚定义
// 可以根据实际硬件连接进行修改
#define PS2_DI      A27      // 数据输入
#define PS2_DO      A24      // 数据输出
#define PS2_CS      B20      // 片选信号
#define PS2_CLK     A22      // 时钟信号

#define PS2_speed   60    //速度系数建议值20~80
#define PS2_turn    20    //转向系数建议值20


#define DI gpio_get_level(PS2_DI)

#define DO_H gpio_set_level(PS2_DO, 1)
#define DO_L gpio_set_level(PS2_DO, 0)

#define CS_H gpio_set_level(PS2_CS, 1)
#define CS_L gpio_set_level(PS2_CS, 0)

#define CLK_H gpio_set_level(PS2_CLK, 1)
#define CLK_L gpio_set_level(PS2_CLK, 0)

// 按键定义
#define PSB_SELECT      1
#define PSB_L3          2
#define PSB_R3          3
#define PSB_START       4
#define PSB_PAD_UP      5
#define PSB_PAD_RIGHT   6
#define PSB_PAD_DOWN    7
#define PSB_PAD_LEFT    8
#define PSB_L2          9
#define PSB_R2          10
#define PSB_L1          11
#define PSB_R1          12
#define PSB_GREEN       13
#define PSB_RED         14
#define PSB_BLUE        15
#define PSB_PINK        16

#define PSB_TRIANGLE    13
#define PSB_CIRCLE      14
#define PSB_CROSS       15
#define PSB_SQUARE      16

// 摇杆数据索引定义
#define PSS_RX 5                // 右摇杆X轴数据
#define PSS_RY 6                // 右摇杆Y轴数据
#define PSS_LX 7                // 左摇杆X轴数据
#define PSS_LY 8                // 左摇杆Y轴数据

// 外部变量声明
extern uint8 PS2_Data[9];
extern uint16 PS2_MASK[16];
extern uint16 PS2_Handkey;
extern uint8 PS2_LX, PS2_LY, PS2_RX, PS2_RY, PS2_KEY; // PS2手柄数据
extern uint8 PS2_START_FLAG;// PS2手柄启动标志
extern uint8 PS2_Navigation_FLAG;// 导航开启标志
 

// 函数声明
void ps2_init(void);                                   // PS2 手柄初始化
uint8 ps2_red_light(void);                             // 判断是否为红灯模式
void ps2_read_data(void);                              // 读取手柄数据
uint8 ps2_cmd(uint8 cmd);                               // 向手柄发送命令
uint8 ps2_data_key(void);                              // 按键值读取
uint8 ps2_anolog_data(uint8 button);                    // 得到一个摇杆的模拟量
void ps2_clear_data(void);                             // 清除数据缓冲区
void ps2_vibration(uint8 motor1, uint8 motor2);         // 振动设置

void ps2_enter_config(void);                           // 进入配置
void ps2_turn_on_analog_mode(void);                    // 发送模拟量
void ps2_vibration_mode(void);                         // 振动设置
void ps2_exit_config(void);                            // 完成配置
void ps2_set_init(void);                               // 配置初始化

void ps2_get_data(void);                              // 读取手柄数据到全局变量
void ps2_control(void);                            // 控制函数
void ps2_key_task(void);                           // 按键任务调度



#endif





