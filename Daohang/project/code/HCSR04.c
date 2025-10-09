#include "user_code.h"
#include "zf_common_headfile.h"
#include "HCSR04.h"

// 全局变量，用于存储Echo高电平时间
volatile uint16 HCSR04_Time = 0;
uint16 HCSR04_Distance = 0; // 存储测量得到的距离值，单位为厘米

void HCSR04_Init(void)
{
    gpio_init(HCSR04_Trig_Pin, GPO, GPIO_LOW, GPO_PUSH_PULL); // 初始化为低电平的推挽输出
    gpio_init(HCSR04_Echo_Pin, GPI, GPIO_HIGH, GPI_PULL_UP);  // 下拉输入模式
}

void HCSR04_Start(void)
{
    // 发送 HCSR04_Trig_Pin 脉冲
    gpio_high(HCSR04_Trig_Pin); // 置高
    system_delay_us(15);        // 等待 15 微秒
    gpio_low(HCSR04_Trig_Pin);  // 置低

    // 重置计时变量
    HCSR04_Time = 0;
    // 启动定时器计时 HCSR04_Echo_Pin 信号（使用TIM_G12定时器）
    timer_start(TIM_G12);
}

void HCSR04_GetDistance(void)
{

    HCSR04_Start();       // 发射超声波，并开始计时
    user_delay_ms(100); // 等待一次测距周期完成
    timer_stop(TIM_G12);  // 测距完成后关闭定时器

    if (HCSR04_Time > 235)
    {
        HCSR04_Time = 0; // 测4米约需23.5ms，要是大于4米就返回4米
    }

    // 计算距离：
    // Time * 0.0001s 为 HCSR04_Echo_Pin 高电平总时间（单位：秒）
    // 声速约340m/s → 34000cm/s
    // 往返时间，实际距离 = (time_sec * 34000) / 2
    HCSR04_Distance = ((HCSR04_Time * 0.0001f) * 34000) / 2;
}