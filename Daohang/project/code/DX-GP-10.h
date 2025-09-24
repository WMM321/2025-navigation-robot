#ifndef __DX_GP_10_h_
#define __DX_GP_10_h_
#include "zf_common_headfile.h"

#define GP10_UART_INDEX (UART_2)        // GP10对应使用的串口号
#define GP10_UART_BUAD_RATE (9600)      // GP10对应使用的串口波特率
#define GP10_UART_TX_PIN (UART2_TX_B15) // GP10对应模块的 TX 要接到单片机的 RX
#define GP10_UART_RX_PIN (UART2_RX_B16) // GP10对应模块的 RX 要接到单片机的 TX
// #define GP10_UART_RTS_PIN ()

#define GP10_UART_BUFFER_SIZE (128)     // 缓冲区大小
#define GP10_UART_TIMEOUT_COUNT (0x64) // 超时计数不能太短 否则会直接导致通信异常

//================================================声明 DX-GP-10 基础函数===================================================
uint32 GP10_uart_send_byte(const uint8 data);                // 发送一个字节
uint32 GP10_uart_send_buffer(const uint8 *buff, uint32 len); // 发送数据块
uint32 GP10_uart_send_string(const char *str);               // 串口发送字符串
uint32 GP10_uart_read_buffer(uint8 *buff, uint32 len);       // 串口读取数据

void GP10_DataProcess(void);                                 // 数据处理函数
void GP10_uart_callback(void);                               // 串口中断回调函数

void GP10_Init(void);

// NMEA协议解析相关函数
void GP10_ParseNMEA(char *data, uint32 len);
void GP10_ParseGNGGA(char *data);
void GP10_ParseGNRMC(char *data);
//================================================声明 DX-GP-10 基础函数===================================================

/*
$GNGGA,045753.000,2612.55044,N,11135.95612,E,1,13,1.0,152.7,M,-17.7,M,,*65
$GNGLL,2612.55044,N,11135.95612,E,045753.000,A,A*4E
$GNGSA,A,3,10,15,23,24,32,,,,,,,,1.5,1.0,1.1,1*37
$GNGSA,A,3,07,08,13,14,24,33,38,41,,,,,1.5,1.0,1.1,4*31
$GPGSV,3,1,10,10,59,338,44,12,,,25,15,07,085,16,18,,,14,0*62
$GPGSV,3,2,10,23,68,108,15,24,25,041,44,25,39,132,,28,36,231,,0*61
$GPGSV,3,3,10,31,06,224,,32,40,311,41,0*67
$BDGSV,2,1,08,07,07,184,31,08,74,051,24,13,73,006,20,14,27,093,19,0*79
$BDGSV,2,2,08,24,27,046,45,33,47,071,43,38,70,103,18,41,51,345,46,0*78
$GNRMC,045753.000,A,2612.55044,N,11135.95612,E,0.00,77.55,230925,,,A,V*3C
$GNVTG,77.55,T,,M,0.00,N,0.00,K,A*13
$GNZDA,045753.000,23,09,2025,00,00*45
$GPTXT,01,01,01,ANTENNA OPEN*25
*/
#endif