#include <stddef.h>
#include "EEvar.h"
#include "eeprom.h"
#include "utils.h"
#include "wdg.h"
#include "SYSTEM_DATA.h"
#include "Checksum32.h"

_Static_assert(sizeof(t_EEvar) == 3568, "EEPROM layout");
_Static_assert(offsetof(t_EEvar, Stations) == 1408, "EEPROM station offset");

__attribute__ ((section (".section_eevar"))) t_EEvar EEvar;
const u16 STATION_INFO_2_SIZE = sizeof(t_EE_StationInfo2);

// ********************************************************

/* Virtual address defined by the user: 0xFFFF value is prohibited */
u16 EE_VirtualAddr[EE_VIRTUAL_ADDR_NUM];

static void _addr_init(void)
{
  u16 i;
  for (i = 0; i < EE_VIRTUAL_ADDR_NUM; i++) 
    EE_VirtualAddr[i] = i;  
}

static void _struct_to_zero(u32 *p, u32 size)
{
  u32 i;
  for (i = 0; i < size; i++)
    *p++ = 0;
}

/*
provare questo per trovare il limit di ee_data
http://infocenter.arm.com/help/index.jsp?topic=/com.arm.doc.kui0101a/armlink_cacbddde.htm
*/

#define _HUB_MOTOR_MOVE_TIMEOUT_DEFAULT 							12000 /* ms */
#define _HUB_MOTOR_MOVE_TIMEOUT_MAX_VALUE							30000 /* ms */
#define _HUB_MOTOR_DUTY_DEFAULT												80
#define _HUB_MOTOR_DUTY_INC_PER_SEC_DEFAULT           50 /* in 1 secondo incrementa del 50% */
#define _ATTUATORE_TH_OVER_CURRENT_DEFAULT						1000
#define _ATTUATORE_TH_OVER_CURRENT_MAX_VALUE 					8000 /* Ampere */
#define _ATTUATORE_TH_WORK_CURRENT_DEFAULT						10
#define _ATTUATORE_TH_WORK_CURRENT_MAX_VALUE 					8000 /* Ampere */
#define _ATTUATORE_OVER_CURRENT_RELOAD_TIME_DEFAULT 	600
#define _ATTUATORE_OVER_CURRENT_RELOAD_TIME_MAX_VALUE 10000 /* ms */
#define _ATTUATORE_WORK_CURRENT_RELOAD_TIME_DEFAULT 	500
#define _ATTUATORE_WORK_CURRENT_RELOAD_TIME_MAX_VALUE 10000 /* ms */

static void _var_init(void)
{
  // inizializzo a zero tutta l'area riservata per EEvar
  // TODO: vedere come ricavare in automatico o da qualche define il valore 0x2000
  _struct_to_zero((u32*)&EEvar, 0x2000 / 4);
  
  // ********************************************************
  
  EEvar.BUZZER_EN         = 1;  
  EEvar.FastTargetDuty    = 1000;  
  
  EEvar.RunTargetDutyParams.ZExt.duty                  = 0; // mi vado a fermare ...
  EEvar.RunTargetDutyParams.ZExt.time                  = 5000;  
  EEvar.RunTargetDutyParams.WarnArea.duty              = 400;  
  EEvar.RunTargetDutyParams.WarnArea.time              = 5000;  
  EEvar.RunTargetDutyParams.Restart.duty               = 500;  
  EEvar.RunTargetDutyParams.Restart.time               = 3000;  
  EEvar.RunTargetDutyParams.BigArea.duty               = 400;  
  EEvar.RunTargetDutyParams.BigArea.time               = 8000;  
  EEvar.RunTargetDutyParams.TwoAree.duty               = 450;  
  EEvar.RunTargetDutyParams.TwoAree.time               = 6500;  
  EEvar.RunTargetDutyParams.FarFromZero.duty           = 500;  
  EEvar.RunTargetDutyParams.FarFromZero.time           = 5000;  
  EEvar.RunTargetDutyParams.TurnTime.duty              = 300;  
  EEvar.RunTargetDutyParams.TurnTime.time              = 1000;  
  
  EEvar.ProtAreaTimerReloadX01          = 50; // 5.0 secondi	
	/////EEvar.LaserEvalAree					          = LASER_EVAL_AREE__FROM_IN24;	---> RIMOSSO !!!
	EEvar.ValidMagAreaTh				          =  -180;
	EEvar.BigMagAreaTh					          =  -600;
	EEvar.PreTagMagAreaTh				          = -2000;	
  EEvar.FullPowerVoltageTh              = 23000;
  EEvar.LowVoltageTh                    = 19000;        
  EEvar.MaxRunTimeWithoutTag            = 300; // 300 secondi
  EEvar.MaxRunTimeAfterPreTagArea       = 10; // 10 secondi
  
  EEvar.MaxRunTimeAfterZExtX01          = 50; // 5.0 secondi
  EEvar.ZExtValueTh                     = 75;
	
	EEvar.HubMotorMoveTimeout 						= _HUB_MOTOR_MOVE_TIMEOUT_DEFAULT;	
	EEvar.HubMotorDownDuty								= _HUB_MOTOR_DUTY_DEFAULT;
	EEvar.HubMotorUpDuty						   		= _HUB_MOTOR_DUTY_DEFAULT;
	EEvar.HubMotorStartDuty               = _HUB_MOTOR_DUTY_DEFAULT;
	EEvar.HubMotorDutyIncPerSec           = _HUB_MOTOR_DUTY_INC_PER_SEC_DEFAULT;
  EEvar.AttuatoreThOverCurrent 					= _ATTUATORE_TH_OVER_CURRENT_DEFAULT;
	EEvar.AttuatoreThWorkCurrent 					= _ATTUATORE_TH_WORK_CURRENT_DEFAULT;	
	EEvar.AttuatoreOverCurrentReloadTime 	= _ATTUATORE_OVER_CURRENT_RELOAD_TIME_DEFAULT;
	EEvar.AttuatoreWorkCurrentReloadTime 	= _ATTUATORE_WORK_CURRENT_RELOAD_TIME_DEFAULT;
	
	EEvar.PowerOnCalib = POWER_ON_CALIB__ON_CMD;
	
	EEvar.TimerStandByReloadValue = 1800; // secondi
  
  EEvar.CalibTurnTime   =  15; // 1.5 sec (CW)
  EEvar.CalibTurnPower  =  30; // 30%
  EEvar.CalibFwdTime    =  20; // 2.0 sec
  EEvar.CalibFwdPower   =  30; // 30%

	EEvar.StationCalibRequiredReloadTime = 0;
	
	EEvar.DriveForkShift 	= 100;
	
	//////EEvar.BalanceMax 			= 500;
	EEvar.BalanceOffset 	= -20;
	
	EEvar.__free_MotorsBtnMode = 0; //MOTORS__BTN7970_SINGLE_MODE
	
	// ********************************************************
		
	/*
	EEvar.BalancePidParams.KpGain 						= 80;
	EEvar.BalancePidParams.KpDivisor 					= 128;      
	EEvar.BalancePidParams.KiGain 						= 1;
	EEvar.BalancePidParams.KiDivisor 					= 1024;       
	EEvar.BalancePidParams.KdGain 						= 0;
	EEvar.BalancePidParams.KdDivisor 					= 16;
	   
	EEvar.BalancePidParams.MinOutput 					= -500;
	EEvar.BalancePidParams.MaxOutput 					=  500; 
	EEvar.BalancePidParams.MinIntegralValue 	= -102400;
	EEvar.BalancePidParams.MaxIntegralValue 	=  102400;	
	
	EEvar.BalancePidParams.KiCorr.Perc[0] = 0;
	EEvar.BalancePidParams.KiCorr.Perc[1] = 0;
	EEvar.BalancePidParams.KiCorr.Perc[2] = 100;
	EEvar.BalancePidParams.KiCorr.Perc[3] = 0;
	EEvar.BalancePidParams.KiCorr.Perc[4] = 0;
	EEvar.BalancePidParams.KiCorr.Perc[5] = 100;
	EEvar.BalancePidParams.KiCorr.Perc[6] = 0;
	EEvar.BalancePidParams.KiCorr.Perc[7] = 0;
	
	EEvar.BalancePidParams.KiCorr.Error[0] = -400;
	EEvar.BalancePidParams.KiCorr.Error[1] = -300;
	EEvar.BalancePidParams.KiCorr.Error[2] = -120;
	EEvar.BalancePidParams.KiCorr.Error[3] =  -50;
	EEvar.BalancePidParams.KiCorr.Error[4] =   50;
	EEvar.BalancePidParams.KiCorr.Error[5] =  120;
	EEvar.BalancePidParams.KiCorr.Error[6] =  300;
	EEvar.BalancePidParams.KiCorr.Error[7] =  400;
	
	EEvar.BalancePidParams.KpCorr.Perc[0] = 500;
	EEvar.BalancePidParams.KpCorr.Perc[1] = 250;
	EEvar.BalancePidParams.KpCorr.Perc[2] = 200;
	EEvar.BalancePidParams.KpCorr.Perc[3] =  80;
	EEvar.BalancePidParams.KpCorr.Perc[4] =  80;
	EEvar.BalancePidParams.KpCorr.Perc[5] = 200;
	EEvar.BalancePidParams.KpCorr.Perc[6] = 250;
	EEvar.BalancePidParams.KpCorr.Perc[7] = 500;
	
	EEvar.BalancePidParams.KpCorr.Error[0] = -400;
	EEvar.BalancePidParams.KpCorr.Error[1] = -300;
	EEvar.BalancePidParams.KpCorr.Error[2] = -120;
	EEvar.BalancePidParams.KpCorr.Error[3] =  -50;
	EEvar.BalancePidParams.KpCorr.Error[4] =   50;
	EEvar.BalancePidParams.KpCorr.Error[5] =  120;
	EEvar.BalancePidParams.KpCorr.Error[6] =  300;
	EEvar.BalancePidParams.KpCorr.Error[7] =  400;
	*/
	
  // ********************************************************
	
}

static u8 _is_sn_valid(void)
{
  u8 i;
  for (i = 0; i < SERIAL_NUMBER_SIZE-1; i++)
	{
    if (!is_alpha_upper(EEvar.SerialNumber[i]))
      return 0;
	}	
  return 1;
}

static void _check_limits_u16(u16 *v, u16 min, u16 max, u16 default_value)
{
	if (*v <= min) *v = default_value;
	if (*v >= max) *v = default_value;	
}
static void _check_limits_u8(u8 *v, u8 min, u8 max, u8 default_value)
{
	if (*v <= min) *v = default_value;
	if (*v >= max) *v = default_value;	
}

// controllo che i valori caricati dalla eeprom siano plausibili
static void _var_check(void) 
{	
	if (!_is_sn_valid())
  {
    init_string(EEvar.SerialNumber, SERIAL_NUMBER_SIZE, "0000000");
  }
	
  EEvar.__free_MotorsBtnMode = 0; //MOTORS__BTN7970_SINGLE_MODE
	
	_check_limits_u16(&EEvar.HubMotorMoveTimeout, 						0, _HUB_MOTOR_MOVE_TIMEOUT_MAX_VALUE, 						_HUB_MOTOR_MOVE_TIMEOUT_DEFAULT);
	_check_limits_u8 (&EEvar.HubMotorDownDuty,                0, 101, 																					_HUB_MOTOR_DUTY_DEFAULT);
	_check_limits_u8 (&EEvar.HubMotorUpDuty,                  0, 101, 																					_HUB_MOTOR_DUTY_DEFAULT);
	_check_limits_u8 (&EEvar.HubMotorStartDuty,               0, 101, 																					_HUB_MOTOR_DUTY_DEFAULT);
	_check_limits_u8 (&EEvar.HubMotorDutyIncPerSec,           1, 251, 																					_HUB_MOTOR_DUTY_INC_PER_SEC_DEFAULT);
	
	_check_limits_u16(&EEvar.AttuatoreThOverCurrent, 					0, _ATTUATORE_TH_OVER_CURRENT_MAX_VALUE, 					_ATTUATORE_TH_OVER_CURRENT_DEFAULT);	
	_check_limits_u16(&EEvar.AttuatoreThWorkCurrent, 					0, _ATTUATORE_TH_WORK_CURRENT_MAX_VALUE, 					_ATTUATORE_TH_WORK_CURRENT_DEFAULT);
	_check_limits_u16(&EEvar.AttuatoreOverCurrentReloadTime, 	0, _ATTUATORE_OVER_CURRENT_RELOAD_TIME_MAX_VALUE, _ATTUATORE_OVER_CURRENT_RELOAD_TIME_DEFAULT);
	_check_limits_u16(&EEvar.AttuatoreWorkCurrentReloadTime, 	0, _ATTUATORE_WORK_CURRENT_RELOAD_TIME_MAX_VALUE, _ATTUATORE_WORK_CURRENT_RELOAD_TIME_DEFAULT);
		
	if ((EEvar.PowerOnCalib != POWER_ON_CALIB__EVERY_TIME) && (EEvar.PowerOnCalib != POWER_ON_CALIB__ON_CMD))
	{
		EEvar.PowerOnCalib = POWER_ON_CALIB__EVERY_TIME;
	}
	
}

__IO u8 _eevar_reset_stations = 0;

void EEvar_Init(void)
{    
  if ((EE_VAR_NUM % 4) != 0) 
  {
    // numero di byte occupati non multiplo di 4 !!!
    // non va bene
    while (1);      
  }

  if (STATION_INFO_2_SIZE != 40)
  {
    // non va bene!
    while (1);      
  }
    
  _addr_init();
  _var_init();
  FLASH_Unlock(); /* Unlock the Flash Program Erase controller */  
  EE_Init(); /* EEPROM Init */
  EEvar_Load();	
	_var_check();

  _eevar_reset_stations = 0;
}

static void _clear_unused_detect_cart(void)
{
  for (u16 i = 0; i < NUM_STATIONS_2; i++)
    EEvar.Stations[i].DetectCart = 0;
}

void EEvar_Load(void)
{
  U8 *p = (U8*)&EEvar;
  U16 i = 0;
  
  while (i < EE_VAR_NUM)
  {
    u16 v, ret;
    ret = EE_ReadVariable(i, &v);
    if (!ret)
    {
      // trovata var in eeprom
      p[i + 0] = (u8)(v >> 0);
      p[i + 1] = (u8)(v >> 8);
    }
    i += 2;
  }
  _clear_unused_detect_cart();
}

void EEvar_Save(void)
{
  _clear_unused_detect_cart();

  U8 *p = (U8*)&EEvar;
  U16 i = 0;
  
  while (i < EE_VAR_NUM)
  {
    u16 v, v_read, ret, write = 1;
    v = p[i];
    v += (u16)(p[i + 1]) << 8;
    ret = EE_ReadVariable(i, &v_read);
    WDG_ManualReload();
    if (!ret && (v_read == v)) write = 0; // var in eeprom uguale a quella da salvare
    if (write) {
      EE_WriteVariable(i, v);
      WDG_ManualReload();
    }
    i += 2;
  }  
}

// ************************************************************************************************

void EEvar_Task1ms(void)
{
  static u16 m1000 = 0;
  if (++m1000 >= 1000)
  {		
    m1000 = 0;
		// task 1s
		
    SYSTEM_DATA.EEvarCRC32 = Checksum32_Calculate((u8*)&EEvar, sizeof(t_EEvar));
  }

  if (_eevar_reset_stations == 0xab)
  {
    _eevar_reset_stations = 0;

    u8 i, j;
    for (i = 0; i < NUM_STATIONS_2; i++)
    {
      t_EE_StationInfo2 *p = &EEvar.Stations[i];
      p->StationId = i;
      p->Enable = 1;
      p->ForkDir = FRD__RIGHT;
      p->HubMove = HBM__NONE;
      p->ExecCalib = 0;
      p->CalibMode = CLM__TURN;
      p->DetectCart = 0;
      p->EvalAlways = 0;
      p->RemoteInputEnabled = 0;
      p->DownloadTask = 0;
      p->DoNotOverwriteIfDownload = 0;
      p->ExtBuzzerModeOnStop = EBM__OFF;
      p->ExtBuzzerTimeOnStopX2 = 0;
      for (j = 0; j < TAGCODE_NUM * TAGCODE_SIZE; j++)
        p->TagCodes[j] = 0;
      p->Audio.PlayMode = PLAY_MODE__KeepPrev;
      p->Audio.Repeat = 1;
      p->Audio.Code = 1;
      p->Audio.SilenceAfterStart = 0;
      p->PowerLimit = 50;
      p->DestinationId = -1;
      p->DestinationId2nd = -1;
      p->StopTimeX2 = 10 / 2;
      p->TurnTimeX05 = 0;
      p->RollOnTimeX02 = 0;
    }
  }
}
