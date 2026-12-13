#ifndef __APPL_POS_H
#define __APPL_POS_H	

#include "system.h"

u8   APPL_POS_IsPreTagArea(void);
u8   APPL_POS_IsBigArea(void);
u8   APPL_POS_IsOutRange(void);
u8   APPL_POS_IsFarFromZero(void);
u8   APPL_POS_IsTwoAree(void);

void APPL_POS_Init(void);
void APPL_POS_Task1ms(void);

#endif
