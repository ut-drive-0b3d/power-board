#ifndef __EXT_BUZZER_H
#define __EXT_BUZZER_H	

#include "basetypes.h"
#include "ext_buzzer_types.h"

void EXT_BUZZER_Init(void);
void EXT_BUZZER_Task1ms(void);

// da usare con SetMode: se time uguale a questo valore -> non smette mai di suonare
#define EXT_BUZZER_TIME_INF   0xFFFF

// time: durata del suono in ms
//       massimo valore impostabile: circa 65 secondi
void EXT_BUZZER_SetMode(t_ExtBuzzerMode mode, u16 time_ms);
u8   EXT_BUZZER_IsOff(void);

#define EXT_BUZZER_SetMode_ON()     EXT_BUZZER_SetMode(EBM__ON, EXT_BUZZER_TIME_INF)
#define EXT_BUZZER_SetMode_OFF()    EXT_BUZZER_SetMode(EBM__OFF, 0)

#endif
