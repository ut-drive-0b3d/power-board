#include "rtc_register.h"
#include "SYSTEM_DATA.h"
#include "time_manager.h"
#include "rtc_clock.h"

__IO P_RTC_REGISTER_Data RTC_REGISTER_Data = (P_RTC_REGISTER_Data)(&RTC->BKP0R);

static void _load_default(void)
{
  u8 i;  
  volatile u32 *p = (volatile u32 *)RTC_REGISTER_Data;
  // BKP19R contiene lo stato del calendario.
  for (i = 0; i < sizeof(t_RTC_REGISTER_Data)/sizeof(u32)-1; i++)
    p[i] = 0;
}

void RTC_REGISTER_Init(void)
{
	SYSTEM_DATA.RtcRegisterReset = ACTION_VALUE__NONE;
	
	if (TIME_MANAGER_IsFirstTimeInit())
	{
		_load_default();
		RTC_CLOCK_ConfirmBackupInit();
	}
}

void RTC_REGISTER_TaskMain(void)
{
	if (SYSTEM_DATA.RtcRegisterReset == ACTION_VALUE__GO)
	{
		SYSTEM_DATA.RtcRegisterReset = ACTION_VALUE__NONE;
		_load_default();
	}
}

void RTC_REGISTER_Task100ms(void)
{
	if (SYSTEM_DATA.RtcLowVoltageStatusReset)
  {
    SYSTEM_DATA.RtcLowVoltageStatusReset = 0;
    RTC_REGISTER_Data->LowVoltageStatus = 0;
  }  
  SYSTEM_DATA.RtcLowVoltageStatusValue = (u8)RTC_REGISTER_Data->LowVoltageStatus;
}

void RTC_REGISTER_Set_LastValidTagCode(u8 *code)
{
	u32 a = code[0];
	u32 b = 0;
	b += (u32)(code[1]) << 24;
	b += (u32)(code[2]) << 16;
	b += (u32)(code[3]) <<  8;
	b += (u32)(code[4]) <<  0;
	RTC_REGISTER_Data->LastValidTagCodeReservedArea[0] = a;
	RTC_REGISTER_Data->LastValidTagCodeReservedArea[1] = b;
}

void RTC_REGISTER_Get_LastValidTagCode(u8 *code)
{
	u32 a = RTC_REGISTER_Data->LastValidTagCodeReservedArea[0];
	u32 b = RTC_REGISTER_Data->LastValidTagCodeReservedArea[1];
	code[0] = (u8)a;
	code[1] = (u8)(b >> 24);
	code[2] = (u8)(b >> 16);
	code[3] = (u8)(b >>  8);
	code[4] = (u8)(b >>  0);
}
