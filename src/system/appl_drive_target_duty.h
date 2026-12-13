#ifndef __APPL_DRIVE_TARGET_DUTY_H
#define __APPL_DRIVE_TARGET_DUTY_H	

#include "system.h"
#include "appl_drive_types.h"

// ****************************************************************************

void APPL_DRIVE_TARGET_DUTY_Init(void);
void APPL_DRIVE_TARGET_DUTY_Task1ms(void);

void APPL_DRIVE_TARGET_DUTY_SetValue(u16 value);
void APPL_DRIVE_TARGET_DUTY_SetZERO(void);
void APPL_DRIVE_TARGET_DUTY_SetFastMode(void);
void APPL_DRIVE_TARGET_DUTY_SetSlowMode(t_SlowMode slow_mode);
void APPL_DRIVE_TARGET_DUTY_SetSlowMode_ProtArea(void);
u8   APPL_DRIVE_TARGET_DUTY_IsSlowMode(void);

#endif
