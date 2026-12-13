#ifndef __SYSTEM_DATA_H
#define __SYSTEM_DATA_H

#include "SYSTEM_DATA_types.h"

extern t_SYSTEM_DATA SYSTEM_DATA;

void SYSTEM_DATA_Init(void);
void SYSTEM_DATA_Task1ms(void);

void SYSTEM_DATA_Set_MainCommStatusFlags(t_MAIN_COMM_Status_Flags flags);
void SYSTEM_DATA_Set_LastReceivedTagCode(u8 *tag_code);
void SYSTEM_DATA_Set_MagBoardCmd_UpdateOffset(void);

#endif
