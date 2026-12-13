#ifndef __LASER_H
#define __LASER_H	

#include "laser_types.h"

void LASER_Power(t_ENABLE en);
u8   LASER_Is_ProtectedAreaDetected(void);
u8   LASER_Is_WarningAreaDetected(void);

void LASER_Init(void);
void LASER_Task1ms(void);

#endif
