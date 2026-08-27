#include "beep.h"

uint8 BEEP_COUNT = 0;       // 蜂鸣器次数
uint8 BEEP_TIME = 0;        // 蜂鸣器时间
uint8 BEEP_REMAIN_TIME = 0; // 蜂鸣器剩余时间
uint8 BEEP_STATE = 0;       // 蜂鸣器状态：0-关闭，1-开启

/**
 * @brief  初始化蜂鸣器相关引脚
 *
 * @details
 * 该函数用于初始化蜂鸣器所使用的GPIO引脚，包括以下配置：
 * - 将BEEP_PIN设置为推挽输出模式
 * - 初始输出电平设置为低电平
 * - 初始化完成后关闭蜂鸣器
 *
 * @note   该函数在系统初始化时调用，用于确保蜂鸣器处于正确的初始状态
 *
 * @param  void    无参数
 * @return void    无返回值
 */
void beep_init(void)
{
    gpio_init(BEEP_PIN, GPO, GPIO_LOW, GPO_PUSH_PULL); // 初始化BEEP引脚为输出
    BEEP_OFF;                                          // 关闭蜂鸣器
}

// 蜂鸣器任务处理函数
/**
 * @brief 蜂鸣器控制任务函数
 *
 * 该函数用于控制蜂鸣器的发声。通过BEEP_COUNT和BEEP_TIME参数来控制
 * 蜂鸣器的发声次数和每次鸣叫的持续时间。该函数假设每50ms被调用一次。
 *
 * @note 函数内部使用了以下宏定义：
 *       - BEEP_COUNT: 蜂鸣器需要发声的次数
 *       - BEEP_ON: 打开蜂鸣器的宏
 *       - BEEP_OFF: 关闭蜂鸣器的宏
 *       - BEEP_TIME: 蜂鸣器发声的持续时间（单位：ms）
 *
 * @details 工作流程：
 *          1. 检查BEEP_COUNT是否大于0
 *          2. 如果大于0，根据BEEP_STATE决定开启或关闭蜂鸣器
 *          3. 在响和不响之间交替，每次持续BEEP_TIME时间
 */
void beep_task(void)
{
    if (BEEP_COUNT > 0)
    {
        // 如果是第一次运行，初始化状态
        if (BEEP_REMAIN_TIME == 0)
        {
            BEEP_REMAIN_TIME = BEEP_TIME;
            BEEP_STATE = 1; // 开始时先响
            BEEP_ON;
        }

        BEEP_REMAIN_TIME -= 50; // 假设beep_task每50ms调用一次

        // 时间到了，切换状态
        if (BEEP_REMAIN_TIME <= 0)
        {
            if (BEEP_STATE == 1)
            {
                // 从响切换到不响
                BEEP_OFF;
                BEEP_STATE = 0;
                BEEP_REMAIN_TIME = BEEP_TIME; // 保持相同的时间关闭
            }
            else
            {
                // 从不响切换到响
                BEEP_ON;
                BEEP_STATE = 1;
                BEEP_REMAIN_TIME = BEEP_TIME; // 保持相同的时间响
                BEEP_COUNT--;                 // 完成一个完整的响-停周期

                // 如果次数用完了，确保蜂鸣器关闭
                if (BEEP_COUNT == 0)
                {
                    BEEP_OFF;
                }
            }
        }
    }
}

// 设置蜂鸣器参数
/**
 * @brief 设置蜂鸣器鸣叫参数
 *
 * @param count 蜂鸣器鸣叫次数
 * @param time_ms 每次鸣叫持续时间（毫秒）
 * @note 此函数用于配置蜂鸣器的鸣叫次数和每次鸣叫的持续时间
 */
void beep_set(uint8 count, uint16 time_ms)
{
    BEEP_COUNT = count;   // 设置蜂鸣器次数
    BEEP_TIME = time_ms;  // 设置蜂鸣器时间
    BEEP_REMAIN_TIME = 0; // 重置剩余时间
    BEEP_STATE = 0;       // 重置蜂鸣器状态
}