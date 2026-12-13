#ifndef __WDG_H
#define __WDG_H	

#include "basetypes.h"

void WDG_Init(void);
void WDG_TaskMain(void);
void WDG_Task1ms(void);

void WDG_ManualReload(void);

#endif
