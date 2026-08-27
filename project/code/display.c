#include "zf_common_headfile.h"
#include "display.h"
/**
 * @brief 在TFT显示屏上显示静态文本信息
 * 整个周期调用一次即可，节约资源
 */
void Static_Display(void)
{
    tft180_set_color(RGB565_BLUE, RGB565_GRAY); // 设置前景色和背景色
    tft180_show_string(0, 5, "GNRMC:");         // 显示GNRMC数据
    tft180_show_string(0, 15, "UTCTime: ");
    tft180_show_string(0, 45, "Speed: ");
    tft180_show_string(0, 55, "Course: ");
    tft180_show_string(0, 65, "Date: ");

    // PS2数据显示
    tft180_set_color(RGB565_BLUE, RGB565_GRAY); // 设置前景色和背景色
    tft180_show_string(0, 75, "PS2_KEY:");
    tft180_show_string(0, 85, "LX:");
    tft180_show_string(60, 85, "LY:");
    tft180_show_string(0, 95, "RX:");
    tft180_show_string(60, 95, "RY:");

    tft180_show_string(0, 105, "HCSR04:");// 显示超声波距离
    tft180_show_string(0, 115, "Color: ");// 显示OpenMV颜色ID
    tft180_show_string(70, 115, "Xpos: ");// 显示OpenMV X坐标
}
/**
 * @brief 在显示屏上显示需要实时刷新的数据
 */
void Data_Display(void)
{

    // printf("GNRMC--ok\r\n");
    // 屏幕显示GNRMC数据
    if (GP10_uart_flag == 1)
    {
        // 清除标志位
        GP10_uart_flag = 0;
        tft180_set_color(RGB565_RED, RGB565_GRAY);    // 设置前景色和背景色
        tft180_show_string(50, 5, gnrmc_data.Status); // 显示状态
        tft180_show_string(50, 15, gnrmc_data.UTC_Time);
        tft180_show_string(20, 25, gnrmc_data.Lat_Direction);  // 显示南北纬
        tft180_show_float(50, 25, gnrmc_data.Latitude, 5, 5);  // 显示纬度
        tft180_show_string(20, 35, gnrmc_data.Lon_Direction);  // 显示东西经
        tft180_show_float(50, 35, gnrmc_data.Longitude, 5, 5); // 显示经度
        tft180_show_float(50, 45, gnrmc_data.Speed, 5, 2);     // 显示速度
        tft180_show_float(50, 55, gnrmc_data.Course, 5, 2);    // 显示航向
        tft180_show_string(50, 65, gnrmc_data.Date);           // 显示日期
    }

    // PS2数据显示
    tft180_set_color(RGB565_PURPLE, RGB565_GRAY); // 设置前景色和背景色
    tft180_show_uint(50, 75, PS2_KEY, 2);// 显示按键值
    tft180_show_uint(70, 75, PS2_START_FLAG, 1);// 显示启动标志
    tft180_show_uint(80, 75, PS2_Navigation_FLAG, 1);// 显示导航标志

    tft180_show_uint(30, 85, PS2_LX, 3);
    tft180_show_uint(80, 85, PS2_LY, 3);
    tft180_show_uint(30, 95, PS2_RX, 3);
    tft180_show_uint(80, 95, PS2_RY, 3);

    tft180_show_uint(50, 105, HCSR04_Distance, 4);// 显示超声波距离

    tft180_show_uint(50, 115, target_info.color, 2);// 显示OpenMV颜色ID
    tft180_show_uint(90, 115, target_info.x_pos, 3);// 显示OpenMV X坐标

}
