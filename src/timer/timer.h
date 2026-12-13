#ifndef __TIMER_H
#define __TIMER_H

#include "system.h"

void       TimerInit(void);
void       TimerUpdate(void);
blt_int32u TimerGet(void);
void       TimerReset(void);

#endif
