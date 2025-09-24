#include "DX-GP-10.h"
#include "zf_common_headfile.h"

static fifo_struct GP10_uart_fifo;                    // 缓冲区结构体
static uint8 GP10_uart_buffer[GP10_UART_BUFFER_SIZE]; // 缓冲区

static uint8 GP10_uart_data = 0; // 接收数据
volatile uint8 GP10_uart_flag = 0; // 接收标志位

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     DX-GP-10模块 发送数据
// 参数说明     data            8bit 数据
// 返回参数     uint32          剩余发送长度 0-发送完毕 1-未发送完成
// 使用示例     GP10_uart_send_byte(data);
// 备注信息
//-------------------------------------------------------------------------------------------------------------------
uint32 GP10_uart_send_byte(const uint8 data)
{
    uart_write_byte(GP10_UART_INDEX, data); // 发送数据
    return 0;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     DX-GP-10模块 发送数据块
// 参数说明     *buff           发送缓冲区
// 参数说明     len             发送数据长度
// 返回参数     uint32          剩余发送长度
// 使用示例     GP10_uart_send_buffer(buff, 64);
// 备注信息
//-------------------------------------------------------------------------------------------------------------------
uint32 GP10_uart_send_buffer(const uint8 *buff, uint32 len)
{
    zf_assert(NULL != buff);
    uart_write_buffer(GP10_UART_INDEX, buff, len); // 发送数据
    return 0;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     DX-GP-10模块 发送字符串
// 参数说明     *str            要发送的字符串地址
// 返回参数     uint32          剩余发送长度
// 使用示例     GP10_uart_send_string("Believe in yourself.");
// 备注信息
//-------------------------------------------------------------------------------------------------------------------
uint32 GP10_uart_send_string(const char *str)
{
    zf_assert(NULL != str);
    uart_write_string(GP10_UART_INDEX, str); // 发送数据
    return 0;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     DX-GP-10模块 读取缓冲
// 参数说明     *buff           接收缓冲区
// 参数说明     len             读取数据长度
// 返回参数     uint32          实际读取数据长度
// 使用示例     GP10_uart_read_buffer(buff, 32);
// 备注信息
//-------------------------------------------------------------------------------------------------------------------
uint32 GP10_uart_read_buffer(uint8 *buff, uint32 len)
{
    zf_assert(NULL != buff);                                                 // 缓冲区不能为空
    uint32 data_len = len;                                                   // 需要读取的数据长度
    fifo_read_buffer(&GP10_uart_fifo, buff, &data_len, FIFO_READ_AND_CLEAN); // 读取数据
    return data_len;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     DX-GP-10模块 串口中断回调函数
// 参数说明     void
// 返回参数     void
// 使用示例     GP10_uart_callback();
// 备注信息     该函数在 ISR 文件 串口中断程序被调用
//-------------------------------------------------------------------------------------------------------------------
void GP10_uart_callback(void)
{
    if (uart_query_byte(GP10_UART_INDEX, &GP10_uart_data)) // 读取到一个数据
    {
        // 判断是不是"$"开头的数据，是的话清空缓冲区
        if (GP10_uart_data == '$')
        {
            printf("$--ok\r\n");
            fifo_clear(&GP10_uart_fifo); // 清空缓冲区
        }else if (GP10_uart_data == '\n') // 如果是换行符，则处理数据
        {
            printf("over\r\n");
            GP10_uart_flag = 1; // 设置接收完成标志  

        }
        
        // if (fifo_write_buffer(&GP10_uart_fifo, &GP10_uart_data, 1) == 0) // 写入缓冲区
        // {
        //     fifo_clean(&GP10_uart_fifo); // 如果写入失败则清空缓冲区
        // }
        fifo_write_buffer(&GP10_uart_fifo, &GP10_uart_data, 1); // 写入缓冲区

    }
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     DX-GP-10模块 初始化
// 参数说明     void
// 返回参数     void
// 使用示例     DXGP_10_Init();
// 备注信息
//-------------------------------------------------------------------------------------------------------------------
void GP10_Init(void)
{
    fifo_init(&GP10_uart_fifo, FIFO_DATA_8BIT, GP10_uart_buffer, GP10_UART_BUFFER_SIZE);
    uart_init(GP10_UART_INDEX, GP10_UART_BUAD_RATE, GP10_UART_TX_PIN, GP10_UART_RX_PIN);
    uart_set_interrupt_config(GP10_UART_INDEX, UART_INTERRUPT_CONFIG_RX_ENABLE); // 使能接收中断
}

// 数据处理
void GP10_DataProcess(void)
{
    uint8 rx_buffer[128];
    uint32 rx_len;

    // 从GP10模块读取数据
    rx_len = GP10_uart_read_buffer(rx_buffer, sizeof(rx_buffer));

    // 如果有数据，进行处理和打印
    if (rx_len > 0)
    {
        // 通过调试串口打印接收到的数据
        // uart_write_string(DEBUG_UART_INDEX, "GP10 Data: ");
        uart_write_buffer(DEBUG_UART_INDEX, rx_buffer, rx_len);
        uart_write_string(DEBUG_UART_INDEX, "\r\n");

        // 添加NMEA协议解析
        GP10_ParseNMEA((char *)rx_buffer, rx_len);
    }
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     NMEA协议解析
// 参数说明     *data           NMEA数据
// 参数说明     len             数据长度
// 返回参数     void
// 使用示例     GP10_ParseNMEA(data, len);
// 备注信息     解析NMEA语句
//-------------------------------------------------------------------------------------------------------------------
void GP10_ParseNMEA(char *data, uint32 len)
{
    char *p = data;
    char *sentence_start = NULL;
    uint32 i;

    // 查找NMEA语句起始符$
    for (i = 0; i < len; i++)
    {
        if (data[i] == '$')
        {
            sentence_start = &data[i];
            break;
        }
    }

    if (sentence_start != NULL)
    {
        // 查找语句结束符
        char *sentence_end = strchr(sentence_start, '\n');
        if (sentence_end != NULL)
        {
            // 提取完整语句
            uint32 sentence_len = sentence_end - sentence_start + 1;
            char sentence[128];
            if (sentence_len < sizeof(sentence))
            {
                memcpy(sentence, sentence_start, sentence_len);
                sentence[sentence_len] = '\0';

                // 解析不同类型的NMEA语句
                if (strncmp(sentence, "$GNGGA", 6) == 0)
                {
                    uart_write_string(DEBUG_UART_INDEX, "GNGGA: ");
                    GP10_ParseGNGGA(sentence);
                }
                else if (strncmp(sentence, "$GNRMC", 6) == 0)
                {
                    uart_write_string(DEBUG_UART_INDEX, "GNRMC: ");
                    // GP10_ParseGNRMC(sentence);
                }
                // 可以添加更多语句类型的解析
            }
        }
    }
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     解析GNGGA语句
// 参数说明     *data           GNGGA语句数据
// 返回参数     void
// 使用示例     GP10_ParseGNGGA(data);
// 备注信息     解析GNGGA定位信息语句
//-------------------------------------------------------------------------------------------------------------------
void GP10_ParseGNGGA(char *data)
{
    char *token;
    char data_copy[128];
    uint8 field_index = 0;

    // 复制数据避免修改原始数据
    strcpy(data_copy, data);

    // 使用逗号分隔符解析字段
    token = strtok(data_copy, ",");

    while (token != NULL)
    {
        switch (field_index)
        {
        case 1: // UTC时间
            uart_write_string(DEBUG_UART_INDEX, "UTC Time: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;

        case 2: // 纬度
            uart_write_string(DEBUG_UART_INDEX, "Latitude: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;

        case 3: // 纬度方向
            uart_write_string(DEBUG_UART_INDEX, "Lat Direction: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;

        case 4: // 经度
            uart_write_string(DEBUG_UART_INDEX, "Longitude: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;

        case 5: // 经度方向
            uart_write_string(DEBUG_UART_INDEX, "Lon Direction: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;

        case 6: // 定位状态
            uart_write_string(DEBUG_UART_INDEX, "GPS Quality: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;

        case 7: // 使用卫星数量
            uart_write_string(DEBUG_UART_INDEX, "Satellites: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;

        case 9: // 海拔高度
            uart_write_string(DEBUG_UART_INDEX, "Altitude: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;
        }

        token = strtok(NULL, ",");
        field_index++;
    }
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     解析GNRMC语句
// 参数说明     *data           GNRMC语句数据
// 返回参数     void
// 使用示例     GP10_ParseGNRMC(data);
// 备注信息     解析GNRMC推荐最小定位信息语句
//-------------------------------------------------------------------------------------------------------------------
void GP10_ParseGNRMC(char *data)
{
    char *token;
    char data_copy[128];
    uint8 field_index = 0;

    // 复制数据避免修改原始数据
    strcpy(data_copy, data);

    // 使用逗号分隔符解析字段
    token = strtok(data_copy, ",");

    while (token != NULL)
    {
        switch (field_index)
        {
        case 1: // UTC时间
            uart_write_string(DEBUG_UART_INDEX, "UTC Time: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;

        case 2: // 定位状态
            uart_write_string(DEBUG_UART_INDEX, "Status: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;

        case 3: // 纬度
            uart_write_string(DEBUG_UART_INDEX, "Latitude: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;

        case 4: // 纬度方向
            uart_write_string(DEBUG_UART_INDEX, "Lat Direction: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;

        case 5: // 经度
            uart_write_string(DEBUG_UART_INDEX, "Longitude: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;

        case 6: // 经度方向
            uart_write_string(DEBUG_UART_INDEX, "Lon Direction: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;

        case 7: // 地面速度
            uart_write_string(DEBUG_UART_INDEX, "Speed: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;

        case 8: // 地面航向
            uart_write_string(DEBUG_UART_INDEX, "Course: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;

        case 9: // UTC日期
            uart_write_string(DEBUG_UART_INDEX, "UTC Date: ");
            uart_write_string(DEBUG_UART_INDEX, token);
            uart_write_string(DEBUG_UART_INDEX, "\r\n");
            break;
        }

        token = strtok(NULL, ",");
        field_index++;
    }
}