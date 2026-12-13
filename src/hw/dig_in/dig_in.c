#include "dig_in.h"
#include "dig_in_types.h"
#include "dig_in_conf.h"
#include "dig_in_if.h"

extern const t_DIG_IN_GPIO DIG_IN_GPIO[_DIG_IN_COUNT_];
	
// ************************************************************************************************
// ************************************************************************************************
// ************************************************************************************************

static void _config_GPIO(void)
{
  GPIO_InitTypeDef s;
  u8 i;
  //
  for (i = 0; i < _DIG_IN_COUNT_; i++)
  {
    if (PORT_NULL != DIG_IN_GPIO[i].port)
		{
			RCC_AHB1PeriphClockCmd(DIG_IN_GPIO[i].clk, ENABLE);    
			//
			s.GPIO_Mode   = GPIO_Mode_IN;
			s.GPIO_Speed  = GPIO_Speed_50MHz;
			s.GPIO_OType  = GPIO_OType_PP;    
			s.GPIO_PuPd   = DIG_IN_GPIO[i].opt;
			s.GPIO_Pin    = DIG_IN_GPIO[i].pin;
			GPIO_Init(DIG_IN_GPIO[i].port, &s);
		}
  }
}

void DIG_IN_Init(void)
{
  u8 i;
    
	_config_GPIO();
	
  for (i = 0; i < _DIG_IN_COUNT_; i++)
  {
    _STATUS[i].trigger_counter = 0;
    _STATUS[i].triggered       = NOT_TRIGGERED;
    _STATUS[i].current_state   = 0;
    _STATUS[i].pressed         = 0;
    _STATUS[i].long_pressed    = 0;
    _STATUS[i].timer           = 0;
    _STATUS[i].timer_wait      = 0;
    _STATUS[i].timer_wait_long = 0;
  }
}

#define L(i) (GPIO_ReadInputDataBit(DIG_IN_GPIO[i].port, DIG_IN_GPIO[i].pin) == 0)
#define H(i) (GPIO_ReadInputDataBit(DIG_IN_GPIO[i].port, DIG_IN_GPIO[i].pin) != 0)

void DIG_IN_TaskMain(void)
{
}

static void _buttons_states(void)
{
  u8 i;
  // macchina a stati "stato pulsanti"
  for (i = 0; i < _DIG_IN_COUNT_; i++)
  {
    if (DIG_IN_GPIO[i].button_manager == ON)
    {
      #if 1
      switch (_STATUS[i].current_state)
      {
        default:
        case 0:
          if (H(i))
          {
            // attendo che si chiuda
            _STATUS[i].current_state = 1;        
          }
          break;
        case 1:
          if (L(i))
          {
            // aspetto 100ms prima di dire che c'� stato un fronte di salita
            _STATUS[i].current_state = 2;
            _STATUS[i].timer = 100;
          }
          break;
        case 2:
          if (H(i))
          {
            // mi rimetto in attesa che si chiuda
            // disturbo o pressione troppo veloce
            _STATUS[i].current_state = 1;
          }
          else if (!_STATUS[i].timer)
          {
            // pressione vera
            // guardo cosa succede dopo
            _STATUS[i].current_state = 3;
            _STATUS[i].timer = 2000;
          }
          break;
        case 3:
          if (H(i))
          {
            // rilasciato -> � stato premuto
            // ho 500ms max per leggere lo stato
            _STATUS[i].pressed = 1;
            _STATUS[i].current_state = 1;
            _STATUS[i].timer_wait = 500;
          }
          else if (!_STATUS[i].timer)
          {
            // -> � stato tenuto premuto MOLTO
            // ho 500ms max per leggere lo stato
            _STATUS[i].long_pressed = 1;
            _STATUS[i].current_state = 0;
            _STATUS[i].timer_wait_long = 500;
          }
          break;
      }
      #endif
    }
  }
}

void DIG_IN_Task1ms(void)
{
  u8 i;
	
  // gestione debounce
  for (i = 0; i < _DIG_IN_COUNT_; i++)
  {
    if (PORT_NULL != DIG_IN_GPIO[i].port)
		{
			if ((L(i) && (DIG_IN_GPIO[i].default_level == LEVEL_HIGH)) ||
					(H(i) && (DIG_IN_GPIO[i].default_level == LEVEL_LOW)))
			{
				if (_STATUS[i].trigger_counter < 0xFFFF)
					_STATUS[i].trigger_counter++;
			}
			else
			{
				_STATUS[i].trigger_counter = 0;
			}
			
			_STATUS[i].triggered = (_STATUS[i].trigger_counter >= DIG_IN_GPIO[i].debounce_time) ? TRIGGERED : NOT_TRIGGERED;
		}
  }
  
	_buttons_states();
  
	// contatori dei timer
  for (i = 0; i < _DIG_IN_COUNT_; i++)
  {
    if (_STATUS[i].timer) _STATUS[i].timer--;
    
		if (DIG_IN_GPIO[i].button_manager == ON)
    {
      if (_STATUS[i].timer_wait) 
        _STATUS[i].timer_wait--;
      else 
        _STATUS[i].pressed = 0;
    
			if (_STATUS[i].timer_wait_long) 
        _STATUS[i].timer_wait_long--;
      else 
        _STATUS[i].long_pressed = 0;    
    }
  }
}

// ************************************************************************************************

u8 DIG_IN_Value(t_DIG_IN_Types i)
{
  return H(i);
}

u8 DIG_IN_IsTriggered(t_DIG_IN_Types i)
{
  return _STATUS[i].triggered;
}

u8 DIG_IN_IsPressed(t_DIG_IN_Types i)
{
  if (_STATUS[i].pressed)
  {
    _STATUS[i].pressed = 0;
    return 1;
  }
  return 0;
}

u8 DIG_IN_IsLongPressed(t_DIG_IN_Types i)
{
  if (_STATUS[i].long_pressed)
  {
    _STATUS[i].long_pressed = 0;
    return 1;
  }
  return 0;
}
