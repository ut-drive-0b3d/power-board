#ifndef __HUB_MOTOR_H
#define __HUB_MOTOR_H

#include "basetypes.h"
#include "hub_motor_types.h"

void HUB_MOTOR_Init(void);
void HUB_MOTOR_TaskMain(void);
void HUB_MOTOR_Task1ms(void);

void HUB_MOTOR_Start(t_HubMotorDir dir);
void HUB_MOTOR_Stop(void);
u8   HUB_MOTOR_IsMoving(void);

u8 	 HUB_MOTOR_IsEndOfTravel(void);
void HUB_MOTOR_ClearResult(void);
u8   HUB_MOTOR_HasResult(void);
t_HubMotorResult 
     HUB_MOTOR_GetResult(void);

#endif
