#include "appl_drive_manual.h"
#include "system.h"
#include "SYSTEM_DATA.h"

// ************************************************************************************************

#define TIME_BASE                 20    // ms
#define DUTY_INC_X_SEC            250   // ogni secondo modifico di un 25%
#define DUTY_INC                  DUTY_INC_X_SEC * TIME_BASE / 1000

// ************************************************************************************************

static s16 _duty = 0;

static void _saturate_s16(s16 *p, s16 v)
{
  if (*p >  v) *p =  v;
  if (*p < -v) *p = -v;
}

static void _calc_balance(void)
{  
	if (SYSTEM_DATA.DriveParams.Duty == 0)
  {
    SYSTEM_DATA.DriveParams.Balance = 0;
    return;
  }

	SYSTEM_DATA.DriveParams.Balance = SYSTEM_DATA.ManualParams.ManualTargetBalance;

	_saturate_s16(&SYSTEM_DATA.DriveParams.Balance, 500);
}

// in   _M.ManualTargetDuty
// out  _P.Duty
static void _calc_duty(void)
{
	s32 e = SYSTEM_DATA.ManualParams.ManualTargetDuty - _duty;

  if (e > DUTY_INC)
  {
		_duty += DUTY_INC;
  }
	else if (e > 0)
	{
		_duty += e;
	}
	else if (e == 0)
  {	
    _duty = _duty;
  }	
	else if (e > -DUTY_INC)
	{
		_duty -= e;
	}
	else
	{
		_duty -= DUTY_INC;
	}
	
  _saturate_s16(&_duty, 1000);
  
  // salto la banda del 20%
  if ((-200 < _duty) && (_duty < 200)) 
    SYSTEM_DATA.DriveParams.Duty = 0;
  else
    SYSTEM_DATA.DriveParams.Duty = _duty;
}

// ************************************************************************************************

void APPL_DRIVE_MANUAL_Reset(void)
{
  _duty = 0;
  
  SYSTEM_DATA.DriveParams.Duty    = 0;
  SYSTEM_DATA.DriveParams.Balance = 0;
}

void APPL_DRIVE_MANUAL_Eval(void)
{
  static u8 t = 0;
  
  // aggiorno ogni x ms 
  if (++t >= TIME_BASE)
  {
    t = 0;
    _calc_balance();
    _calc_duty();
  }
}
