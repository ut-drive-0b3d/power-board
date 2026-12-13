#ifndef __SUPPLY_MANAGER_H
#define __SUPPLY_MANAGER_H

#include "system.h"
#include "supply_manager_types.h"

void SUPPLY_MANAGER_Init(void);
void SUPPLY_MANAGER_Task1ms(void);

u16  SUPPLY_MANAGER_GetInstantMainVoltage(void);
u16  SUPPLY_MANAGER_GetMeanMainVoltage(void);

u8   SUPPLY_MANAGER_IsVeryLowVoltage(void);
u8   SUPPLY_MANAGER_IsLowVoltage(void);
u8   SUPPLY_MANAGER_IsNominalVoltage(void);
u8   SUPPLY_MANAGER_IsHighVoltage(void);

#endif
