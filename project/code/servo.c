#include "servo.h"
#include "zf_common_headfile.h"

// **************************** 代码区域 ****************************

// PWM通道数组
static pwm_channel_enum servo_pwm_map[SERVO_NUM] =
    {
        SERVO_X_PWM, // 舵机1
        SERVO_Y_PWM, // 舵机2
        SERVO_Z_PWM, // 舵机3
        SERVO_W_PWM, // 舵机4
};

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     角度转换为占空比
// 参数说明     angle       角度 0-180
// 返回参数     uint32      占空比值 250-1250
// 使用示例     uint32 duty = servo_angle_to_duty(90);
// 备注信息     舵机角度范围0-180度，对应PWM脉宽0.25ms-1.25ms
//-------------------------------------------------------------------------------------------------------------------
uint32 servo_angle_to_duty(uint16 angle)
{
    uint32 duty;

    // 角度限幅
    if (angle > SERVO_ANGLE_MAX)
        angle = SERVO_ANGLE_MAX;

    // 线性映射：0度->250, 180度->1250
    duty = SERVO_PWM_DUTY_MIN + (uint32)((float)angle * (SERVO_PWM_DUTY_MAX - SERVO_PWM_DUTY_MIN) / SERVO_ANGLE_MAX);

    return duty;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     舵机初始化
// 参数说明     void
// 返回参数     void
// 使用示例     servo_init();
// 备注信息     初始化所有舵机PWM通道，频率50Hz，初始位置90度
//-------------------------------------------------------------------------------------------------------------------
void servo_init(void)
{
    uint8 i;

    // 初始化所有舵机PWM通道
    for (i = 0; i < SERVO_NUM; i++)
    {
        // 初始化PWM，频率50Hz，初始占空比750（90度）
        // pwm_init函数内部会自动调用timer_clock_enable和timer_funciton_check
        pwm_init(servo_pwm_map[0], SERVO_PWM_FREQ, 400);
        PS2_servo1_duty = 400; // 更新舵机1的占空比

        pwm_init(servo_pwm_map[1], SERVO_PWM_FREQ, 600);
        pwm_init(servo_pwm_map[2], SERVO_PWM_FREQ, 600);
        pwm_init(servo_pwm_map[3], SERVO_PWM_FREQ, 800); // 爪子
    }

    // 延时等待舵机稳定
    user_delay_ms(1000);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     设置舵机角度
// 参数说明     servo_n     舵机编号
// 参数说明     angle       角度 0-180
// 返回参数     void
// 使用示例     servo_set_angle(SERVO1, 90);
// 备注信息     舵机角度范围0-180度
//-------------------------------------------------------------------------------------------------------------------
void servo_set_angle(servo_index_enum servo_n, uint16 angle)
{
    uint32 duty;

    // 参数检查
    if (servo_n >= SERVO_NUM)
        return;

    // 角度转换为占空比
    duty = servo_angle_to_duty(angle);

    // 设置PWM占空比
    pwm_set_duty(servo_pwm_map[servo_n], duty);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     直接设置舵机PWM占空比
// 参数说明     servo_n     舵机编号
// 参数说明     duty        占空比 500-2500
// 返回参数     void
// 使用示例     servo_set_duty(SERVO1, 1500);
// 备注信息
//-------------------------------------------------------------------------------------------------------------------
void servo_set_duty(servo_index_enum servo_n, uint32 duty)
{
    // 参数检查
    if (servo_n >= SERVO_NUM)
        return;

    // 占空比限幅
    if (duty < SERVO_PWM_DUTY_MIN)
        duty = SERVO_PWM_DUTY_MIN;
    else if (duty > SERVO_PWM_DUTY_MAX)
        duty = SERVO_PWM_DUTY_MAX;

    // 设置PWM
    pwm_set_duty(servo_pwm_map[servo_n], duty);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     设置舵机到中间位置
// 参数说明     servo_n     舵机编号
// 返回参数     void
// 使用示例     servo_set_middle(SERVO1);
// 备注信息     设置舵机到90度位置
//-------------------------------------------------------------------------------------------------------------------
void servo_set_middle(servo_index_enum servo_n)
{
    servo_set_angle(servo_n, 90);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     设置舵机到最小位置
// 参数说明     servo_n     舵机编号
// 返回参数     void
// 使用示例     servo_set_min(SERVO1);
// 备注信息     设置舵机到0度位置
//-------------------------------------------------------------------------------------------------------------------
void servo_set_min(servo_index_enum servo_n)
{
    servo_set_angle(servo_n, 0);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     设置舵机到最大位置
// 参数说明     servo_n     舵机编号
// 返回参数     void
// 使用示例     servo_set_max(SERVO1);
// 备注信息     设置舵机到180度位置
//-------------------------------------------------------------------------------------------------------------------
static inline float angle_to_duty_f(float angle)
{
    if (angle < 0)
        angle = 0;
    if (angle > 180)
        angle = 180;
    return 250.0f + (angle / 180.0f) * (1250.0f - 250.0f);
}

// 目标扫描
/**
 * @brief 控制舵机进行扫描运动
 *
 * 该函数控制舵机(SERVO1)执行一个特定的扫描运动序列：
 * 1. 从30度递减到0度
 * 2. 从0度递增到60度
 * 3. 从60度递减到25度
 * 每次角度变化后延时30毫秒
 *
 * @note 该函数不接收参数也不返回值
 */
void servo_scan(void)
{
    int w;
    for (w = 30; w > 0; w--)
    {
        servo_set_angle(SERVO1, w);
        user_delay_ms(30);
    }
    for (w = 0; w < 60; w++)
    {
        servo_set_angle(SERVO1, w);
        user_delay_ms(30);
    }
    for (w = 60; w > 25; w--)
    {
        servo_set_angle(SERVO1, w);
        user_delay_ms(30);
    }
}

/**
 * @brief 执行姿态固定动作序列
 *
 * 该函数控制多个舵机按照预定角度和时序进行运动，实现一个固定的姿态动作序列。
 * 具体动作包括：
 * 1. SERVO2从90度转到180度，同时SERVO3从90度转到0度
 * 2. SERVO4从36度转到70度
 * 3. SERVO2从180度转回90度，同时SERVO3从0度转回90度
 * 4. SERVO1从48度转到150度
 * 每个舵机角度调整后都有10ms的延时，各个动作阶段之间有1000ms的延时
 *
 * @note 该函数不接收参数且无返回值
 * @warning 调用前确保相关舵机已正确初始化
 */
void servo_zhua(void)
{
    uint8 i;
    for (i = 90; i < 180; i++) // 机械臂趴下
    {
        servo_set_angle(SERVO2, i);
        user_delay_ms(10);
        // servo_set_angle(SERVO3, 180 - i);//90-->0----小车
        servo_set_angle(SERVO3, i); // 90-->180----小车
        user_delay_ms(10);
    }
    user_delay_ms(1000);

    // 抓取
    // for (i = 20; i < 70; i++)//小车
    // for (i = 90; i < 135; i++) // 大车爪子范围修改
    // {
    //     servo_set_angle(SERVO4, i);
    //     user_delay_ms(10);
    // }
    // user_delay_ms(1000);

    for (i = 180; i > 90; i--) // 机械臂抬起
    {
        servo_set_angle(SERVO2, i);
        user_delay_ms(10);
        // servo_set_angle(SERVO3, 180 - i);//0-->90----小车
        servo_set_angle(SERVO3, i); // 180-->90----小车
        user_delay_ms(10);
    }
    user_delay_ms(1000);

    // for (i = 48; i < 150; i++)//抓取不控制舵机1
    // {
    //     servo_set_angle(SERVO1, i);
    //     user_delay_ms(20);
    // }
    // user_delay_ms(1000);
}

void servo_AutoZhuaqv(void)
{
     servo_set_angle(SERVO4, 90);
     
     uint8 i;
    for (i = 90; i < 180; i++) // 机械臂趴下
    {
        servo_set_angle(SERVO2, i);
        user_delay_ms(10);
        // servo_set_angle(SERVO3, 180 - i);//90-->0----小车
        servo_set_angle(SERVO3, i); // 90-->180----小车
        user_delay_ms(10);
    }
    user_delay_ms(1000);

   // 抓取

   servo_set_angle(SERVO4, 135);
    user_delay_ms(1000);

    for (i = 180; i > 90; i--) // 机械臂抬起
    {
        servo_set_angle(SERVO2, i);
        user_delay_ms(10);
        // servo_set_angle(SERVO3, 180 - i);//0-->90----小车
        servo_set_angle(SERVO3, i); // 180-->90----小车
        user_delay_ms(10);
    }
    user_delay_ms(1000);

}
// 归位
void servo_guiwei(void)
{
    servo_set_duty(SERVO1, 400); // 设置舵机到中间位置
    PS2_servo1_duty = 400;       // 更新舵机1的占空比
    servo_set_duty(SERVO2, 600);
    servo_set_duty(SERVO3, 800);
    servo_set_duty(SERVO4, 800);
}

void servo_zhuaqv(void)
{
    static uint8_t state = 0; // 0表示需要抓取，1表示需要松开
    // uint8 i;

    if (state == 0)
    {
        // 抓取
        servo_set_angle(SERVO4, 135);
        // for (i = 20; i < 70; i++)      // 小车
        // for (i = 90; i < 135; i++) // 大车爪子范围修改
        // {
        //     servo_set_angle(SERVO4, i);
        //     user_delay_ms(10);
        // }

        state = 1; // 下次执行松开
    }
    else
    {
        // 松爪
        servo_set_angle(SERVO4, 90);
        // for (i = 135; i > 90; i--)
        // {
        //     servo_set_angle(SERVO4, i);
        //     user_delay_ms(10);
        // }
    }

    // user_delay_ms(1000);
}

/*
// void draw_sine_wave_float(void)
// {
//     for(int i=0; i<SCREEN_POINTS; i++)
//     {
//         float t = (float)i / (SCREEN_POINTS-1); // 0~1
//         float x_angle = X_SERVO_MIN + (X_SERVO_MAX-X_SERVO_MIN) * t;
//         float y_norm = 0.5f + 0.4f * sinf(2 * 3.1415926f * t);
//         float y_angle = Y_SERVO_MIN + (Y_SERVO_MAX-Y_SERVO_MIN) * y_norm;

//         float x_duty = angle_to_duty_f(x_angle);
//         float y_duty = angle_to_duty_f(y_angle);

//         servo_set_duty(SERVO1, (uint32)x_duty);
//         servo_set_duty(SERVO2, (uint32)y_duty);

//         user_delay_ms(10); // 速度可调
//     }
// }

// // 余弦波
// void draw_cosine_wave_float(void)
// {
//     for(int i=0; i<SCREEN_POINTS; i++)
//     {
//         float t = (float)i / (SCREEN_POINTS-1);
//         float x_angle = X_SERVO_MIN + (X_SERVO_MAX-X_SERVO_MIN) * t;
//         float y_norm = 0.5f + 0.4f * cosf(2 * 3.1415926f * t);
//         float y_angle = Y_SERVO_MIN + (Y_SERVO_MAX-Y_SERVO_MIN) * y_norm;

//         float x_duty = angle_to_duty_f(x_angle);
//         float y_duty = angle_to_duty_f(y_angle);

//         servo_set_duty(SERVO1, (uint32)x_duty);
//         servo_set_duty(SERVO2, (uint32)y_duty);

//         user_delay_ms(10);
//     }
// }

// // 三角波
// void draw_triangle_wave_float(void)
// {
//     for(int i=0; i<SCREEN_POINTS; i++)
//     {
//         float t = (float)i / (SCREEN_POINTS-1);
//         float x_angle = X_SERVO_MIN + (X_SERVO_MAX-X_SERVO_MIN) * t;
//         // 三角波公式：y = 2 * |2*(t-0.25) - floor(2*(t-0.25)+0.5)| - 1
//         float tri = 2.0f * fabsf(2.0f * (t - 0.25f) - floorf(2.0f * (t - 0.25f) + 0.5f)) - 1.0f;
//         float y_norm = 0.5f + 0.4f * tri;
//         float y_angle = Y_SERVO_MIN + (Y_SERVO_MAX-Y_SERVO_MIN) * y_norm;

//         float x_duty = angle_to_duty_f(x_angle);
//         float y_duty = angle_to_duty_f(y_angle);

//         servo_set_duty(SERVO1, (uint32)x_duty);
//         servo_set_duty(SERVO2, (uint32)y_duty);

//         user_delay_ms(10);
//     }
// }

// // 方波
// void draw_square_wave_float(void)
// {
//     for(int i=0; i<SCREEN_POINTS; i++)
//     {
//         float t = (float)i / (SCREEN_POINTS-1);
//         float x_angle = X_SERVO_MIN + (X_SERVO_MAX-X_SERVO_MIN) * t;
//         float y_norm = (fmodf(t, 0.2f) < 0.1f) ? 0.9f : 0.1f; // 0.9高，0.1低
//         float y_angle = Y_SERVO_MIN + (Y_SERVO_MAX-Y_SERVO_MIN) * y_norm;

//         float x_duty = angle_to_duty_f(x_angle);
//         float y_duty = angle_to_duty_f(y_angle);

//         servo_set_duty(SERVO1, (uint32)x_duty);
//         servo_set_duty(SERVO2, (uint32)y_duty);

//         user_delay_ms(10);
//     }
// }
*/
