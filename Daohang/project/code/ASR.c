#include "zf_common_headfile.h"
#include "ASR.h"

// 协议接收缓冲区
uint8 asr_rx_buffer[ASR_PROTOCOL_LEN]; // 接收缓冲区
uint8 asr_rx_index = 0;                // 接收数据索引
uint8 openmv_track_color = 0;          // 追踪颜色

/**
 * @brief 初始化ASR语音模块通信协议
 */
void asr_protocol_init(void)
{
    // 初始化UART接口
    uart_init(ASR_UART_INDEX, ASR_UART_BAUDRATE, ASR_UART_TX_PIN, ASR_UART_RX_PIN);
    uart_set_callback(ASR_UART_INDEX, asr_uart_callback, NULL);                 // 设置中断回调函数
    uart_set_interrupt_config(ASR_UART_INDEX, UART_INTERRUPT_CONFIG_RX_ENABLE); // 启用接收中断

    // 初始化接收缓冲区
    memset(asr_rx_buffer, 0, ASR_PROTOCOL_LEN);
    asr_rx_index = 0;
}

/**
 * @brief 发送协议命令
 *
 * @param func_id 功能字ID
 * @param data_id 数据ID
 */
void asr_send_command(uint8 func_id, uint8 data_id)
{
    uint8 tx_buffer[ASR_PROTOCOL_LEN];

    tx_buffer[0] = ASR_PROTOCOL_HEAD1;
    tx_buffer[1] = ASR_PROTOCOL_HEAD2;
    tx_buffer[2] = func_id;
    tx_buffer[3] = data_id;
    tx_buffer[4] = ASR_PROTOCOL_TAIL;

    uart_write_buffer(ASR_UART_INDEX, tx_buffer, ASR_PROTOCOL_LEN);
}

/**
 * @brief 发送播报语命令
 *
 * @param broadcast_id 播报语ID (0x5F~0x8A)
 */
void asr_send_broadcast(uint8 broadcast_id)
{
    // 检查播报语ID范围
    if (broadcast_id >= ASR_BROADCAST_MIN && broadcast_id <= ASR_BROADCAST_MAX)
    {
        asr_send_command(ASR_FUNC_BROADCAST, broadcast_id);
    }
}

/**
 * @brief 解析接收到的协议帧
 *
 * @param frame 完整的协议帧数据
 */
void asr_parse_protocol(uint8 *frame)
{
    // 检查帧头和帧尾
    if (frame[0] != ASR_PROTOCOL_HEAD1 ||
        frame[1] != ASR_PROTOCOL_HEAD2 ||
        frame[4] != ASR_PROTOCOL_TAIL)
    {
        return; // 帧格式错误
    }

    uint8 func_id = frame[2];
    uint8 data_id = frame[3];

    // printf("FuncID: 0x%02X, DataID: 0x%02X\r\n", func_id, data_id);

    // 只处理命令词条(功能字ID 0x00)
    if (func_id == ASR_FUNC_SYSTEM)
    {
        // 处理机器人动作控制命令
        if (data_id >= ASR_CMD_MIN && data_id <= ASR_CMD_MAX)
        {
            printf("CMDID: 0x%02X\r\n", data_id);
            // 预留每个命令ID的处理逻辑
            switch (data_id)
            {
            case 0x01: /* 命令ID 1 处理 */
                printf("Command 0x01 received\r\n");
                break;
            case 0x02: /* 命令ID 2 处理 */
                printf("Command 0x02 received\r\n");
                break;
            case 0x03: /* 命令ID 3 处理 */
                printf("Command 0x03 received\r\n");
                break;
            case 0x04: /* 小车前进 */
                printf("Command 0x04 received\r\n");
                Motor_Out(5000, 5000); // 电机输出
                user_delay_ms(2000);
                Motor_Out(0, 0); // 电机输出
                break;
            case 0x05: /* 小车后退 */
                printf("Command 0x05 received\r\n");
                Motor_Out(-5000, -5000); // 电机输出
                user_delay_ms(2000);
                Motor_Out(0, 0); // 电机输出
                break;
            case 0x06: /* 小车左转 */
                printf("Command 0x06 received\r\n");
                Motor_Out(-1500, 1500); // 电机输出
                user_delay_ms(2000);
                Motor_Out(0, 0); // 电机输出
                break;
            case 0x07: /* 小车右转 */
                printf("Command 0x07 received\r\n");
                Motor_Out(1500, -1500);
                user_delay_ms(2000);
                Motor_Out(0, 0);
                break;
                /********************************************************************************* */
            case 0x2B: /* 夹紧 */
                printf("Command 0x2B received\r\n");
                servo_set_angle(SERVO4, 135);
                break;
            case 0x2C: /* 松开 */
                printf("Command 0x2C received\r\n");
                servo_set_angle(SERVO4, 90); // 松开
                break;
            /********************************************************************************* */
            case 0x49: /* 开始追踪红色 */
                printf("Command 0x49 received\r\n");
                openmv_track_color = OPENMV_COLOR_RED;
                break;
            case 0x4A: /* 开始追踪绿色 */
                printf("Command 0x4A received\r\n");
                openmv_track_color = OPENMV_COLOR_GREEN;
                break;
            case 0x4B: /* 开始追踪蓝色 */
                printf("Command 0x4B received\r\n");
                openmv_track_color = OPENMV_COLOR_BLUE;
                break;
            case 0x4E: /* 夹取红色*/
                printf("Command 0x49 received\r\n");
               // servo_AutoZhuaqv();
                break;

                /********************************************************************************* */

            default: /* 未知命令ID处理 */
                break;
            }
        }
        else
        {
            printf("Invalid CMDID: 0x%02X\r\n", data_id);
        }
    }
    // 不处理功能性词条(功能字ID 0x01~0x0A)和播报语词条(功能字ID 0xFF)
}

/**
 * @brief 接收并解析来自ASR模块的数据
 *        建议在主循环中定期调用此函数
 */
// UART接收中断回调函数
void asr_uart_callback(uint32_t state, void *ptr)
{
    uint8 data;

    // 检查是否为接收中断
    if (state == UART_INTERRUPT_STATE_RX)
    {
        // 读取一个字节数据
        if (uart_read_byte(ASR_UART_INDEX, &data) == 1)
        {
            if (asr_rx_index == 0 && data != ASR_PROTOCOL_HEAD1)
            {
                return; // 等待帧头1
            }

            if (asr_rx_index == 1 && data != ASR_PROTOCOL_HEAD2)
            {
                asr_rx_index = 0; // 帧头错误，重新等待帧头1
                return;
            }

            asr_rx_buffer[asr_rx_index++] = data;

            // 如果接收完一帧数据
            if (asr_rx_index >= ASR_PROTOCOL_LEN)
            {
                // 检查帧尾
                if (asr_rx_buffer[4] == ASR_PROTOCOL_TAIL)
                {
                    // printf("ASR Frame Received\r\n");
                    // 解析协议帧
                    asr_parse_protocol(asr_rx_buffer);
                }
                else
                {
                    printf("ASR Frame Tail Error: 0x%02X\r\n", asr_rx_buffer[4]);
                }

                // 重置接收索引
                asr_rx_index = 0;
                memset(asr_rx_buffer, 0, ASR_PROTOCOL_LEN);
            }
        }
    }
}

// 语音播报识别到的颜色
void asr_speak_color(uint8 color)
{
    switch (color)
    {
    case OPENMV_COLOR_RED:
        asr_send_command(ASR_FUNC_BROADCAST, ASR_BROADCAST_RED);
        asr_send_broadcast(ASR_BROADCAST_RED);
        break;
    case OPENMV_COLOR_GREEN:
        asr_send_command(ASR_FUNC_BROADCAST, ASR_BROADCAST_GREEN);
        asr_send_broadcast(ASR_BROADCAST_GREEN);
        break;
    case OPENMV_COLOR_BLUE:
        asr_send_command(ASR_FUNC_BROADCAST, ASR_BROADCAST_BLUE);
        asr_send_broadcast(ASR_BROADCAST_BLUE);
        break;
    }
}

// /**
//  * @brief 接收并解析来自ASR模块的数据
//  *        建议在主循环中定期调用此函数--轮询方式
//  */
// void asr_receive_handler(void)
// {
//     uint8 data;

//     // 循环读取UART缓冲区中的所有数据
//     while (uart_read_byte(ASR_UART_INDEX, &data) == 1)
//     {
//         if (asr_rx_index == 0 && data != ASR_PROTOCOL_HEAD1)
//         {
//             continue; // 等待帧头1
//         }

//         if (asr_rx_index == 1 && data != ASR_PROTOCOL_HEAD2)
//         {
//             asr_rx_index = 0; // 帧头错误，重新等待帧头1
//             continue;
//         }

//         asr_rx_buffer[asr_rx_index++] = data;

//         // 如果接收完一帧数据
//         if (asr_rx_index >= ASR_PROTOCOL_LEN)
//         {
//             // 解析协议帧
//             asr_parse_protocol(asr_rx_buffer);

//             // 重置接收索引
//             asr_rx_index = 0;
//             memset(asr_rx_buffer, 0, ASR_PROTOCOL_LEN);
//         }
//     }
// }
