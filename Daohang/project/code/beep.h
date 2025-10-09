#ifndef __BEEP_H_
#define __BEEP_H_

#include "zf_common_headfile.h"

// BEEP引脚定义
#define BEEP_PIN B2                          // 蜂鸣器引脚
#define BEEP_ON gpio_set_level(BEEP_PIN, 1)  // 蜂鸣器开--低电平触发
#define BEEP_OFF gpio_set_level(BEEP_PIN, 0) // 蜂鸣器关

void beep_init(void);                      // 蜂鸣器初始化
void beep_task(void);                      // 蜂鸣器任务处理函数
void beep_set(uint8 count, uint16 time_ms); // 蜂鸣器设置

#endif