#ifndef __DIG_IN_H
#define __DIG_IN_H

#include "system.h"
#include "dig_in_conf.h"

void DIG_IN_Init(void);
void DIG_IN_TaskMain(void);
void DIG_IN_Task1ms(void);
     
// valore non filtrato (lettura diretta del pin)
u8 DIG_IN_Value(t_DIG_IN_Types i);

// valore filtrato con debounce
u8 DIG_IN_IsTriggered(t_DIG_IN_Types i);

// se ho dei pulsanti uso queste funzioni
u8 DIG_IN_IsPressed(t_DIG_IN_Types i);
u8 DIG_IN_IsLongPressed(t_DIG_IN_Types i);

#endif
