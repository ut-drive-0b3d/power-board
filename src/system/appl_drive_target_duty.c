#include "appl_drive_target_duty.h"
#include "SYSTEM_DATA.h"
#include "EEvar.h"

#define _P SYSTEM_DATA.DriveParams

#define RUN_DIR -1

static P_DutyParam ee_params;

// ****************************************************************************

void APPL_DRIVE_TARGET_DUTY_Init(void)
{
  ee_params = (P_DutyParam)&EEvar.RunTargetDutyParams;  
  APPL_DRIVE_TARGET_DUTY_SetZERO();
}

void APPL_DRIVE_TARGET_DUTY_Task1ms(void)
{
  s16 d = S16_MAX; // fondoscala positivo +32767
  u8 i;
  
  if (_P.TimerSlowModeProtArea)
  {
    _P.TimerSlowModeProtArea--;
    _P.CurrentSlowMode = _SLOW_MODE_PROT_AREA_;
    d = 0;
  }
  
  for (i = 0; i < _SLOW_MODE_COUNT_; i++)
  {
    if (_P.TimerSlowMode[i])
    {
      _P.TimerSlowMode[i]--;
      // prendo sempre il caso peggiore, quello con duty + basso
      if ((s16)ee_params[i].duty <= d) 
      {
        _P.CurrentSlowMode = (t_SlowMode)i;
        d = (s16)ee_params[i].duty;
      }
    }
  }

  // setto il duty da qui solo se ne ho trovato 1 con il timer > 0
  if (d != S16_MAX)
  {
    if (d < EEvar.FastTargetDuty)
      _P.RunTargetDuty = d * RUN_DIR;
    else
      _P.RunTargetDuty = (s16)EEvar.FastTargetDuty * RUN_DIR;
  } 
  else
  {
    _P.CurrentSlowMode = _SLOW_MODE_NONE_;
  }
}

void APPL_DRIVE_TARGET_DUTY_SetValue(u16 value)
{
  u8 i;
  for (i = 0; i < _SLOW_MODE_COUNT_; i++)
    _P.TimerSlowMode[i] = 0;

  _P.TimerSlowModeProtArea = 0;

  _P.RunTargetDuty = (s16)value * RUN_DIR;
}

void APPL_DRIVE_TARGET_DUTY_SetZERO(void)
{
  u8 i;
  for (i = 0; i < _SLOW_MODE_COUNT_; i++)
    _P.TimerSlowMode[i] = 0;

  _P.TimerSlowModeProtArea = 0;

  _P.RunTargetDuty = 0;
}

void APPL_DRIVE_TARGET_DUTY_SetFastMode(void)
{
  _P.RunTargetDuty = (s16)EEvar.FastTargetDuty * RUN_DIR;
}

void APPL_DRIVE_TARGET_DUTY_SetSlowMode(t_SlowMode slow_mode)
{
  if (slow_mode != _SLOW_MODE_NONE_)
    _P.TimerSlowMode[slow_mode] = ee_params[slow_mode].time;
}

void APPL_DRIVE_TARGET_DUTY_SetSlowMode_ProtArea(void)
{
  _P.TimerSlowModeProtArea = (u16)EEvar.ProtAreaTimerReloadX01 * 100;
}

u8 APPL_DRIVE_TARGET_DUTY_IsSlowMode(void)
{
  u8 i;
  if (_P.TimerSlowModeProtArea)
    return 1;
  for (i = 0; i < _SLOW_MODE_COUNT_; i++)
    if (_P.TimerSlowMode[i])
      return 1;
  return 0;  
}
