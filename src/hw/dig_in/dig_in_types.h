#ifndef __DIG_IN_TYPES_H
#define __DIG_IN_TYPES_H

#include "basetypes.h"

typedef struct {
  u32               clk;
  GPIO_TypeDef*     port;
  u16               pin;
  GPIOPuPd_TypeDef  opt; // = GPIO_PuPd_NOPULL, GPIO_PuPd_UP
  u16               debounce_time;
  t_LEVEL           default_level;
  t_ENABLE          button_manager;
} t_DIG_IN_GPIO;

typedef struct {
  u16 trigger_counter;
  t_TRIGGER triggered;  
  u8  current_state;
  u8  pressed;
  u8  long_pressed;
  u16 timer;
  u16 timer_wait;
  u16 timer_wait_long;
} t_DIG_IN_Status;

#endif
