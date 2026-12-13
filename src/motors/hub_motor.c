#include "hub_motor.h"
#include "SYSTEM_DATA.h"
#include "EEvar.h"
#include "HW.h"

#define _M_ATT  SYSTEM_DATA.Motors.ATTUATORE
#define hmv     SYSTEM_DATA.HubMotorVar

// ***

void HUB_MOTOR_Start(t_HubMotorDir dir)
{
  hmv.curr_duty = ((s16)EEvar.HubMotorStartDuty) * 10;
  
  if (dir == HUB_MOTOR_DIR__DOWN)
  {    
    hmv.target_duty = ((s16)EEvar.HubMotorDownDuty) * 10;
    hmv.x_duty = 1;
  }
  else
  {
    hmv.target_duty = ((s16)EEvar.HubMotorUpDuty) * 10;
    hmv.x_duty = -1;
  }  
  
  hmv.timeout = EEvar.HubMotorMoveTimeout;
  hmv.start = 1;
}
void HUB_MOTOR_Stop(void)
{
  hmv.stop = 1;
}
u8 HUB_MOTOR_IsMoving(void)
{
  return (hmv.status != HUB_MOTOR_STATUS__WAIT_START);
}
u8 HUB_MOTOR_IsEndOfTravel(void)
{
  return (hmv.result == HUB_MOTOR_RESULT__END_OF_TRAVEL);
}
void HUB_MOTOR_ClearResult(void)
{
  hmv.result = HUB_MOTOR_RESULT__NONE;
}
u8 HUB_MOTOR_HasResult(void)
{
  return (hmv.result != HUB_MOTOR_RESULT__NONE);
}
t_HubMotorResult HUB_MOTOR_GetResult(void)
{
  return hmv.result;
}
// ************************************************************

void HUB_MOTOR_Init(void)
{
  _M_ATT.Enable  = OFF;
  _M_ATT.Duty    = 0;
  _M_ATT.Current = 0;        
  hmv.status   = HUB_MOTOR_STATUS__STOP;
  hmv.result   = HUB_MOTOR_RESULT__NONE;  
  hmv.timer1   = 0;
  hmv.timer2   = 0;
  hmv.timeout  = HUB_MOTOR_TIMEOUT__NONE;
}

void HUB_MOTOR_TaskMain(void)
{
}

void HUB_MOTOR_Task1ms(void)
{ 
  if (hmv.timer1) hmv.timer1--;
  if (hmv.timer2) hmv.timer2--;
  if (hmv.timeout && (hmv.timeout != HUB_MOTOR_TIMEOUT__NONE)) hmv.timeout--;
  
  switch (hmv.status)
  {
    default:
    case HUB_MOTOR_STATUS__STOP:
      {
        hmv.start     = 0;
        hmv.stop      = 0;      
        hmv.status    = HUB_MOTOR_STATUS__WAIT_START;
        // continuo per settare enable e duty
      }      
    case HUB_MOTOR_STATUS__WAIT_START:
      if (hmv.start)
      {
        hmv.start     = 0;    // cancello i flag di start e stop
        hmv.stop      = 0;
        hmv.timer1    = 250;  // aspetto un attimo prima di far partire il motore
        _M_ATT.Enable = ON;   // attivo il driver
        _M_ATT.Duty   = 0;    // motore fermo
        hmv.result    = HUB_MOTOR_RESULT__NONE;
        hmv.status    = HUB_MOTOR_STATUS__PREPARE;
      }
      else
      {
        _M_ATT.Enable = OFF;
        _M_ATT.Duty   = 0;
      }
      break;
      
    case HUB_MOTOR_STATUS__PREPARE:
      if (hmv.stop)
      {
        hmv.status    = HUB_MOTOR_STATUS__STOP;
      }
      else if (!hmv.timer1)
      {
        hmv.timer1    = EEvar.AttuatoreOverCurrentReloadTime;
        hmv.timer2    = EEvar.AttuatoreWorkCurrentReloadTime;
        _M_ATT.Duty   = hmv.curr_duty * hmv.x_duty;
        hmv.status    = HUB_MOTOR_STATUS__RUN;
        hmv.timer_d   = 0;
      }
      break;
    
    case HUB_MOTOR_STATUS__RUN:
      if (hmv.stop)
      {
        hmv.status    = HUB_MOTOR_STATUS__STOP;
      }
      else
      {
        // se corrente sopra soglia -> non faccio il reload del timer
        if (_M_ATT.Current < EEvar.AttuatoreThOverCurrent)
        {
          hmv.timer1 = EEvar.AttuatoreOverCurrentReloadTime;          
        }
        
        // se corrente sotto soglia (si sta fermando) -> non faccio il reload del timer
        if (_M_ATT.Current > EEvar.AttuatoreThWorkCurrent)
        {
          hmv.timer2 = EEvar.AttuatoreWorkCurrentReloadTime;
        }
        
        if (!hmv.timeout)
        {
          // *** TIMEOUT ***
          hmv.result = HUB_MOTOR_RESULT__TIMEOUT;
          hmv.status = HUB_MOTOR_STATUS__STOP;
        }
        else if (!hmv.timer2)
        {
          // *** END OF TRAVEL ***
          // la corrente è arrivata a 0 (motore fermo), esco e spengo tutto
          hmv.result = HUB_MOTOR_RESULT__END_OF_TRAVEL;
          hmv.status = HUB_MOTOR_STATUS__STOP;
        }
        else if (!hmv.timer1)
        {
          // *** OVER CURRENT ***
          // esco e spengo tutto se stavo andando in giù
          // oppure torno indietro per 1 secondo se stavo andando in su
          
          if (hmv.target_duty >= 0)
          {
            // ero in FWD -> l'attuatore stava andando in giù
            hmv.result = HUB_MOTOR_RESULT__OVER_CURRENT_DOWN;
            hmv.status = HUB_MOTOR_STATUS__STOP;
          }
          else
          {
            // ero in REV -> l'attuatore stava andando in su            
            hmv.timer1 = 1000;            
            _M_ATT.Duty = -1 * hmv.target_duty * hmv.x_duty; // inverto il senso di marcia
            hmv.status = HUB_MOTOR_STATUS__BACK;
          }
        }        
        else if (++hmv.timer_d >= 50)
        {
          // *** ogni 50ms aggiorno il duty
          
          s16 inc = (((s16)EEvar.HubMotorDutyIncPerSec) * 10) / 20;
          
          hmv.timer_d = 0;
                    
          if (hmv.curr_duty + inc < hmv.target_duty)
          {
            hmv.curr_duty += inc;
          }
          else
          {
            hmv.curr_duty = hmv.target_duty;
          }
          
          _M_ATT.Duty = hmv.curr_duty * hmv.x_duty;          
        }
      }
      break;
    
    case HUB_MOTOR_STATUS__BACK:
      if (hmv.stop)
      {
        hmv.status = HUB_MOTOR_STATUS__STOP;
      }
      else if (!hmv.timer1)
      {
        // quando il timer arriva a 0 spengo tutto
        hmv.result = HUB_MOTOR_RESULT__OVER_CURRENT_UP;
        hmv.status = HUB_MOTOR_STATUS__STOP;
      }
      break;    
  } 
}
