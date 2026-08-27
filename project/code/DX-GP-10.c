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
    uart_write_string(GP10_UART_INDEX, "$PCAS03,0,0,0,0,1,0,0,0,0,0,,,0,0*03\r\n");
}

//-----------------------------------------------------------------------------------------------------------------
// 函数简介     导航任务
// 参数说明     target_lat      目标纬度
// 参数说明     target_lon      目标经度
// 返回参数     uint8           导航状态：0-未到达，1-已到达
// 使用示例     GP10_Navigation(399042, 1164074); // 北京天安门附近坐标
// 备注信息     导航功能，根据目标经纬度自动控制电机到达指定位置
//-----------------------------------------------------------------------------------------------------------------

// 地球半径（单位：米）
#define EARTH_RADIUS 6371000.0f
// 到达目标点的距离阈值（单位：米）
#define DISTANCE_THRESHOLD 1.0f
// 航向角误差阈值（单位：度）
#define HEADING_THRESHOLD 5.0f
// 基础速度
#define BASE_SPEED 3000
// PID参数
#define KP 15.0f
#define KI 0.0f
#define KD 5.0f

// 将GPS坐标转换为弧度
float deg2rad(float deg)
{
    return deg * 3.1415926f / 180.0f;
}

// 计算两点之间的距离（单位：米）
float calculate_distance(float lat1, float lon1, float lat2, float lon2)
{
    // 将GPS格式的坐标（ddmm.mmmm）转换为十进制度
    float lat1_deg = (int)(lat1 / 100);
    float lat1_min = lat1 - lat1_deg * 100;
    float lat1_decimal = lat1_deg + lat1_min / 60.0f;

    float lon1_deg = (int)(lon1 / 100);
    float lon1_min = lon1 - lon1_deg * 100;
    float lon1_decimal = lon1_deg + lon1_min / 60.0f;

    float lat2_deg = (int)(lat2 / 100);
    float lat2_min = lat2 - lat2_deg * 100;
    float lat2_decimal = lat2_deg + lat2_min / 60.0f;

    float lon2_deg = (int)(lon2 / 100);
    float lon2_min = lon2 - lon2_deg * 100;
    float lon2_decimal = lon2_deg + lon2_min / 60.0f;

    // 转换为弧度
    float rad_lat1 = deg2rad(lat1_decimal);
    float rad_lon1 = deg2rad(lon1_decimal);
    float rad_lat2 = deg2rad(lat2_decimal);
    float rad_lon2 = deg2rad(lon2_decimal);

    // 计算差值
    float dlat = rad_lat2 - rad_lat1;
    float dlon = rad_lon2 - rad_lon1;

    // Haversine公式
    float a = sin(dlat / 2) * sin(dlat / 2) +
              cos(rad_lat1) * cos(rad_lat2) *
                  sin(dlon / 2) * sin(dlon / 2);
    float c = 2 * atan2(sqrt(a), sqrt(1 - a));
    float distance = EARTH_RADIUS * c;

    return distance;
}

// 计算从当前位置到目标位置的航向角（单位：度）
float calculate_bearing(float lat1, float lon1, float lat2, float lon2)
{
    // 将GPS格式的坐标（ddmm.mmmm）转换为十进制度
    float lat1_deg = (int)(lat1 / 100);
    float lat1_min = lat1 - lat1_deg * 100;
    float lat1_decimal = lat1_deg + lat1_min / 60.0f;

    float lon1_deg = (int)(lon1 / 100);
    float lon1_min = lon1 - lon1_deg * 100;
    float lon1_decimal = lon1_deg + lon1_min / 60.0f;

    float lat2_deg = (int)(lat2 / 100);
    float lat2_min = lat2 - lat2_deg * 100;
    float lat2_decimal = lat2_deg + lat2_min / 60.0f;

    float lon2_deg = (int)(lon2 / 100);
    float lon2_min = lon2 - lon2_deg * 100;
    float lon2_decimal = lon2_deg + lon2_min / 60.0f;

    // 转换为弧度
    float rad_lat1 = deg2rad(lat1_decimal);
    float rad_lon1 = deg2rad(lon1_decimal);
    float rad_lat2 = deg2rad(lat2_decimal);
    float rad_lon2 = deg2rad(lon2_decimal);

    // 计算差值
    float dlon = rad_lon2 - rad_lon1;

    // 计算初始方位角
    float y = sin(dlon) * cos(rad_lat2);
    float x = cos(rad_lat1) * sin(rad_lat2) - sin(rad_lat1) * cos(rad_lat2) * cos(dlon);
    float bearing = atan2(y, x) * 180.0f / 3.1415926f;

    // 将方位角调整到0-360度范围
    if (bearing < 0)
    {
        bearing += 360.0f;
    }

    return bearing;
}

/**
 * @brief GP10导航控制函数，实现基于GPS的自主导航功能
 *
 * 该函数通过GPS数据进行位置定位和航向控制，使用PID算法调整电机转速，
 * 实现从当前位置到目标位置的自主导航。包含GPS数据有效性检查、
 * 距离计算、航向角计算、PID控制和电机速度控制等功能。
 *
 * @param target_lat 目标点纬度（单位：度）
 * @param target_lon 目标点经度（单位：度）
 * @return uint8_t 返回值说明：
 *                 - 0：正在导航中，未到达目标点
 *                 - 1：已到达目标点
 *
 * @note 使用全局变量：
 *       - GP10_uart_flag：GPS数据有效标志
 *       - gnrmc_data：GPS数据结构体，包含位置、航向等信息
 *       - DISTANCE_THRESHOLD：到达目标点的距离阈值
 *       - KP, KI, KD：PID控制参数
 *       - BASE_SPEED：电机基础速度
 */

// 测试航点示例（ddmm.mmmmm 格式，替换为实际场地坐标）：
// A N3000.00000      E12000.00000
// B N3000.00200      E12000.00200
// C N3000.00100      E12000.00400


uint8 GP10_Navigation(float target_lat, float target_lon)
{
    static float last_error = 0;
    static float integral = 0;

    // 检查GPS数据是否有效
    if (GP10_uart_flag == 0 || strcmp(gnrmc_data.Status, "A") != 0)
    {
        // GPS数据无效，停止电机
        TB6612_stop();
        return 0;
    }

    // 获取当前位置
    float current_lat = gnrmc_data.Latitude;
    float current_lon = gnrmc_data.Longitude;
    float current_heading = gnrmc_data.Course;

    // 确保经纬度方向正确（北纬和东经为正）
    if (strcmp(gnrmc_data.Lat_Direction, "S") == 0)
    {
        current_lat = -current_lat;
    }
    if (strcmp(gnrmc_data.Lon_Direction, "W") == 0)
    {
        current_lon = -current_lon;
    }

    // 计算到目标点的距离
    float distance = calculate_distance(current_lat, current_lon, target_lat, target_lon);

    // 检查是否到达目标点
    if (distance <= DISTANCE_THRESHOLD)
    {
        // 到达目标，停止电机
        TB6612_stop();
        return 1; // 返回1表示已到达
    }

    // 计算目标航向角
    float target_heading = calculate_bearing(current_lat, current_lon, target_lat, target_lon);

    // 计算航向角误差（考虑360度环绕）
    float heading_error = target_heading - current_heading;
    if (heading_error > 180.0f)
    {
        heading_error -= 360.0f;
    }
    else if (heading_error < -180.0f)
    {
        heading_error += 360.0f;
    }

    // 使用PID控制计算转向修正量
    integral += heading_error;
    float derivative = heading_error - last_error;
    float pid_output = KP * heading_error + KI * integral + KD * derivative;
    last_error = heading_error;

    // 根据距离动态调整基础速度
    float speed_factor = 1.0f;
    if (distance < 50.0f)
    { // 距离小于50米时减速
        speed_factor = distance / 50.0f;
    }
    int base_speed = (int)(BASE_SPEED * speed_factor);

    // 计算左右电机PWM值
    int left_pwm = base_speed + (int)pid_output;
    int right_pwm = base_speed - (int)pid_output;

    // 限制PWM值范围
    if (left_pwm > 10000)
        left_pwm = 10000;
    if (left_pwm < -10000)
        left_pwm = -10000;
    if (right_pwm > 10000)
        right_pwm = 10000;
    if (right_pwm < -10000)
        right_pwm = -10000;

    // 输出到电机
    Motor_Out(left_pwm, right_pwm);

    // 返回0表示未到达
    return 0;
}
