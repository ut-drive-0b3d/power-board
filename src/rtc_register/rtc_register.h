#ifndef __RTC_REGISTER_H
#define __RTC_REGISTER_H

#include "basetypes.h"   

// sono registri e ci devo accedere a 32bit !!!
typedef struct {
  u32 RunningTime;
  u32 TurnOnNumber;
  u32 LowVoltageStatus;
  u32 LastValidTagCodeReservedArea[2];
	u32 dummy[14];
	u32 calendar_status; // BKP19R
} t_RTC_REGISTER_Data, *P_RTC_REGISTER_Data;

extern __IO P_RTC_REGISTER_Data RTC_REGISTER_Data;

// ****************************************************************************

void RTC_REGISTER_Init(void);
void RTC_REGISTER_TaskMain(void);
void RTC_REGISTER_Task100ms(void);

void RTC_REGISTER_Set_LastValidTagCode(u8 *code);
void RTC_REGISTER_Get_LastValidTagCode(u8 *code);

#endif
