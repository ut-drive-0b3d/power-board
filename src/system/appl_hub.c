#include "appl_hub.h"
#include "system.h"
#include "SYSTEM_DATA.h"
#include "HW.h"
#include "EEvar.h"
#include "buzzer.h"
#include "motors.h"
#include "spi_mux.h"
#include "hub_motor.h"

static volatile t_DriveUserFlags *const user_flags = &SYSTEM_DATA.DriveParams.UserFlags;
static u8 _appl_hub_move_down = 0;
static u8 _appl_hub_move_up = 0;
static u16 _timer = 0;
static s16 _requested_buzzer_time = -1;
__IO u16 appl_hub_status = 0;

// ***

s16 APPL_HUB_PullRequestedBuzzerTime(void)
{
  s16 t = _requested_buzzer_time;
  _requested_buzzer_time = -1;
  return t;
}

void APPL_HUB_Init(void)
{
  _timer = 0;
  _requested_buzzer_time = -1;
  
  APPL_HUB_Disable();
}

// ***

void APPL_HUB_MoveDown(void)
{  
	HUB_MOTOR_ClearResult();
  _appl_hub_move_down = 1;
}

void APPL_HUB_MoveUp(void)
{
	HUB_MOTOR_ClearResult();
  _appl_hub_move_up = 1;
}

void APPL_HUB_Stop(void)
{
  APPL_HUB_Enable();
}

u8 APPL_HUB_IsEndOfTravel(void)
{
  return HUB_MOTOR_IsEndOfTravel();
}

u8 APPL_HUB_HasResult(void)
{
  return HUB_MOTOR_HasResult();
}

// cancello i flag e motori in STOP fino allo start
void APPL_HUB_Enable(void)
{  
  appl_hub_status = 1;
}

// porto in stop il motore immediatamente
void APPL_HUB_Disable(void)
{
  appl_hub_status = 0;
}

// ***

void APPL_HUB_Task1ms(void)
{
  if (_timer) _timer--;
  
  switch (appl_hub_status)
  {
    default:
    case 0:
      HUB_MOTOR_Stop();
      break;
    
    case 1:
      // cancello i flags 
      _appl_hub_move_down = 0;
      _appl_hub_move_up = 0;
      MUX_IN_SmallButton_Pressed();
      user_flags->Bits.HubDown = 0;
      user_flags->Bits.HubUp = 0;
      // passo subito alla fase successiva senza break
      appl_hub_status = 2;
      
    case 2:
			// driver abilitato
      // se sono qui allora sono anche fermo
      // da qui non mi serve controllare se il carrello è in movimento: 
      // è il gestore che deve disabilitare il driver nel caso      
      if (MUX_IN_SmallButton_Pressed())
      {
        // premuto 1 volta
        _requested_buzzer_time = 500;        
        _timer = 2000;
        appl_hub_status = 3;
      }
			else if (user_flags->Bits.HubDown || _appl_hub_move_down)
			{
        user_flags->Bits.HubDown = 0;
        HUB_MOTOR_Start(HUB_MOTOR_DIR__DOWN);
				appl_hub_status = 4;
			}
			else if (user_flags->Bits.HubUp || _appl_hub_move_up)
			{
        user_flags->Bits.HubUp = 0;
        HUB_MOTOR_Start(HUB_MOTOR_DIR__UP);
        appl_hub_status = 4;
			}
      else
      {
        HUB_MOTOR_Stop();
      }
      break;
    
    case 3:
      if (!_timer)
      {
        // sono passati 2 sec e nessuno ha ripremuto il tasto -> VADO GIU'
        HUB_MOTOR_Start(HUB_MOTOR_DIR__DOWN);
        appl_hub_status = 4;
      }
      else if (MUX_IN_SmallButton_Pressed())
      {
        // premuto 2 volte -> VADO SU
        HUB_MOTOR_Start(HUB_MOTOR_DIR__UP);
        appl_hub_status = 4;
      }
      break;
    
    case 4:
      if (MUX_IN_SmallButton_Pressed() || HUB_MOTOR_HasResult())
      {
        // cancello tutti i flag poi STOP
        appl_hub_status = 1;
      }
      else
      {
        _requested_buzzer_time = 500;
      }
      break;
  }
}
