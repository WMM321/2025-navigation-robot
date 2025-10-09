#ifndef __DX_GP_10_h_
#define __DX_GP_10_h_
#include "zf_common_headfile.h"

#define GP10_UART_INDEX (UART_3)        // GP10对应使用的串口号
#define GP10_UART_BUAD_RATE (9600)      // GP10对应使用的串口波特率
#define GP10_UART_TX_PIN (UART3_TX_A26) // GP10对应模块的 TX 要接到单片机的 RX
#define GP10_UART_RX_PIN (UART3_RX_A25) // GP10对应模块的 RX 要接到单片机的 TX
// #define GP10_UART_RTS_PIN ()

// GNRMC语句数据结构体
typedef struct
{
    char UTC_Time[16];      // UTC时间-时时分分秒秒.秒秒秒
    char Status[2];         // 位置有效标志A-有效，V-无效
    float Latitude;         // 纬度 (数值)
    char Lat_Direction[2];  // 纬度方向--N-北纬，S-南纬
    float Longitude;        // 经度 (数值)
    char Lon_Direction[2];  // 经度方向--E-东经，W-西经
    float Speed;            // 地面速度--单位：节
    float Course;           // 地面航向--单位：度
    char Date[16];          // UTC日期--日日月月年年
    float MV;               // 磁偏角--单位：度()
    char MVE[16];           // 磁偏角方向
    char Mode[2];           // 模式指示
} gnrmc_data_struct;

//================================================声明 DX-GP-10 基础函数===================================================
uint32 GP10_uart_send_byte(const uint8 data);                // 发送一个字节
uint32 GP10_uart_send_buffer(const uint8 *buff, uint32 len); // 发送数据块
uint32 GP10_uart_send_string(const char *str);               // 串口发送字符串
void GP10_uart_callback(void);                               // 串口中断回调函数
extern volatile uint8 GP10_uart_flag;
extern gnrmc_data_struct gnrmc_data; // GNRMC语句数据结构体
void GP10_Init(void);
uint8 GP10_Navigation(float target_lat, float target_lon); // 导航任务函数
#endif