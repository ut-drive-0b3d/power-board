#include "appl_drive_run.h"
#include "system.h"
#include "SYSTEM_DATA.h"
#include "EEvar.h"
#include "supply_manager.h"
#include "pid_regulators.h"

#define _P          SYSTEM_DATA.DriveParams

// ************************************************************************************************

#define TIME_BASE                 20                // ms
#define DUTY_INC_X_SEC            250               // ogni secondo modifico di un 25%
#define DUTY_INC                  DUTY_INC_X_SEC * TIME_BASE / 1000

// ************************************************************************************************

static void _saturate_s32(s32 *p, s32 v)
{
  if (*p >  v) *p =  v;
  if (*p < -v) *p = -v;
}

static void _calc_balance(void)
{
  s16 target_pos = EEvar.BalanceOffset;
  s16 measured_pos = _P.SensorPos;
  
  SYSTEM_DATA.DriveBalancePidVars.error = target_pos - measured_pos;
  SYSTEM_DATA.DriveBalancePidVars.speed = SYSTEM_DATA.DriveParams.Duty;
  SYSTEM_DATA.DriveBalancePidVars.dt_ms = TIME_BASE;

  PID_Regulator(&SYSTEM_DATA.DriveBalancePidVars, &EEvar.DriveBalancePidParams);

  if (!_P.SensorOutRange)
  {
    SYSTEM_DATA.DriveParams.Balance = SYSTEM_DATA.DriveBalancePidVars.out * -1;
  }
}

// ************************************************************************************************

static void _saturate_s16(s16 *p, s16 v)
{
  if (*p >  v) *p =  v;
  if (*p < -v) *p = -v;
}

static u8 _in_range(s16 v, s16 abs_v)
{
  if ((v < -abs_v) || (abs_v < v)) return 0;
  return 1;
}

// ************************************************************************************************

// in   _P.RunTargetDuty
//      EEvar.MOTORS_MaxDuty
//      _P.PowerLimit
//      EEvar.FullPowerVoltageTh (tipico: 23000mV)
//      SUPPLY_MANAGER_GetMainVoltage()
// out  _P.Duty

/*
  Correggo il target in base alla tensione di alimentazione.
  Considerare che il 100% lo applico solo se Vin <= EEvar.FullPowerVoltageTh.
  Se la Vin aumenta -> calo la potenza sui motori per avere costante la max velocita'.
  Esempio: Vin = 25.5V, Target = 400
  r = EEvar.FullPowerVoltageTh / 25500 = 0.863  
  Target = Target * r = 345,2
*/
static void _calc_duty(void)
{
  //             Target      Duty      errore
  // es:           -500       200        -700
  //              -1000         0       -1000
  //                300         0         300
  // aggiorno il duty ogni 20ms
  // modifico il duty a passi di 5 -> da 0 a 1000 in 200step -> 200step * 20ms = 4sec
  s16 run_target_duty = _P.RunTargetDuty;
  s32 e;
  // saturo a 1000 la max potenza
  _saturate_s16(&run_target_duty, 1000);
  // limito la massima potenza applicabile (a livello utente per la tratta corrente)
  _saturate_s16(&run_target_duty, (u16)_P.PowerLimit * 10);
  //
  if (SUPPLY_MANAGER_GetInstantMainVoltage() > EEvar.FullPowerVoltageTh)
  {
    s32 r = (s32)EEvar.FullPowerVoltageTh << 10;
    r /= SUPPLY_MANAGER_GetInstantMainVoltage();
    r *= run_target_duty;
    r >>= 10;
    run_target_duty = (s16)r;
  }
  //
  if (_in_range(run_target_duty, 80) && _in_range(SYSTEM_DATA.DriveParams.Duty, 80))
  {
    SYSTEM_DATA.DriveParams.Duty = 0;
  }
  else
  {
    e = run_target_duty - SYSTEM_DATA.DriveParams.Duty;
    if (e) 
      SYSTEM_DATA.DriveParams.Duty += DUTY_INC * ((e > 0) ? 1 : -1);
  }
  //
  _saturate_s16(&SYSTEM_DATA.DriveParams.Duty, 1000);
  //
  // VERIFICA FINALE PER EVITARE CHE VADA INDIETRO !!!
  //
  if (SYSTEM_DATA.DriveParams.Duty > 0)
    SYSTEM_DATA.DriveParams.Duty = 0;
}

// ************************************************************************************************
// ************************************************************************************************
// ************************************************************************************************

#if (1)
  const s16 _default_BP_Error[] = {
    -400,
    -300,
    -200,
    -100,
      0,
    100,
    200,
    300,
    400
  };
  const s16 _default_BP_Speed[] = {
    -1000,
		 -875,
		 -750,
		 -625,
		 -500,    
     -375,
     -250,
     -125,
  };
  const u8 _default_M_KpFactor[] = {
    264/4, 264/4, 264/4, 160/4,  64/4, 160/4, 264/4, 264/4, 264/4,
    292/4, 292/4, 292/4, 180/4,  72/4, 180/4, 292/4, 292/4, 292/4,
    324/4, 324/4, 324/4, 200/4,  80/4, 200/4, 324/4, 324/4, 324/4,
    360/4, 360/4, 360/4, 224/4,  88/4, 224/4, 360/4, 360/4, 360/4,
    400/4, 400/4, 400/4, 248/4, 100/4, 248/4, 400/4, 400/4, 400/4,
    400/4, 400/4, 400/4, 248/4, 100/4, 248/4, 400/4, 400/4, 400/4,
    400/4, 400/4, 400/4, 248/4, 100/4, 248/4, 400/4, 400/4, 400/4,
    400/4, 400/4, 400/4, 248/4, 100/4, 248/4, 400/4, 400/4, 400/4,
  };
  const u8 _default_M_KiFactor[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0,
  };
#endif

void APPL_DRIVE_RUN_Init(void)
{
  SYSTEM_DATA.DriveBalancePidVars.test_pid = 0;
  SYSTEM_DATA.DriveBalancePidVars.trigger_restore_defaults = 0;
}
void APPL_DRIVE_RUN_Task1ms(void)
{
  u16 i;
  
  if (SYSTEM_DATA.DriveBalancePidVars.test_pid)
  {
    PID_Regulator(&SYSTEM_DATA.DriveBalancePidVars, &EEvar.DriveBalancePidParams);
  }

  if (SYSTEM_DATA.DriveBalancePidVars.trigger_restore_defaults)
  {
    SYSTEM_DATA.DriveBalancePidVars.trigger_restore_defaults = 0;

    for (i = 0; i < BP_ERROR_SIZE; i++)
    {
      EEvar.DriveBalancePidParams.BP.Error[i] = _default_BP_Error[i];
    }
    for (i = 0; i < BP_SPEED_SIZE; i++)
    {
      EEvar.DriveBalancePidParams.BP.Speed[i] = _default_BP_Speed[i];
    }
    for (i = 0; i < BP_ERROR_SIZE * BP_SPEED_SIZE; i++)
    {
      EEvar.DriveBalancePidParams.M_KpFactor[i] = _default_M_KpFactor[i];
      EEvar.DriveBalancePidParams.M_KiFactor[i] = _default_M_KiFactor[i];
    }
  }
}
void APPL_DRIVE_RUN_Reset(void)
{
  //
  /*
  _P.ControlErrorPrev  = 0;
  _P.ControlErrorDelta = 0;
  _P.ControlErrorSum   = 0;
  */
  //
  SYSTEM_DATA.DriveParams.Duty    = 0;
  SYSTEM_DATA.DriveParams.Balance = 0;
}
void APPL_DRIVE_RUN_Eval(void)
{
  static u8 t = 0;
  // aggiorno ogni x ms in quanto i dati arrivano non cosi' velocemente
  if (++t >= TIME_BASE)
  {
    t = 0;
    _calc_balance();
    _calc_duty();
  }
}
void APPL_DRIVE_RUN_Eval_DutyOnly(void)
{
  static u8 t = 0;
  // aggiorno ogni x ms in quanto i dati arrivano non cosi' velocemente
  if (++t >= TIME_BASE)
  {
    t = 0;
    _calc_duty();
  }
}
