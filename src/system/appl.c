#include "appl.h"
#include "appl_drive.h"
#include "appl_drive_button.h"
#include "appl_pos.h"
#include "appl_hub.h"
#include "system.h"
#include "SYSTEM_DATA.h"
#include "HW.h"
#include "leds.h"
#include "laser.h"
#include "spi_mux.h"
#include "buzzer.h"
#include "ext_buzzer.h"
#include "drive_motors.h"
#include "supply_manager.h"

#define _PSS        SYSTEM_DATA.SupplyManagerStatus
#define _APS        SYSTEM_DATA.ApplStatus

static u16 _timer = 0;

#define TIMER_STANDBY_RELOAD_VALUE   (u32)EEvar.TimerStandByReloadValue * 1000

static u8 _has_standby(void)
{
  return (EEvar.TimerStandByReloadValue > 0);
}

void APPL_Init(void)
{
  //
  APPL_POS_Init();
  APPL_DRIVE_Init();  
  APPL_HUB_Init();
  //
  _APS = APS__INIT;
	BUZZER_SetMode(BZM__FAST_BEEP, BUZZER_TIME_INF);
  EXT_BUZZER_SetMode_OFF();
	LEDS_SetMode(LDC__GREEN,	LDM__FAST_BLINK);
  LEDS_SetMode(LDC__YELLOW, LDM__OFF);
  //
  _timer = 0;  
  SYSTEM_DATA.TimerVoltage = 0;
  SYSTEM_DATA.TimerStandBy = TIMER_STANDBY_RELOAD_VALUE;
}

void APPL_TaskMain(void)
{  
}

static u8 _is_standby_leave_button(void)
{
  // potrei valutare anche solo il trigger ma quando esco da qui vado cmq in OFF e quindi cancello i flag di pressed
  // per i pulsanti NON REMOTI e' prevista la doppia pressione: 
  //   la prima esce dallo standby
  //   la seconda mi esegue l'effettiva funzione
  if (MUX_IN_BigButton_Pressed()) return 1; 
  if (MUX_IN_SmallButton_Pressed()) return 1; 
  if (APPL_DRIVE_EvalExtButtons()) return 1; // mi fa uscire dallo standby e mi esegue anche quanto previsto dal pulsante --> NO DOPPIA PRESSIONE
  return 0;
}

void APPL_Task1ms(void)
{
  static u16 m1000 = 0;  
  s16 buzz_time;
  
  if (_timer) _timer--;  
  if (SYSTEM_DATA.TimerStandBy) SYSTEM_DATA.TimerStandBy--;
  if (SYSTEM_DATA.TimerResetSensorBar) SYSTEM_DATA.TimerResetSensorBar--;
    	
	// il reload di questo timer viene fatto tutte le volte che ricevo un nuovo comando
	if (SYSTEM_DATA.ManualParams.TimeoutCommand) SYSTEM_DATA.ManualParams.TimeoutCommand--;
 
  if (++m1000 >= 1000)
  {		
    m1000 = 0;
		// task 1s
    if (SYSTEM_DATA.TimerVoltage) SYSTEM_DATA.TimerVoltage--;
  }
    
	SYSTEM_DATA.StandbyModeActivated = (_APS == APS__STANDBY) ? 1 : 0;
	
  // gestione del buzzer richiesta da APPL_HUB
  // l'impostazione data qui puo' essere sovrascritta successivamente
  buzz_time = APPL_HUB_PullRequestedBuzzerTime();
  if (buzz_time == 0)
  {
    BUZZER_SetMode_OFF();
  }
  else if (buzz_time > 0)
  {
    BUZZER_SetMode(BZM__ON, (u16)buzz_time);
  }
  
	switch (_APS)
  {
    default:
    case APS__INIT:
      HW_SensorsBar_OFF();    
      HW_PowerH_OFF();
      HW.DIG_OUT.MOTORS_EN = 0; // motori OFF
      DRIVE_MOTORS__Disable();
      LASER_Power(OFF);
      HW.DIG_OUT.MOTORS_STOPPED = 0;
      //
      if (_PSS == PSS__POWER_ON)
      {
        _APS = APS__STARTING;        
        _timer = 500; // dopo aver acceso il safety relay aspetto 500ms prima di continuare
      }
      break;
      
    case APS__STARTING:      
      HW_SensorsBar_ON();       
			HW_PowerH_ON();
      HW.DIG_OUT.MOTORS_EN = 0; // motori OFF
      DRIVE_MOTORS__Disable();
      LASER_Power(ON);
      HW.DIG_OUT.MOTORS_STOPPED = 0;
      // 
      if (_timer) return;			
      //
      APPL_HUB_Enable();
      //
      _APS = APS__READY;
      BUZZER_SetMode_OFF();
      EXT_BUZZER_SetMode_OFF();
      LEDS_SetMode(LDC__GREEN,  LDM__3_FAST);
      LEDS_SetMode(LDC__YELLOW, LDM__OFF);
      //
      _timer = 5000; // il laser ha bisogno di un po' di tempo per partire !!!
      SYSTEM_DATA.TimerStandBy = TIMER_STANDBY_RELOAD_VALUE;
      break;
      
    case APS__READY: {
      if (SYSTEM_DATA.TimerResetSensorBar)
      {
        HW_SensorsBar_OFF();
      }
      else
      {
        HW_SensorsBar_ON();
      }
			HW_PowerH_ON();
      HW.DIG_OUT.MOTORS_EN = (LASER_Is_ProtectedAreaDetected()) ? 0 : 1;
      DRIVE_MOTORS__Enable();
      LASER_Power(ON);
      HW.DIG_OUT.MOTORS_STOPPED = 0;
      //
      if (!APPL_DRIVE_IsStop()
         )
      {
        SYSTEM_DATA.TimerStandBy = TIMER_STANDBY_RELOAD_VALUE;
      }
      //
      if (!SYSTEM_DATA.TimerStandBy && _has_standby())
      {
        /* entro in stand-by quando il timer arriva a 0
           attenzione che lo stand-by potrebbe essere disabilitato !!! */
        
        APPL_HUB_Disable();
        //
        _APS = APS__STANDBY;
        BUZZER_SetMode_OFF();
				EXT_BUZZER_SetMode_OFF();
        LEDS_SetMode(LDC__GREEN,  LDM__OFF);
        LEDS_SetMode(LDC__YELLOW, LDM__SLOW_BLINK);
        _timer = 0;				
				//
				SYSTEM_DATA.StandbyModeLeaveCommand = 0;
				SYSTEM_DATA.ForceApplDriveStartWhenReady = ACTION_VALUE__NONE;
			}
      else if (SYSTEM_DATA.ManualParams.ManualMode == 1)
      {
        HW.DIG_OUT.MOTORS_EN = 0; // motori OFF !!! verranno riattivati successivamente (quando _timer arriva a 0)
        APPL_DRIVE_Reset(); // reinit di appl drive che girera' in modalita' manuale
        APPL_HUB_Enable();
        //
        _APS = APS__MANUAL_MODE;
        BUZZER_SetMode_OFF();     // *** gestito da appl_drive ***
        EXT_BUZZER_SetMode_OFF(); // *** gestito da appl_drive ***
        LEDS_SetMode(LDC__GREEN,  LDM__OFF);
        LEDS_SetMode(LDC__YELLOW, LDM__OFF); // *** gestito da appl_drive ***
        _timer = 3000; // imposto un ritardo prima di andare in modo manuale !!!
      }
      else if (_PSS == PSS__SHUTTING_DOWN)
      {
        APPL_HUB_Disable();
        //
        _APS = APS__STOPPING;
        BUZZER_SetMode_OFF();
        EXT_BUZZER_SetMode_OFF();
        LEDS_SetMode(LDC__GREEN,  LDM__OFF);
        LEDS_SetMode(LDC__YELLOW, LDM__ON);
        _timer = 1000;
        // salvo in eeprom
        System_SaveParams();
      }
      else if (SUPPLY_MANAGER_IsHighVoltage())
      {
        APPL_HUB_Disable();
        //
        _APS = APS__CHARGING;
        BUZZER_SetMode_OFF();
        EXT_BUZZER_SetMode_OFF();
        LEDS_SetMode(LDC__GREEN,  LDM__OFF);
        LEDS_SetMode(LDC__YELLOW, LDM__OFF);
        _timer = 0;				
      }
    } break;
			
    case APS__MANUAL_MODE: {
      HW_SensorsBar_ON();       
			HW_PowerH_ON();
      HW.DIG_OUT.MOTORS_EN = (LASER_Is_ProtectedAreaDetected()) ? 0 : 1; // gestito in automatico (settare anche il duty a 0 se area protetta !!!)
		  DRIVE_MOTORS__Enable();
      LASER_Power(ON);
      HW.DIG_OUT.MOTORS_STOPPED = 0;
      //
      if ((SYSTEM_DATA.ManualParams.ManualMode != 1) || !SYSTEM_DATA.ManualParams.TimeoutCommand)
      {
				// setto a 0, potrei essere uscito per timeout
				SYSTEM_DATA.ManualParams.ManualMode = 0;
				//
        APPL_DRIVE_Reset(); // reinit di appl drive che girera' in modalita' auto
        //
        _APS = APS__READY;
        BUZZER_SetMode_OFF();     // *** gestito da appl_drive ***
        EXT_BUZZER_SetMode_OFF(); // *** gestito da appl_drive ***
        LEDS_SetMode(LDC__GREEN,  LDM__3_FAST);
        LEDS_SetMode(LDC__YELLOW, LDM__OFF); // *** gestito da appl_drive ***
        //
        _timer = 0;
        SYSTEM_DATA.TimerStandBy = TIMER_STANDBY_RELOAD_VALUE;
      }
      if (_PSS == PSS__SHUTTING_DOWN)
      {
        APPL_HUB_Disable();
        //
        _APS = APS__STOPPING;
        BUZZER_SetMode_OFF();
        EXT_BUZZER_SetMode_OFF();
        LEDS_SetMode(LDC__GREEN,  LDM__OFF);
        LEDS_SetMode(LDC__YELLOW, LDM__ON);
        _timer = 1000;		
        // salvo in eeprom
        System_SaveParams();
      }
      if (SUPPLY_MANAGER_IsHighVoltage())
      {
        APPL_HUB_Disable();
        //
        _APS = APS__CHARGING;
        BUZZER_SetMode_OFF();
        EXT_BUZZER_SetMode_OFF();
        LEDS_SetMode(LDC__GREEN,  LDM__OFF);
        LEDS_SetMode(LDC__YELLOW, LDM__OFF);
        _timer = 0;				
      }
    } break;
      
		case APS__STANDBY: {
			HW_SensorsBar_OFF();    
			HW_PowerH_OFF();
      HW.DIG_OUT.MOTORS_EN = 0; // motori OFF
      DRIVE_MOTORS__Disable();
      LASER_Power(OFF);
      HW.DIG_OUT.MOTORS_STOPPED = 0;
      //
      if (_PSS == PSS__SHUTTING_DOWN)
      {
        _APS = APS__STOPPING;
        BUZZER_SetMode_OFF();
        EXT_BUZZER_SetMode_OFF();
        LEDS_SetMode(LDC__GREEN,  LDM__OFF);
        LEDS_SetMode(LDC__YELLOW, LDM__ON);
        _timer = 1000;		
        // salvo in eeprom
        System_SaveParams();
      }
      else if (_is_standby_leave_button() || SYSTEM_DATA.StandbyModeLeaveCommand
         )
      {
				SYSTEM_DATA.StandbyModeLeaveCommand = 0;
				//
        _APS = APS__OFF;
        _timer = 1000; 
      }
			else if (SUPPLY_MANAGER_IsHighVoltage())
      {
        APPL_HUB_Disable(); // questa prima non c'era -> forse non serve, cmq l'ho aggiunto
        //        
        _APS = APS__CHARGING;
        BUZZER_SetMode_OFF();
        EXT_BUZZER_SetMode_OFF();
        LEDS_SetMode(LDC__GREEN,  LDM__OFF);
        LEDS_SetMode(LDC__YELLOW, LDM__OFF);
        _timer = 0;				
      }
    } break;
		
    case APS__CHARGING:
      HW_SensorsBar_OFF();    
			HW_PowerH_OFF();
      HW.DIG_OUT.MOTORS_EN = 0; // motori OFF
      DRIVE_MOTORS__Disable();
      LASER_Power(OFF);
      HW.DIG_OUT.MOTORS_STOPPED = 0;
      //
      if (_PSS == PSS__SHUTTING_DOWN)
      {
        _APS = APS__STOPPING;
        _timer = 1000;
        // salvo in eeprom
        System_SaveParams();
      }
      if (!SUPPLY_MANAGER_IsHighVoltage())
      {
        if (!SYSTEM_DATA.TimerVoltage)
        {
          _APS = APS__OFF;
          _timer = 1000; 
        }
      }
      else
      {
        // nota: durante la carica la tensione oscilla
        // deve restare per 60 secondi sotto soglia prima di uscire da questo stato
        SYSTEM_DATA.TimerVoltage = 60;
      }
      break;
      
    case APS__STOPPING:
      HW_SensorsBar_OFF();     
			HW_PowerH_OFF();
      HW.DIG_OUT.MOTORS_EN = 0; // motori OFF
      DRIVE_MOTORS__Disable();
      LASER_Power(OFF);
      HW.DIG_OUT.MOTORS_STOPPED = 0;
      //
      if (_timer) return;
      //
      _APS = APS__OFF;
      _timer = 10000; // 10 secondi di attesa
      break;
      
    case APS__OFF:
      HW_SensorsBar_OFF();      
			HW_PowerH_OFF();
      HW.DIG_OUT.MOTORS_EN = 0; // motori OFF
      DRIVE_MOTORS__Disable();
      LASER_Power(OFF);
      HW.DIG_OUT.MOTORS_STOPPED = 0;
      //
      if (_timer) return;
      //
      APPL_DRIVE_Reset(); // reinit di appl drive			
      //
      _APS = APS__INIT;
      BUZZER_SetMode(BZM__FAST_BEEP, BUZZER_TIME_INF);
      EXT_BUZZER_SetMode_OFF();
      LEDS_SetMode(LDC__GREEN,	LDM__FAST_BLINK);
      LEDS_SetMode(LDC__YELLOW, LDM__OFF);
      _timer = 0;
      break;
  }

  if (!EXT_BUZZER_IsOff()) // importante e prioritario: questo va fatto prima di APPL_HUB dove anche li leggo il pulsante small !!
  {
    if (MUX_IN_SmallButton_Pressed())
    {
      EXT_BUZZER_SetMode_OFF();
    }
  }

  APPL_HUB_Task1ms(); // gestione dell'hub  
  APPL_POS_Task1ms();	// aggiorno _P.SensorPos e i vari flag
  APPL_DRIVE_Task1ms();  
}
