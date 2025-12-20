#ifndef _OPENMV_H_
#define _OPENMV_H_

#include "zf_common_typedef.h"
#include "zf_common_headfile.h"

// 定义OpenMV使用的串口配置
#define OPENMV_UART (UART_1)                  // OpenMV使用串口1
#define OPENMV_UART_BAUD (115200)             // 波特率115200
#define OPENMV_TX UART1_TX_A8                 // 发送引脚
#define OPENMV_RX UART1_RX_A9                 // 接收引脚
#define OPENMV_UART_PRIORITY (UART1_INT_IRQn) // 中断优先级

// 数据缓冲区大小
#define OPENMV_BUFFER_SIZE (64) // 缓冲区大小

// OpenMV协议帧结构
#define OPENMV_FRAME_HEADER1 (0xAA) // 帧头1
#define OPENMV_FRAME_HEADER2 (0x55) // 帧头2
#define OPENMV_FRAME_TAIL (0x0A)    // 帧尾
#define OPENMV_FRAME_LEN (8)        // 帧长度

// 颜色ID定义
#define OPENMV_COLOR_BLUE (0x01)  // 蓝色
#define OPENMV_COLOR_GREEN (0x02) // 绿色
#define OPENMV_COLOR_RED (0x03)   // 红色

// OpenMV目标信息结构体
typedef struct
{
    uint8_t color;   // 1:Blue, 2:Green, 3:Red
    uint16_t x_pos;  // 0-320
    uint8_t y_pos;   // 0-240
    uint8_t dist_cm; // 距离 (cm)
} TargetInfo_t;

// 函数声明
void openmv_uart_init(void);                                         // 初始化
void openmv_uart_send(uint8_t *data, uint32_t len);                  // 发送数据
void openmv_data_process(uint8_t *frame, TargetInfo_t *target_info); // 解析数据帧
void openmv_uart_callback(uint32_t state, void *ptr);
void openmv_print_target_info(TargetInfo_t *target_info); // 打印目标信息

void openmv_track(uint8_t target_color); // OpenMV追踪功能

extern uint8_t openmv_receive_flag;
extern TargetInfo_t target_info; // OpenMV目标信息

#endif