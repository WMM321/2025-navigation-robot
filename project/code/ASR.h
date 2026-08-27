#ifndef _ASR_H_
#define _ASR_H_

#include "zf_common_headfile.h"

// UART配置
#define ASR_UART_INDEX       (UART_3)        // ASR对应使用的串口号
#define ASR_UART_BAUDRATE    (115200)        // ASR串口波特率
#define ASR_UART_TX_PIN      (UART3_TX_A26)   // ASR模块的 TX 要接到单片机的 RX
#define ASR_UART_RX_PIN      (UART3_RX_A25)  // ASR模块的 RX 要接到单片机的 TX

// 协议帧格式定义
#define ASR_PROTOCOL_HEAD1   (0xAA)          // 帧头1
#define ASR_PROTOCOL_HEAD2   (0x55)          // 帧头2
#define ASR_PROTOCOL_TAIL    (0xFB)          // 帧尾
#define ASR_PROTOCOL_LEN     (5)             // 协议帧长度

// 功能字ID定义
#define ASR_FUNC_SYSTEM      (0x00)          // 命令词条
#define ASR_FUNC_FUNCTIONAL  (0x01)          // 功能性词条起始ID
#define ASR_FUNC_FUNCTIONAL_MAX (0x0A)       // 功能性词条最大ID
#define ASR_FUNC_BROADCAST   (0xFF)          // 播报语词条

// 功能性词条(0x01~0x0A)数据ID定义
#define ASR_FUNC_DATA_DEFAULT (0x00)         // 功能性词条默认数据ID

// 命令词条(0x01~0x8B)数据ID范围
#define ASR_CMD_MIN          (0x01)          // 命令词条最小ID
#define ASR_CMD_MAX          (0x8B)          // 命令词条最大ID

// 播报语词条(0x5F~0x8A)数据ID范围
#define ASR_BROADCAST_MIN    (0x5F)          // 播报语词条最小ID
#define ASR_BROADCAST_MAX    (0x8A)          // 播报语词条最大ID

// 功能性词条命令定义
#define ASR_VOLUME_UP        (0x04)          // 增大音量
#define ASR_SPEECH_ON        (0x09)          // 开启播报

// 典型命令词条ID定义（预留扩展空间）
#define ASR_CMD_STOP1        (0x01)          // 小车停止
#define ASR_CMD_STOP2        (0x02)          // 停车
#define ASR_CMD_NAV4         (0x20)          // 导航去四号位
#define ASR_CMD_STAYAWAY     (0x8B)          // 不要过来

// 典型播报语词条ID定义（预留扩展空间）
#define ASR_BROADCAST_RED    (0x5F)          // 这是红色
#define ASR_BROADCAST_BLUE   (0x60)          // 这是蓝色
#define ASR_BROADCAST_GREEN  (0x61)          // 这是绿色
#define ASR_BROADCAST_INIT   (0x67)          // 初始化完成
#define ASR_BROADCAST_WASTE  (0x8A)          // 这是卫生纸,属于干垃圾

// 全局变量声明
extern uint8 asr_rx_buffer[ASR_PROTOCOL_LEN];
extern uint8 asr_rx_index;
extern uint8 openmv_track_color; // 追踪颜色

// 函数声明
extern void asr_protocol_init(void);
extern void asr_send_command(uint8 func_id, uint8 data_id);
extern void asr_parse_protocol(uint8 *frame);
extern void asr_receive_handler(void);
extern void asr_uart_callback(uint32_t state, void *ptr);
extern void asr_speak_color(uint8 color); // 播报颜色

#endif

