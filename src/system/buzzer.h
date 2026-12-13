#ifndef __BUZZER_H
#define __BUZZER_H	

#include "buzzer_types.h"

void BUZZER_Init(void);
void BUZZER_Task1ms(void);

// da usare con SetMode: se time uguale a questo valore -> non smette mai di suonare
#define BUZZER_TIME_INF   0xffff

// time: durata del suono in ms
//       massimo valore impostabile: circa 65 secondi
void BUZZER_SetMode(t_BuzzerMode mode, u16 time_ms);

#define BUZZER_SetMode_ON()     BUZZER_SetMode(BZM__ON, BUZZER_TIME_INF)
#define BUZZER_SetMode_OFF()    BUZZER_SetMode(BZM__OFF, 0)
#define BUZZER_SetMode_ERROR()  BUZZER_SetMode(BZM__ERROR, 10 * 1000)

#endif
