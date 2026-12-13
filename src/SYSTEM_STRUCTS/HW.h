#ifndef __HW_H
#define __HW_H

#include "system.h"
#include "dig_out_conf.h"
#include "dig_in_conf.h"
#if (IS_BOOT == 0)
  #include "analog_input_conf.h"
#endif

typedef struct {
  u16 CH1;
  u16 CH2;
  u16 CH3;
  u16 CH4;
} t_DUTY;

typedef struct {
  t_DUTY DUTY_TIM1;
  t_DUTY DUTY_TIM2;  
	t_DUTY DUTY_TIM3;
} t_PWM_OUT;

typedef struct {
  t_DIG_OUT DIG_OUT;
  t_DIG_IN  DIG_IN;
  #if (IS_BOOT == 0)
    t_AN_IN   AN_IN;
    t_PWM_OUT PWM_OUT;
  #endif
} t_HW;

extern t_HW HW;

#if (IS_BOOT == 0)
  #define HW_SensorsBar_ON()        HW.DIG_OUT.SENSORS_EN = 0
  #define HW_SensorsBar_OFF()       HW.DIG_OUT.SENSORS_EN = 1
  #define HW_SensorsBar_IsON()      (HW.DIG_OUT.SENSORS_EN == 0)

  #define HW_PowerH_ON()        		HW.DIG_OUT.H_POWER_IN = 1
  #define HW_PowerH_OFF()       		HW.DIG_OUT.H_POWER_IN = 0
  #define HW_PowerH_IsON()      		(HW.DIG_OUT.H_POWER_IN == 1)

  #define HW_Roll_ON_FWD()        	HW.DIG_OUT.CMD_OUT1 = 1
  #define HW_Roll_OFF()       			HW.DIG_OUT.CMD_OUT1 = 0
#endif

void HW_Init(void);
void HW_Task1ms(void);
void HW_TaskMain(void);

#endif
