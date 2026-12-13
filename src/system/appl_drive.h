#ifndef __APPL_DRIVE_H
#define __APPL_DRIVE_H

#include "system.h"
#include "EEvar.h"
#include "appl_drive_types.h"

#define DRIVE_PARAMS__NO_STOP_TIME                    0xFFFFFFFF

void APPL_DRIVE_Reset(void);
void APPL_DRIVE_Init(void);
void APPL_DRIVE_Task1ms(void);

// ***

u8   APPL_DRIVE_IsStop(void);
void APPL_DRIVE_ForceCurrentStationId(s8 station_id);
u8   APPL_DRIVE_EvalExtButtons(void);

#endif
