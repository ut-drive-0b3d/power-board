#include "pwm_out.h"
#include "pwm_out_TIM1.h"
#include "pwm_out_TIM2.h"
#include "pwm_out_TIM3.h"
#include "HW.h"

void PWM_OUT_Init(void)
{
	PWM_OUT_TIM1_Init(&HW.PWM_OUT.DUTY_TIM1.CH1);
  PWM_OUT_TIM2_Init(&HW.PWM_OUT.DUTY_TIM2.CH1);
  PWM_OUT_TIM3_Init(&HW.PWM_OUT.DUTY_TIM3.CH1);
}

void PWM_OUT_TaskMain(void)
{
}

void PWM_OUT_Task1ms(void)
{
  PWM_OUT_TIM1_Task1ms();
  PWM_OUT_TIM2_Task1ms();
  PWM_OUT_TIM3_Task1ms();  
}
