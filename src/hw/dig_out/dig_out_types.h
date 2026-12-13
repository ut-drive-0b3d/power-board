#ifndef __DIG_OUT_TYPES_H
#define __DIG_OUT_TYPES_H

#include "basetypes.h"

typedef struct {
  u32             clk;
  GPIO_TypeDef*   port;
  u16             pin;
  u8              default_value;
	u8              enable;
} t_DIG_OUT_GPIO;

#endif
