#ifndef __TIME_MANAGER_H
#define __TIME_MANAGER_H	

#include "time_manager_types.h"

void TIME_MANAGER_Init(void);
void TIME_MANAGER_Task1sec(void);
void TIME_MANAGER_TaskMain(void);

u8   TIME_MANAGER_IsFirstTimeInit(void); // INPUT di RTC

void TIME_MANAGER_SetUtcTime(u8 *b, u16 len);
void TIME_MANAGER_WriteUtcTimeToRtc(void);
u8   TIME_MANAGER_IsUtcTimeSet(void);

u8   TIME_MANAGER_IsPauseTime(void);
u8   TIME_MANAGER_IsWorkTime(void);

#endif
