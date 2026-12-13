#ifndef __MAIN_COMM_UART_SETUP_H
#define __MAIN_COMM_UART_SETUP_H

#include "basetypes.h"

void MAIN_COMM_UART_Setup(u32 bps);

u8   MAIN_COMM_UART_DMA_IsRxComplete(void);
void MAIN_COMM_UART_DMA_Start(u8 *b /* deve essere possibile fare il cast a u32* !!! */, u16 bytes_to_read);
void MAIN_COMM_UART_DMA_Stop(void);
void MAIN_COMM_UART_DMA_Init(void);

#endif
