#include "motors_conf.h"
#include "motors_private.h"
#include "HW.h"
#include "SYSTEM_DATA.h"

// ************************************************************

P_Motor _MOTORS_GetMotor(u16 index)
{
  return &((P_Motor)&SYSTEM_DATA.Motors)[index];
}

// ************************************************************

void _MOTORS_CONF_Init(void)
{
  SYSTEM_DATA.Motors.ATTUATORE._handled = 1;
  SYSTEM_DATA.Motors.MOT1._handled = 1;
  SYSTEM_DATA.Motors.MOT2._handled = 1;
}

static s16 att_calc_current(void)
{
  // non faccio nessuna conversione o cambio di segno
  // per l'attuatore lo lascio in mV letti sull'ingresso senza segno
  // questo per avere compatibilità con le soglie già impostate
  s16 v = (s16)HW.AN_IN.H_FB;
  return v;
}

// TIM8 CH1 - U_ATTUATORE_IN1
// TIM8 CH2 - U_ATTUATORE_IN2

// TIM1 CH3 - U_MOT1_FWD_PWM
// TIM1 CH4 - U_MOT1_REV_PWM

// TIM1 CH1 - U_MOT2_FWD_PWM
// TIM1 CH2 - U_MOT2_REV_PWM

const t_MotorConfig motor_configs[] = {
  
  // ATTUATORE
  { DRIVER_TYPE__MC33931,        
		&HW.PWM_OUT.DUTY_TIM3.CH1, 
		&HW.PWM_OUT.DUTY_TIM3.CH2, 
		&HW.DIG_OUT.H_EN,
    att_calc_current,
    att_calc_current,    
  },
		
	{ DRIVER_TYPE__NONE,        
	  (u16*)0,          
	  (u16*)0,        
    (u8*)0,
    _F_CALC_CURRENT_NULL,
    _F_CALC_CURRENT_NULL,
  },
	    
  // MOT1
  { DRIVER_TYPE__BTN7970_SINGLE, 
    &HW.PWM_OUT.DUTY_TIM1.CH3, 
    &HW.PWM_OUT.DUTY_TIM1.CH4, 
    (u8*)0, 
    _F_CALC_CURRENT_NULL,
    _F_CALC_CURRENT_NULL,
  },
  
  // MOT2
  { DRIVER_TYPE__BTN7970_SINGLE, 
    &HW.PWM_OUT.DUTY_TIM1.CH1, 
    &HW.PWM_OUT.DUTY_TIM1.CH2, 
    (u8*)0, 
    _F_CALC_CURRENT_NULL,
    _F_CALC_CURRENT_NULL,
  },

};

const u16 _MOTORS_COUNT_ = sizeof(motor_configs) / sizeof(motor_configs[0]);
