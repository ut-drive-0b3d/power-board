#ifndef __ANALOG_INPUT_CONF_H
#define __ANALOG_INPUT_CONF_H

#include "basetypes.h"

typedef struct {
/* ADC2 */ u16 MOT1_REV;
/* ADC2 */ u16 MOT1_FWD;
/* ADC2 */ u16 MOT2_REV;
/* ADC2 */ u16 MOT2_FWD;
/* ADC2 */ u16 MOT1_ALLEGRO;
/* ADC2 */ u16 MOT2_ALLEGRO;
/* ADC3 */ u16 MUX;
/* ADC1 */ u16 H_FB;
} t_AN_IN;

#endif
