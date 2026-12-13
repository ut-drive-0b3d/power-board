#ifndef __EXT_BUZZER_TYPES_H
#define __EXT_BUZZER_TYPES_H	

#include "basetypes.h"

// max 4 bit (usato anche nelle station e impostato dall'utente)
// aggiungere sempre in fondo per non dover modificare il tool pc
typedef enum {
  EBM__OFF = 0,
  EBM__ON,
  EBM__PULSED1,     // [ on(0.5s), off(0.5s) ] x 2 + delay 1.0s
  EBM__PULSED2,     // [ on(1.0s), off(0.2s) ] x 5 + delay 5.0s
  EBM__FAST_BEEP,   // [ on(0.2s), off(0.2s) ] x 1 + delay 0.0s
  EBM__SLOW_BEEP,   // [ on(0.5s), off(0.5s) ] x 1 + delay 0.0s
  EBM__COUNT__
} t_ExtBuzzerMode;

#endif
