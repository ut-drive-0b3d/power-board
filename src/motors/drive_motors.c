#include "drive_motors.h"
#include "basetypes.h"
#include "system.h"
#include "SYSTEM_DATA.h"
#include "EEvar.h"

#define DUTY_MAX        1000
#define DUTY_MIN       -1000

#define BALANCE_MAX     1000
#define BALANCE_MIN    -1000

// ***

void _DRIVE_MOTORS__MOT1_SetDuty(s16 duty) { SYSTEM_DATA.Motors.MOT1.Duty = duty; }
void _DRIVE_MOTORS__MOT2_SetDuty(s16 duty) { SYSTEM_DATA.Motors.MOT2.Duty = duty; }

void _DRIVE_MOTORS__MOT1_Enable(void) { SYSTEM_DATA.Motors.MOT1.Enable = ON; }
void _DRIVE_MOTORS__MOT1_Disable(void) { SYSTEM_DATA.Motors.MOT1.Enable = OFF; }
void _DRIVE_MOTORS__MOT2_Enable(void) { SYSTEM_DATA.Motors.MOT2.Enable = ON; }
void _DRIVE_MOTORS__MOT2_Disable(void) { SYSTEM_DATA.Motors.MOT2.Enable = OFF; }

// ***

s16 _check_param_duty(s16 v)
{
  if (v > DUTY_MAX) v = DUTY_MAX;
  if (v < DUTY_MIN) v = DUTY_MIN;
	return v;
}

s16 _check_param_balance(s16 v)
{
  if (v > BALANCE_MAX) v = BALANCE_MAX;
  if (v < BALANCE_MIN) v = BALANCE_MIN;
	return v;
}

void DRIVE_MOTORS__Enable(void)
{
	_DRIVE_MOTORS__MOT1_Enable();
	_DRIVE_MOTORS__MOT2_Enable();
}

void DRIVE_MOTORS__Disable(void)
{
	_DRIVE_MOTORS__MOT1_Disable();
	_DRIVE_MOTORS__MOT2_Disable();
}

void DRIVE_MOTORS_Init(void)
{
  _DRIVE_MOTORS__MOT1_SetDuty(0);
  _DRIVE_MOTORS__MOT2_SetDuty(0);
}

// input
#define _DM_INPUT_DUTY      SYSTEM_DATA.DriveParams.Duty     * (EEvar.MotorsConfig_ReverseDirection ? -1 : 1)
#define _DM_INPUT_BALANCE   SYSTEM_DATA.DriveParams.Balance  * (EEvar.MotorsConfig_SwapLeftAndRight ? -1 : 1)

void DRIVE_MOTORS_Task1ms(void)
{
  s32 d;      
  s16 duty, balance;
  
  duty    = _check_param_duty   (_DM_INPUT_DUTY);
  balance = _check_param_balance(_DM_INPUT_BALANCE);
    
  /* 
    duty:    -1000 .. 1000 (esempio 125 := 12.5% FWD)
    balance: -1000 .. 1000
    
    con duty =  1000 e balance =    0 -> duty1 =  100%, duty2 =  100%
    con duty =  1000 e balance =  400 -> duty1 =  100%, duty2 =   20% -> tolgo  80%
    con duty =  1000 e balance =  700 -> duty1 =  100%, duty2 =  -40% -> tolgo 140%
    con duty =  1000 e balance = 1000 -> duty1 =  100%, duty2 = -100% -> tolgo 200%
    con duty =  1000 e balance = -500 -> duty1 =    0%, duty2 =  100%        
    con duty = -1000 e balance = 1000 -> duty1 =  100%, duty2 = -100%
  */
    
  d = duty * balance;
  d *= 2;
  d /= 1000;
  
  if (duty >= 0)
  {
    if (balance >= 0)
    {
      // tolgo da MOT2          
      _DRIVE_MOTORS__MOT1_SetDuty(duty);
      _DRIVE_MOTORS__MOT2_SetDuty(duty - d);
    }
    else
    {
      // in questo caso d è negativo -> lo sommo
      // tolgo da MOT1
      _DRIVE_MOTORS__MOT1_SetDuty(duty + d);
      _DRIVE_MOTORS__MOT2_SetDuty(duty);
    }        
  }
  else
  {
    if (balance >= 0)
    {
      // tolgo da MOT1
      _DRIVE_MOTORS__MOT1_SetDuty(duty - d);
      _DRIVE_MOTORS__MOT2_SetDuty(duty);
    }
    else
    {
      // tolgo da MOT2
      _DRIVE_MOTORS__MOT1_SetDuty(duty);
      _DRIVE_MOTORS__MOT2_SetDuty(duty + d);
    }
  }  
}
