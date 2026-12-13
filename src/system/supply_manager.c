#include "supply_manager.h"
#include "supply_manager_mean_v.h"
#include "SYSTEM_DATA.h"
#include "HW.h"
#include "EEvar.h"

// input:
//   SYSTEM_DATA.PowerSupplies.Main
//   SYSTEM_DATA.AnalogLevels.IO       : se LOW -> switch su ON

// action:
//   HW.DIG_OUT.POWER_MAIN 

// output:
//   SYSTEM_DATA.SupplyManagerStatus
//   SYSTEM_DATA.ShutDownDelay         : mi dice per quanto tempo resta in SHUTTING DOWN
//                                  prima che venga aperto il relè

#define V_IN      SYSTEM_DATA.PowerSupplies.Main
#define ON()      (SYSTEM_DATA.AnalogLevels.IO == LEVEL_LOW)
#define RL        HW.DIG_OUT.POWER_MAIN
#define DELAY     SYSTEM_DATA.ShutDownDelay
#define PSS       SYSTEM_DATA.SupplyManagerStatus

// ************************************************************************************************

static u16 _timer = 0;

// ****************************************************************************

u16 SUPPLY_MANAGER_GetInstantMainVoltage(void)
{
	return V_IN;
}

u16 SUPPLY_MANAGER_GetMeanMainVoltage(void)
{
	return SUPPLY_MANAGER_mean_v_GetValue();
}

// ****************************************************************************

u8 SUPPLY_MANAGER_IsVeryLowVoltage(void)
{
  if (SUPPLY_MANAGER_mean_v_GetValue() < EEvar.VeryLowVoltageTh) return 1;
  return 0;
}

u8 SUPPLY_MANAGER_IsLowVoltage(void)
{
  if (SUPPLY_MANAGER_mean_v_GetValue() < EEvar.LowVoltageTh) return 1;
  return 0;
}

u8 SUPPLY_MANAGER_IsNominalVoltage(void)
{
  if (SUPPLY_MANAGER_mean_v_GetValue() > 23900) return 1;
  return 0;
}

u8 SUPPLY_MANAGER_IsHighVoltage(void)
{
  if (SUPPLY_MANAGER_mean_v_GetValue() > 27500) return 1;
  return 0;
}

// ****************************************************************************

void SUPPLY_MANAGER_Init(void)
{
  RL = 0;
  DELAY = 9999;
  PSS = PSS__INIT;  
  
  _timer = 500;  
  
  SUPPLY_MANAGER_mean_v_Init();
}

void SUPPLY_MANAGER_Task1ms(void)
{
  if (_timer) _timer--;

	SUPPLY_MANAGER_mean_v_Task1ms();
	
  // parte di visualizzazione
  switch (PSS)
  {
    case PSS__SHUTTING_DOWN:
      DELAY = _timer / 10;
      break;
    case PSS__POWER_OFF:
      DELAY = 0;
      break;
    default:
      DELAY = 9999;
  }

  switch (PSS)
  {
    default:
    case PSS__INIT:
      RL = 0;
      if (_timer) return;
      if (ON() && V_IN > 8500)
      {
				// interruttore chiuso e prima soglia superata
				// vado a controllare che la V sia stabile
        PSS = PSS__CHECKING;
        SUPPLY_MANAGER_mean_v_Init();
        return;
      }
      _timer = 500; 
      break;
      
    case PSS__CHECKING:
      RL = 0;
      if (_timer) return;
      if (!ON() || V_IN < 8000) 
      {
				// interruttore aperto o tensione molto bassa
				// torno indietro!
        PSS = PSS__INIT;
        _timer = 500;
        return;
      }
      // controllo che sia stabile da qualche secondo (carica lenta dei C completata) 
      if (SUPPLY_MANAGER_mean_v_IsStable())
      {      
        PSS = PSS__STARTING;
				_timer = 1500; // entro questo tempo la V deve essere sopra soglia, altrimenti non posso pilotare il relay MAIN !!!
        return;
      }
			_timer = 500;
      break;
    
		case PSS__STARTING:
			RL = 1;
      if (_timer) return;

			if (!ON() || V_IN < 13500) // devo superare questa soglia altrimenti il relay MAIN non chiude !!!
				                         // LO LASCIO PER TUTTI, ALTRIMENTI SE COLLEGANO IL CARICA BATTERIE USB POI NON SI ACCENDE



      {
				PSS = PSS__INIT;
				_timer = 500;
				return;
			}
			// il sistema è pronto!
			PSS = PSS__POWER_ON;
			break;
			
    case PSS__POWER_ON:
      RL = 1;
      if (_timer) return;
      if (!ON() || V_IN < 12000) // soglia molto bassa, quando vanno i motori potrei avere dei grossi cali
      {
        PSS = PSS__SHUTTING_DOWN;
        _timer = 6000;
        return;
      }
      _timer = 100;
      break;
            
    case PSS__SHUTTING_DOWN:
      RL = 1;
      if (!_timer)
      {
        PSS = PSS__POWER_OFF;
        _timer = 2500;
      }
      break;
      
    case PSS__POWER_OFF:
      RL = 0;
      if (!_timer)
      {
        PSS = PSS__INIT;        
      }
      break;
  }
}
