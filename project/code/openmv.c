#include "zf_common_headfile.h"
#include "openmv.h"
#include "wmm_lqtb6612.h" // 包含电机控制头文件

uint8_t openmv_receive_flag = 0; // 接收完成标志
// 协议缓冲区
uint8 openmv_uart_buf[OPENMV_FRAME_LEN]; // 接收缓冲区
uint8 openmv_uart_index = 0;             // 接收数据索引

TargetInfo_t target_info; // OpenMV目标信息

void openmv_uart_init(void)
{
    uart_init(OPENMV_UART, OPENMV_UART_BAUD, OPENMV_TX, OPENMV_RX);
    uart_set_callback(OPENMV_UART, openmv_uart_callback, NULL);              // 设置中断回调函数
    uart_set_interrupt_config(OPENMV_UART, UART_INTERRUPT_CONFIG_RX_ENABLE); // 启用接收中断
    //  初始化接收缓冲区
    memset(openmv_uart_buf, 0, OPENMV_FRAME_LEN);
    openmv_uart_index = 0; // 清空接收缓冲区
}

/**
 * @brief OpenMV UART接收中断回调函数
 * @param state 中断状态，用于判断是接收还是发送中断
 * @param ptr 指向用户数据的指针（本函数中未使用）
 * @note 该函数处理来自OpenMV的数据帧，数据帧格式为：
 *       - 帧头1(OPENMV_FRAME_HEADER1)
 *       - 帧头2(OPENMV_FRAME_HEADER2)
 *       - 数据部分
 *       - 帧尾(OPENMV_FRAME_TAIL)
 *       当接收到完整数据帧时，会设置接收完成标志并调用数据处理函数
 */
void openmv_uart_callback(uint32_t state, void *ptr)
{
    uint8 data;
    // 检查是否为接收中断
    if (state == UART_INTERRUPT_STATE_RX)
    {
        // 读取一个字节数据
        if (uart_read_byte(OPENMV_UART, &data) == 1)
        {
            if (openmv_uart_index == 0 && data != OPENMV_FRAME_HEADER1)
            {
                return; // 等待帧头1
            }

            if (openmv_uart_index == 1 && data != OPENMV_FRAME_HEADER2)
            {
                openmv_uart_index = 0; // 帧头错误，重新等待帧头1
                return;
            }

            openmv_uart_buf[openmv_uart_index++] = data;

            if (openmv_uart_index == OPENMV_FRAME_LEN)
            {
                // 检查帧尾
                if (openmv_uart_buf[7] == OPENMV_FRAME_TAIL)
                {
                    openmv_receive_flag = 1; // 设置接收完成标志
                    printf("openmv_receive_flag = 1\n");
                    openmv_data_process(openmv_uart_buf, &target_info);
                    // 打印接收到的数据
                    // printf("OpenMV Frame Received: ");
                    // for (int i = 0; i < OPENMV_FRAME_LEN; i++)
                    // {
                    //     printf("%02X ", openmv_uart_buf[i]);
                    // }
                }
                // 重置接收索引
                openmv_uart_index = 0;
                memset(openmv_uart_buf, 0, OPENMV_FRAME_LEN);
            }
        }
    }
}

// 接收并解析来自OpenMV的数据
void openmv_data_process(uint8 *frame, TargetInfo_t *target_info)
{
    // 检查帧头和帧尾
    if (frame[0] == OPENMV_FRAME_HEADER1 &&
        frame[1] == OPENMV_FRAME_HEADER2 &&
        frame[7] == OPENMV_FRAME_TAIL)
    {

        // 提取颜色ID
        target_info->color = frame[2];

        // 提取X坐标 (由高低位合成)
        target_info->x_pos = (frame[3] << 8) | frame[4];

        // 提取Y坐标
        target_info->y_pos = frame[5];

        // 提取距离
        target_info->dist_cm = frame[6];
    }
}

// 打印目标信息
void openmv_print_target_info(TargetInfo_t *target_info)
{
    printf("Color: %d, X: %d, Y: %d, Distance: %d cm\n",
           target_info->color, target_info->x_pos, target_info->y_pos, target_info->dist_cm);
}

/**
 * @brief 根据目标颜色进行追踪控制
 *
 * @param target_color 目标颜色值
 #define OPENMV_COLOR_BLUE (0x01)  // 蓝色
#define OPENMV_COLOR_GREEN (0x02) // 绿色
#define OPENMV_COLOR_RED (0x03)   // 红色

 */
void openmv_track(uint8_t target_color)
{
    // 判断目标颜色是否与指定颜色匹配
    if (target_info.color != target_color)
    {
        return; // 如果颜色不匹配，则不执行追踪
    }

    int X_err; // 误差  -160~0~160

    X_err = 160 - target_info.x_pos; // 计算X轴误差

    printf("X_err = %d\n", X_err);
    if ((X_err > 0) && (X_err < 150))
    {
        Motor_Out(1500, -1500);
    }
    else if ((X_err < 0) && (X_err > -150))
    {
        Motor_Out(-1500, 1500);
    }
}
