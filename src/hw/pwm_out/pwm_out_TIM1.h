#ifndef __PWM_OUT_TIM1_H
#define __PWM_OUT_TIM1_H

#include "system.h"

void PWM_OUT_TIM1_Init(u16 *duty);
void PWM_OUT_TIM1_Task1ms(void);

#endif
