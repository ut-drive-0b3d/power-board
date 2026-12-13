#include <stddef.h>
#include "SYSTEM_DATA.h"
#include "MAIN_COMM_Helper.h"
#include "batt_perc.h"
#include "supply_manager.h"

// ************************************************************
// ************************************************************
// ************************************************************

_Static_assert(sizeof(t_SYSTEM_DATA) == 504, "HOST_COMM system data layout");
_Static_assert(sizeof(t_DriveUserFlags) == 2, "HOST_COMM user flags size");
_Static_assert(offsetof(t_SYSTEM_DATA, DriveParams.UserFlags) == 60, "HOST_COMM user flags offset");
_Static_assert(offsetof(t_SYSTEM_DATA, UTCseconds) == 476, "HOST_COMM UTC offset");

__attribute__ ((section (".section_system_data"))) t_SYSTEM_DATA SYSTEM_DATA;

// ***

void SYSTEM_DATA_Task1ms(void)
{
	static u16 m500 = 0;
	if (++m500 >= 500)
  {		
    m500 = 0;
		SYSTEM_DATA.BattPerc = BATT_PERC_Calc(SUPPLY_MANAGER_GetMeanMainVoltage());

    SYSTEM_DATA.SysFeature.DualDrive = 0;
    SYSTEM_DATA.SysFeature.AudioPlayer = 0;
    SYSTEM_DATA.SysFeature.DownloadableTask = 0;
    SYSTEM_DATA.SysFeature.ExtBuzzer = 0;
    SYSTEM_DATA.SysFeature.ExtRoller = 0;
  }
	SYSTEM_DATA.ZExtValue = MAIN_COMM_Helper_GetZExtValue();
}

void SYSTEM_DATA_Init(void)
{
  U16 i;  
  U8 *p = (U8*)&SYSTEM_DATA;
  for (i = 0; i < sizeof(SYSTEM_DATA); i++) 
  {				
    p[i] = 0;                    
  }  

  // ***
  
  SYSTEM_DATA.ADC_Supply = 3300;
  SYSTEM_DATA.TimerResetSensorBar = 0;
}

// ************************************************************

static u8 _is_tag_code(u8 *tag_code)
{
	u8 i;
	for (i = 0; i < TAGCODE_SIZE; i++)
		if (tag_code[i] != 0)
			return 1;
	return 0;
}

void SYSTEM_DATA_Set_MainCommStatusFlags(t_MAIN_COMM_Status_Flags flags)
{
  *(u8*)&SYSTEM_DATA.MainCommStatusFlags = *(u8*)&flags;
}

void SYSTEM_DATA_Set_LastReceivedTagCode(u8 *tag_code)
{
	u8 i;
	if (_is_tag_code(tag_code))
		for (i = 0; i < TAGCODE_SIZE; i++)
			SYSTEM_DATA.LastReceivedTagCode[i] = tag_code[i];
}

void SYSTEM_DATA_Set_MagBoardCmd_UpdateOffset(void)
{
  SYSTEM_DATA.MagBoardCmd.UpdateOffset = 1;
}
