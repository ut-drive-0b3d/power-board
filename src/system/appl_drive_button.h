#ifndef _APPL_DRIVE_BUTTON_H
#define _APPL_DRIVE_BUTTON_H

#include "system.h"
#include "EEvar.h"

u8 APPL_DRIVE_BUTTON_IsCalibButton(void);
u8 APPL_DRIVE_BUTTON_IsExtB1(void);
u8 APPL_DRIVE_BUTTON_IsExtB2(void);
u8 APPL_DRIVE_BUTTON_IsStart(void);
u8 APPL_DRIVE_BUTTON_IsStop(void);
u8 APPL_DRIVE_BUTTON_IsBackTo0(void);

void APPL_DRIVE_BUTTON_Reset(void);

void APPL_DRIVE_BUTTON_Init(void);
void APPL_DRIVE_BUTTON_Task1ms(void);

#endif
