/*********************************************************************************************************************
 * MSPM0G3507 Opensource Library 即（MSPM0G3507 开源库）是一个基于官方 SDK 接口的第三方开源库
 * Copyright (c) 2022 SEEKFREE 逐飞科技
 *
 * 本文件是 MSPM0G3507 开源库的一部分
 *
 * MSPM0G3507 开源库 是免费软件
 * 您可以根据自由软件基金会发布的 GPL（GNU General Public License，即 GNU通用公共许可证）的条款
 * 即 GPL 的第3版（即 GPL3.0）或（您选择的）任何后来的版本，重新发布和/或修改它
 *
 * 本开源库的发布是希望它能发挥作用，但并未对其作任何的保证
 * 甚至没有隐含的适销性或适合特定用途的保证
 * 更多细节请参见 GPL
 *
 * 您应该在收到本开源库的同时收到一份 GPL 的副本
 * 如果没有，请参阅<https://www.gnu.org/licenses/>
 *
 * 额外注明：
 * 本开源库使用 GPL3.0 开源许可证协议 以上许可申明为译文版本
 * 许可申明英文版在 libraries/doc 文件夹下的 GPL3_permission_statement.txt 文件中
 * 许可证副本在 libraries 文件夹下 即该文件夹下的 LICENSE 文件
 * 欢迎各位使用并传播本程序 但修改内容时必须保留逐飞科技的版权声明（即本声明）
 *
 * 文件名称          mian
 * 公司名称          成都逐飞科技有限公司
 * 版本信息          查看 libraries/doc 文件夹内 version 文件 版本说明
 * 开发环境          MDK 5.37
 * 适用平台          MSPM0G3507
 * 店铺链接          https://seekfree.taobao.com/
 ********************************************************************************************************************/

#include "zf_common_headfile.h"
#include "user_code.h"

// **************************** 备注 ****************************
// 在startup_mspm0g350x_uvision.s的第43与54行将堆栈大小由0x00000400改为0x00001000
// 在zf_device_tft180.h中修改了引脚定义

// **************************** 代码区域 ****************************

#define LED (B22) // 板载LED
int temp = -1;

void user_init(void)
{
    printf("user_init\r\n");                   // 用户代码初始化
    pit_ms_init(PIT_TIM_G0, 50, NULL, NULL);   // 编码器计数定时器初始化,暂定50ms
    pit_ms_init(PIT_TIM_G7, 50, NULL, NULL);   // 50ms定时任务
    pit_us_init(PIT_TIM_G12, 100, NULL, NULL); // 超声波定时器初始化,100us中断一次

    interrupt_set_priority(TIMG0_INT_IRQn, 0);  // 设置PITG0优先级
    interrupt_set_priority(TIMG7_INT_IRQn, 1);  // 设置PITG7优先级
    interrupt_set_priority(TIMG12_INT_IRQn, 2); // 设置PITG12优先级

    gpio_init(LED, GPO, GPIO_HIGH, GPO_PUSH_PULL); // 初始化LED引脚为输出

    openmv_uart_init(); // 初始化OpenMV通信
    tft180_init();      // TFT 初始化
    TB6612_init();      // 电机驱动初始化

    GP10_Init(); // 初始化DX-GP-10
    beep_init(); // 蜂鸣器初始化
                 // HCSR04_Init(); // 超声波初始化
    printf("Hello!!!\r\n");
    gpio_set_level(LED, 1); // 切换LED状态
    ps2_init();             // PS2手柄初始化
    user_delay_ms(1000);    // 等待手柄初始化完成
    ps2_set_init();         // 配置手柄为模拟模式
    user_delay_ms(500);     // 等待手柄初始化完成
    gpio_toggle_level(LED); // 切换LED状态

    servo_init();        // 舵机初始化
    asr_protocol_init(); // 语音模块初始化

    user_delay_ms(100);
    printf("Hello MSPM0G3507!!!\r\n");
    beep_set(2, 200); // 短鸣响
}
void TEST(void)
{

    // // // temp += 50;
    // servo_set_duty(SERVO2, temp); // 设置舵机到中间位置
    // servo_set_duty(SERVO2, 750); // 设置舵机到中间位置

    // servo_set_angle(SERVO1, 90); // 设置舵机到中间位置
    // user_delay_ms(2000);

    // servo_set_angle(SERVO2, 180); // 设置舵机到中间位置
    // user_delay_ms(2000);
    // servo_set_angle(SERVO2,10); // 设置舵机到中间位置
    // user_delay_ms(2000);
    // Motor_Out(5000, 5000); // 电机输出
    // user_delay_ms(2000);
    // Motor_Out(0, 0); // 电机输出
    // user_delay_ms(2000);
    // Motor_Out(-5000, -5000); // 电机输出
    // user_delay_ms(2000);
    // Motor_Out(0, 0); // 电机输出
    // user_delay_ms(2000);

    // openmv_print_target_info(&target_info);
    openmv_track(openmv_track_color); // 获取目标信息
    printf("Color: %d, X: %d, Y: %d, Distance: %d cm\n",
           target_info.color, target_info.x_pos, target_info.y_pos, target_info.dist_cm);
}

int main(void)
{
    clock_init(SYSTEM_CLOCK_80M); // 时钟配置及系统初始化<务必保留>
    debug_init();                 // 调试串口信息初始化
    user_init();                  // 用户代码初始化
    // gpio_set_level(LED, GPIO_LOW);

    user_delay_ms(500);
    Static_Display(); // 静态文本显示
    while (true)
    {
        Data_Display();       // 实时数据刷新显示
        HCSR04_GetDistance(); // 获取超声波距离

        // ps2_get_data(); // 获取PS2手柄数据到全局变量  uint8 PS2_LX, PS2_LY, PS2_RX, PS2_RY, PS2_KEY;

        user_delay_ms(50);

        TEST();
        //  servo_scan(); // 舵机扫描
        //  servo_zhua(); // 抓取动作

        gpio_toggle_level(LED); // 心跳灯

        HCSR04_GetDistance(); // 获取超声波距离

        if (PS2_SERVO_FLAG == 1 & PS2_START_FLAG == 1)
        {
            servo_scan(); // 舵机扫描
            PS2_SERVO_FLAG = 0;
        }
        else if (PS2_SERVO_FLAG == 2 & PS2_START_FLAG == 1)
        {
            servo_zhua(); // 机械臂动作
            PS2_SERVO_FLAG = 0;
        }

        if (temp != target_info.color)
        {
            temp = target_info.color;
            asr_speak_color(temp); // 语音模块识别颜色

            printf("target color change:%d\r\n", temp);
        }

        // else if (PS2_SERVO_FLAG == 3 & PS2_START_FLAG == 1)
        // {
        //     servo_zhuaqv(); // 抓取动作
        //     PS2_SERVO_FLAG = 0;
        // }
        // if (PS2_Navigation_FLAG)
        // {
        //     GP10_Navigation(30.0000000, 120.0000000); // 导航（示例坐标，替换为实际航点）
        // }
    }
}
