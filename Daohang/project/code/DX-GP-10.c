#include "DX-GP-10.h"
#include "zf_common_headfile.h"

gnrmc_data_struct gnrmc_data; // 存储GNRMC语句解析结果的结构体

static uint8 GP10_uart_data = 0;   // 接收数据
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
// 函数简介     DX-GP-10模块 串口中断回调函数
// 参数说明     void
// 返回参数     void
// 使用示例     GP10_uart_callback();
// 备注信息     该函数在 ISR 文件 串口中断程序被调用
//-------------------------------------------------------------------------------------------------------------------
void GP10_uart_callback(void)
{
    static uint8 rmc_check_buffer[6]; // 用于检查是否为RMC语句的缓冲区
    static uint32 check_index = 0;    // 检查缓冲区索引
    static uint8 is_rmc_sentence = 0; // 是否为RMC语句标志
    static uint8 field_index = 0;     // 字段索引
    static uint8 field_pos = 0;       // 当前字段位置
    static char field_buffer[32];     // 字段缓冲区

    if (uart_query_byte(GP10_UART_INDEX, &GP10_uart_data)) // 读取到一个数据
    {
        // 如果收到'$'字符，表示新语句开始
        if (GP10_uart_data == '$')
        {
            // printf("$--ok\r\n");
            check_index = 0;                                  // 重置检查索引
            rmc_check_buffer[check_index++] = GP10_uart_data; // 存储'$'字符
            is_rmc_sentence = 0;                              // 重置RMC语句标志
            field_index = 0;                                  // 重置字段索引
            field_pos = 0;                                    // 重置字段位置
        }
        else if (check_index > 0 && check_index < 6) // 还在检查语句类型阶段
        {
            // 存储接下来的字符用于判断语句类型
            rmc_check_buffer[check_index++] = GP10_uart_data;

            // 检查是否为GNRMC语句
            if (check_index == 6)
            {
                if (strncmp((char *)rmc_check_buffer, "$GNRMC", 6) == 0)
                {
                    is_rmc_sentence = 1; // 标记为RMC语句
                }
                else
                {
                    is_rmc_sentence = 0; // 标记为非RMC语句
                }
            }
        }
        else if (check_index >= 6) // 已完成语句类型判断
        {
            // 如果是RMC语句，则直接解析并存储到结构体中
            if (is_rmc_sentence)
            {
                // 处理字段分隔符
                if (GP10_uart_data == ',' || GP10_uart_data == '*')
                {
                    // 字段结束，处理当前字段数据
                    field_buffer[field_pos] = '\0'; // 添加字符串结束符

                    // 根据字段索引存储数据到对应结构体成员
                    switch (field_index)
                    {
                    case 1: // UTC时间
                        strncpy(gnrmc_data.UTC_Time, field_buffer, sizeof(gnrmc_data.UTC_Time) - 1);
                        gnrmc_data.UTC_Time[sizeof(gnrmc_data.UTC_Time) - 1] = '\0';
                        break;

                    case 2: // 定位状态
                        strncpy(gnrmc_data.Status, field_buffer, sizeof(gnrmc_data.Status) - 1);
                        gnrmc_data.Status[sizeof(gnrmc_data.Status) - 1] = '\0';
                        break;

                    case 3: // 纬度
                        gnrmc_data.Latitude = atof(field_buffer);
                        break;

                    case 4: // 纬度方向
                        strncpy(gnrmc_data.Lat_Direction, field_buffer, sizeof(gnrmc_data.Lat_Direction) - 1);
                        gnrmc_data.Lat_Direction[sizeof(gnrmc_data.Lat_Direction) - 1] = '\0';
                        break;

                    case 5: // 经度
                        gnrmc_data.Longitude = atof(field_buffer);
                        break;

                    case 6: // 经度方向
                        strncpy(gnrmc_data.Lon_Direction, field_buffer, sizeof(gnrmc_data.Lon_Direction) - 1);
                        gnrmc_data.Lon_Direction[sizeof(gnrmc_data.Lon_Direction) - 1] = '\0';
                        break;

                    case 7: // 地面速度
                        gnrmc_data.Speed = atof(field_buffer);
                        break;

                    case 8: // 地面航向
                        gnrmc_data.Course = atof(field_buffer);
                        break;

                    case 9: // UTC日期
                        strncpy(gnrmc_data.Date, field_buffer, sizeof(gnrmc_data.Date) - 1);
                        gnrmc_data.Date[sizeof(gnrmc_data.Date) - 1] = '\0';
                        break;

                    case 10: // 磁偏角
                        gnrmc_data.MV = atof(field_buffer);
                        break;

                    case 11: // 磁偏角方向
                        strncpy(gnrmc_data.MVE, field_buffer, sizeof(gnrmc_data.MVE) - 1);
                        gnrmc_data.MVE[sizeof(gnrmc_data.MVE) - 1] = '\0';
                        break;

                    case 12: // 模式指示
                        strncpy(gnrmc_data.Mode, field_buffer, sizeof(gnrmc_data.Mode) - 1);
                        gnrmc_data.Mode[sizeof(gnrmc_data.Mode) - 1] = '\0';
                        break;
                    }

                    // 重置字段位置和缓冲区
                    field_pos = 0;
                    field_index++;
                }
                else if (GP10_uart_data != '\r' && GP10_uart_data != '\n')
                {
                    // 存储字符到字段缓冲区
                    if (field_pos < sizeof(field_buffer) - 1)
                    {
                        field_buffer[field_pos++] = GP10_uart_data;
                    }
                }
            }

            // 如果是换行符，表示语句结束
            if (GP10_uart_data == '\n')
            {
                // printf("over\r\n");
                if (is_rmc_sentence)
                {
                    GP10_uart_flag = 1; // 设置接收完成标志
                }
                check_index = 0; // 重置检查索引
            }
        }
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
    uart_init(GP10_UART_INDEX, GP10_UART_BUAD_RATE, GP10_UART_TX_PIN, GP10_UART_RX_PIN);
    uart_set_interrupt_config(GP10_UART_INDEX, UART_INTERRUPT_CONFIG_RX_ENABLE); // 使能接收中断
    // 串口发送初始命令
    // uart_write_string(GP10_UART_INDEX, "$PCAS03,0,0,0,0,1,0,0,0,0,0,,,0,0*03\r\n");
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     DX-GP-10模块 数据处理
// 参数说明     void
// 返回参数     void
// 使用示例     GP10_DataDisplay();
// 备注信息
//-------------------------------------------------------------------------------------------------------------------
void GP10_DataDisplay(void)
{
    // 检查是否有新的GNRMC数据
    if (GP10_uart_flag == 1)
    {
        // 清除标志位
        GP10_uart_flag = 0;
        ////////////////////////////////////////////////////////////////////////////////////////////
        // 屏幕显示GNRMC数据
        printf("GNRMC--ok\r\n");

        tft180_clear(); // 清屏
        tft180_show_string(0, 5, "GNRMC:"); // 显示GNRMC数据
         tft180_show_string(50, 5, gnrmc_data.Status);//显示状态
        tft180_show_string(0, 15, "UTCTime: ");
        tft180_show_string(50, 15, gnrmc_data.UTC_Time);

        char temp_str[16];
        sprintf(temp_str, "%.5f", gnrmc_data.Latitude);
        tft180_show_string(20, 25, gnrmc_data.Lat_Direction);//显示南北纬
        tft180_show_string(50, 25, temp_str);//显示纬度

        sprintf(temp_str, "%.5f", gnrmc_data.Longitude);//显示经度
        tft180_show_string(20, 35, gnrmc_data.Lon_Direction);//显示东西经
        tft180_show_string(50, 35, temp_str);//显示经度

        sprintf(temp_str, "%.2f", gnrmc_data.Speed);//显示速度
        tft180_show_string(0, 45, "Speed: ");
        tft180_show_string(50, 45, temp_str);

        sprintf(temp_str, "%.2f", gnrmc_data.Course);//显示航向
        tft180_show_string(0, 55, "Course: ");
        tft180_show_string(50, 55, temp_str);

        sprintf(temp_str, "%s", gnrmc_data.Date);//显示日期
        tft180_show_string(0, 65, "Date: ");
        tft180_show_string(50, 65, temp_str);
        //////////////////////////////////////////////////////////////////////////////////////////
        // // 直接打印GNRMC数据结构体中的数据
        // uart_write_string(DEBUG_UART_INDEX, "GNRMC Data:\r\n");
        // uart_write_string(DEBUG_UART_INDEX, "UTC Time: ");
        // uart_write_string(DEBUG_UART_INDEX, gnrmc_data.UTC_Time);
        // uart_write_string(DEBUG_UART_INDEX, "\r\n");

        // uart_write_string(DEBUG_UART_INDEX, "Status: ");
        // uart_write_string(DEBUG_UART_INDEX, gnrmc_data.Status);
        // uart_write_string(DEBUG_UART_INDEX, "\r\n");

        // uart_write_string(DEBUG_UART_INDEX, "Latitude: ");
        // char lat_str[32];
        // sprintf(lat_str, "%.5f", gnrmc_data.Latitude);
        // uart_write_string(DEBUG_UART_INDEX, lat_str);
        // uart_write_string(DEBUG_UART_INDEX, " ");
        // uart_write_string(DEBUG_UART_INDEX, gnrmc_data.Lat_Direction);
        // uart_write_string(DEBUG_UART_INDEX, "\r\n");

        // uart_write_string(DEBUG_UART_INDEX, "Longitude: ");
        // char lon_str[32];
        // sprintf(lon_str, "%.5f", gnrmc_data.Longitude);
        // uart_write_string(DEBUG_UART_INDEX, lon_str);
        // uart_write_string(DEBUG_UART_INDEX, " ");
        // uart_write_string(DEBUG_UART_INDEX, gnrmc_data.Lon_Direction);
        // uart_write_string(DEBUG_UART_INDEX, "\r\n");

        // uart_write_string(DEBUG_UART_INDEX, "Speed: ");
        // char speed_str[32];
        // sprintf(speed_str, "%.2f", gnrmc_data.Speed);
        // uart_write_string(DEBUG_UART_INDEX, speed_str);
        // uart_write_string(DEBUG_UART_INDEX, "\r\n");

        // uart_write_string(DEBUG_UART_INDEX, "Course: ");
        // char course_str[32];
        // sprintf(course_str, "%.2f", gnrmc_data.Course);
        // uart_write_string(DEBUG_UART_INDEX, course_str);
        // uart_write_string(DEBUG_UART_INDEX, "\r\n");

        // uart_write_string(DEBUG_UART_INDEX, "Date: ");
        // uart_write_string(DEBUG_UART_INDEX, gnrmc_data.Date);
        // uart_write_string(DEBUG_UART_INDEX, "\r\n");

        // uart_write_string(DEBUG_UART_INDEX, "------------------------\r\n");
    }
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     NMEA协议解析
// 参数说明     *data           NMEA数据
// 参数说明     len             数据长度
// 返回参数     void
// 使用示例     GP10_ParseNMEA(data, len);
// 备注信息     解析NMEA语句，只处理$GNRMC开头的语句
//-------------------------------------------------------------------------------------------------------------------
void GP10_ParseNMEA(char *data, uint32 len)
{
    // uint32 pos = 0;

    // // 循环处理所有NMEA语句
    // while (pos < len)
    // {
    //     // 查找NMEA语句起始符$
    //     char *sentence_start = NULL;
    //     for (; pos < len; pos++)
    //     {
    //         if (data[pos] == '$')
    //         {
    //             sentence_start = &data[pos];
    //             break;
    //         }
    //     }

    //     if (sentence_start == NULL)
    //     {
    //         break; // 没有找到更多语句
    //     }

    //     // 检查是否为GNRMC语句，如果不是则直接跳过
    //     if (strncmp(sentence_start, "$GNRMC", 6) != 0)
    //     {
    //         // 查找语句结束符（\n）
    //         char *sentence_end = strchr(sentence_start, '\n');
    //         if (sentence_end != NULL)
    //         {
    //             // 移动到下一个语句（跳过结束符）
    //             pos = sentence_end - data + 1;
    //             continue;
    //         }
    //         else
    //         {
    //             break; // 没有找到结束符
    //         }
    //     }

    //     // 处理GNRMC语句
    //     // 查找语句结束符（\n）
    //     char *sentence_end = strchr(sentence_start, '\n');
    //     if (sentence_end != NULL)
    //     {
    //         // 提取完整语句（不包括结束符）
    //         uint32 sentence_len = sentence_end - sentence_start;
    //         if (sentence_len < 128 && sentence_len > 0) // 确保长度合理
    //         {
    //             char sentence[128];
    //             memcpy(sentence, sentence_start, sentence_len);
    //             sentence[sentence_len] = '\0';

    //             // 解析GNRMC语句
    //             uart_write_string(DEBUG_UART_INDEX, "GNRMC: ");
    //             GP10_ParseGNRMC(sentence);
    //         }

    //         // 移动到下一个语句（跳过结束符）
    //         pos = sentence_end - data + 1;
    //     }
    //     else
    //     {
    //         break; // 没有找到结束符
    //     //     }
    //     // }
    // }

    // {
    //     char *token;
    //     char data_copy[128];
    //     uint8 field_index = 0;

    //     // 复制数据避免修改原始数据
    //     strcpy(data_copy, data);

    //     // 使用逗号分隔符解析字段
    //     token = strtok(data_copy, ",");

    //     while (token != NULL)
    //     {
    //         switch (field_index)
    //         {
    //         case 3: // 可见卫星总数
    //             uart_write_string(DEBUG_UART_INDEX, "Satellites in view: ");
    //             uart_write_string(DEBUG_UART_INDEX, token);
    //             uart_write_string(DEBUG_UART_INDEX, "\r\n");
    //             break;
    //         }

    //         token = strtok(NULL, ",");
    //         field_index++;
    //     }
}