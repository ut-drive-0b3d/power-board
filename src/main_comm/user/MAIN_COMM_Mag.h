#ifndef __MAIN_COMM_MAG_H
#define __MAIN_COMM_MAG_H

#include "basetypes.h"

void MAIN_COMM_MAG_TaskPowerOff(void);  
void MAIN_COMM_MAG_Restart_cb(void);  

void MAIN_COMM_MAG_Init(void);
void MAIN_COMM_MAG_Task1ms(void);

u8 MAIN_COMM_MAG_ReadyToSend(void);
u16 MAIN_COMM_MAG_TransmitMessage(u8 *b);
void MAIN_COMM_MAG_Timeout(u8 cmd);
void MAIN_COMM_MAG_MessageReceived(u8 cmd, u8 *payload, u16 len);
u8 MAIN_COMM_MAG_TxReady(void);

#endif
