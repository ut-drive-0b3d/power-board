#ifndef __SUPPLY_MANAGER_MEAN_V_H
#define __SUPPLY_MANAGER_MEAN_V_H

#include "system.h"

u8   SUPPLY_MANAGER_mean_v_IsStable(void);
u16  SUPPLY_MANAGER_mean_v_GetValue(void);
void SUPPLY_MANAGER_mean_v_Init(void);
void SUPPLY_MANAGER_mean_v_Task1ms(void);

#endif
