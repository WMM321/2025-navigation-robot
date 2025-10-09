#ifndef _HCSR04_H_
#define _HCSR04_H_

#include "zf_common_headfile.h"
#define HCSR04_Trig_Pin (A2)
#define HCSR04_Echo_Pin (A17)

void HCSR04_Init(void);
void HCSR04_Start(void);
void HCSR04_GetDistance(void);

extern volatile uint16 HCSR04_Time;// 存储超声波发射和接收之间的时间差
extern uint16 HCSR04_Distance;// 存储测量得到的距离值，单位为厘米





#endif // !_HCSR04_H_
