#ifndef __BUZZER_IF_H
#define __BUZZER_IF_H	

#include "HW.h"
#include "EEvar.h"
#include "SYSTEM_DATA.h"

// input
#define _TEST_CMD   0 /*SYSTEM_DATA.BuzzerTest*/ // se 1 -> attiva l'uscita (da usare solo per test)

// variabili di stato, intermedie solo per monitor
#define _MODE_VAR   SYSTEM_DATA.BuzzerMode
#define _TIME_VAR   SYSTEM_DATA.BuzzerTime

// output
#define _ON()   HW.PWM_OUT.DUTY_TIM2.CH2 = (EEvar.BUZZER_EN) ? 500 : 0
#define _OFF()  HW.PWM_OUT.DUTY_TIM2.CH2 = 0

#endif
