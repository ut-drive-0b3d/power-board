#ifndef __ANALOG_INPUT_USER_H
#define __ANALOG_INPUT_USER_H

#include "basetypes.h"

#define _ADC1_BUFFER_SIZE   1
#define _ADC2_BUFFER_SIZE   6
#define _ADC3_BUFFER_SIZE   1 

void ANALOG_INPUT_USER_Process__H_FB(u16 *b);
void ANALOG_INPUT_USER_Process__MUX(u16 *b);
void ANALOG_INPUT_USER_Process__MOTs(u16 *b, u8 len);

void ANALOG_INPUT_USER_Init(void);
void ANALOG_INPUT_USER_Task1ms(void);
void ANALOG_INPUT_USER_TaskMain(void);

#endif
