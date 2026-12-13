#ifndef __DIG_IN_CONF_H
#define __DIG_IN_CONF_H

#include "basetypes.h"
#include "dig_in_types.h"

#define DEFAULT_DEBOUNCE_TIME 100 // in ms

typedef enum 
{
  DIG_IN__SENSOR_OC,      // PE2  - over current on TPS2068D (attivo basso)
	DIG_IN__H_POWER_ST,     // PD12 - status pin dell'high-side che comanda l'uscita H
  DIG_IN__H_SF,    				// PD15 - status dell�H-bridge che comanda l'attuatore
  DIG_IN___FREE0,
  _DIG_IN_COUNT_
} t_DIG_IN_Types;

typedef struct {
  t_DIG_IN_Status SENSOR_OC;  
  t_DIG_IN_Status H_POWER_ST;
  t_DIG_IN_Status H_SF;
  t_DIG_IN_Status _free0;
} t_DIG_IN;

#endif
