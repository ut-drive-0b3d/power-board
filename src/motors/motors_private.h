#ifndef __MOTORS_PRIVATE_H
#define __MOTORS_PRIVATE_H

#include "basetypes.h"

typedef enum {
  DRIVER_TYPE__NONE = 0,
	DRIVER_TYPE__free__TLE5205, /* usato per controllare l'attuatore nella prima versione */
  DRIVER_TYPE__free__BTN7970_DOUBLE,
	DRIVER_TYPE__BTN7970_SINGLE,
	DRIVER_TYPE__MC33931	
} t_DriverType;

typedef s16 (*f_calc_current)(void);
#define _F_CALC_CURRENT_NULL   (f_calc_current)0

typedef struct {
  t_DriverType drv_type;
  u16 *in1;
  u16 *in2;
  u8 *en;
  f_calc_current  calc_current_fwd;
  f_calc_current  calc_current_rev;  
} t_MotorConfig, *P_MotorConfig;

#endif
