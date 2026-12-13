#ifndef __SPI_MUX_LOW_H
#define __SPI_MUX_LOW_H

#include "system.h"

void LIS302DL_LowLevel_Init(void);
void LIS302DL_Write(u8 cmd, u8 set0, u8 set1, u8 *status);
void LIS302DL_Write2(u8 cmd, u8 set0, u8 set1);

#endif 
