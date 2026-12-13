#ifndef __APPL_HUB_H
#define __APPL_HUB_H	

#include "basetypes.h"

s16 APPL_HUB_PullRequestedBuzzerTime(void);
void APPL_HUB_Init(void);
void APPL_HUB_Task1ms(void);

void APPL_HUB_MoveDown(void);
void APPL_HUB_MoveUp(void);
void APPL_HUB_Stop(void);
u8   APPL_HUB_IsEndOfTravel(void);
u8   APPL_HUB_HasResult(void);

void APPL_HUB_Enable(void);
void APPL_HUB_Disable(void);

#endif
