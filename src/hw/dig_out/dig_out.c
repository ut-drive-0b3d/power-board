#include "dig_out.h"
#include "dig_out_types.h"
#include "dig_out_conf.h"
#include "dig_out_if.h"
#include "HW.h"

extern t_HW HW;
#define _CMD   ((u8*)&HW.DIG_OUT)

extern const t_DIG_OUT_GPIO DIG_OUT_GPIO[_DIG_OUT_COUNT_];

static u8 _prev_cmd[_DIG_OUT_COUNT_];

// ***

void DIG_OUT_On(t_DIG_OUT_Types i)
{
  _CMD[i] = 1;
  _prev_cmd[i] = _CMD[i];
  
  if (DIG_OUT_GPIO[i].enable)
    DIG_OUT_GPIO[i].port->BSRRL = DIG_OUT_GPIO[i].pin;
}

void DIG_OUT_Off(t_DIG_OUT_Types i)
{
  _CMD[i] = 0;
  _prev_cmd[i] = _CMD[i];
  
  if (DIG_OUT_GPIO[i].enable)
    DIG_OUT_GPIO[i].port->BSRRH = DIG_OUT_GPIO[i].pin;
}

void DIG_OUT_Toggle(t_DIG_OUT_Types i)
{
  _CMD[i] = (_CMD[i]) ? 0 : 1;
  _prev_cmd[i] = _CMD[i];
  
  if (DIG_OUT_GPIO[i].enable)
    DIG_OUT_GPIO[i].port->ODR ^= DIG_OUT_GPIO[i].pin;
}

// ***

void DIG_OUT_Init(void)
{
  GPIO_InitTypeDef s;  
	u8 i;
  
	s.GPIO_Mode  = GPIO_Mode_OUT;
  s.GPIO_OType = GPIO_OType_PP;
  s.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  s.GPIO_Speed = GPIO_Speed_50MHz;  
  
  // configuro i pin
	for (i = 0; i < _DIG_OUT_COUNT_; i++)
  {
    if (DIG_OUT_GPIO[i].enable)
    {
      // Enable the GPIO Clock
      RCC_AHB1PeriphClockCmd(DIG_OUT_GPIO[i].clk, ENABLE);  
      // Configure the GPIO pin
      s.GPIO_Pin = DIG_OUT_GPIO[i].pin;
      GPIO_Init(DIG_OUT_GPIO[i].port, &s);
    }
  }  
  
  // setto il valore di default
	for (i = 0; i < _DIG_OUT_COUNT_; i++)
  {
    if (DIG_OUT_GPIO[i].default_value)
      DIG_OUT_On((t_DIG_OUT_Types)i);
    else
      DIG_OUT_Off((t_DIG_OUT_Types)i);
  }
}

void DIG_OUT_Task1ms(void)
{
	u8 i;
	for (i = 0; i < _DIG_OUT_COUNT_; i++)
  {
    if (_CMD[i] != 0) 
    {
      // importante: forzo questo valore
      // se dall'esterno mi settano 2 -> sar� sempre diverso da _prev_cmd
      _CMD[i] = 1;
    }
    if (_prev_cmd[i] != _CMD[i])
    {
      if (_CMD[i]) 
        DIG_OUT_On((t_DIG_OUT_Types)i);
      else
        DIG_OUT_Off((t_DIG_OUT_Types)i);
    }
  }
}
