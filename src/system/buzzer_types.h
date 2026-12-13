#ifndef __BUZZER_TYPES_H
#define __BUZZER_TYPES_H	

#include "basetypes.h"

// le prime 4 voci devono restare cosi' in quanto comuni a station !!!
typedef enum {
  BZM__OFF = 0,
  BZM__ON,
  BZM__PULSED1,     // [ on(0.5s), off(0.5s) ] x 2 + delay 1.0s
  BZM__PULSED2,     // [ on(1.0s), off(0.2s) ] x 5 + delay 5.0s
  BZM__FAST_BEEP,   // [ on(0.2s), off(0.2s) ] x 1 + delay 0.0s
  BZM__SLOW_BEEP,   // [ on(0.5s), off(0.5s) ] x 1 + delay 0.0s
  BZM__ERROR,		    // [ on(2.5s), off(0.5s) ] x 2 + delay 0.0s
  BZM__COUNT__
} t_BuzzerMode;

#endif
