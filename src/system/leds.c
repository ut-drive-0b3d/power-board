#include "leds.h"
#include "HW.h"

typedef struct {
  u16 timer1;
  u16 timer0;
  u16 repeat;
  u16 delay;  
} t_Params;

typedef struct {
  t_Params reload;  
  t_Params current; 
  u16 status;
  u8 _handled:1; // solo se a 1 allora viene gestito a da questo modulo
  u8 dummy:7;
  t_LedMode mode;
  u8 *p_cmd;  
} t_Led, *P_Led;

static const u8 *cmds[LDC__COUNT__] = {  
  &HW.DIG_OUT.CMD_OUT3, 
  &HW.DIG_OUT.CMD_OUT4,  
  &HW.DIG_OUT.DEBUG_LED,
  &HW.DIG_OUT.DISCO_LED_ORANGE,
  &HW.DIG_OUT.DISCO_LED_RED,
};

static t_Led _leds[LDC__COUNT__];

void LEDS_WriteHandled(t_LedColor i, u8 value)
{
  _leds[i]._handled = (value) ? 1 : 0;
}
  
void LEDS_Init(void)
{
  u8 i;
  for (i = 0; i < LDC__COUNT__; i++)
  {
    P_Led p = &_leds[i];
    p->reload.timer1   = 0;
    p->reload.timer0   = 0;
    p->reload.repeat   = 0;
    p->reload.delay    = 0;
    p->current.timer1  = 0;
    p->current.timer0  = 0;
    p->current.repeat  = 0;
    p->current.delay   = 0;
    p->status          = 0;
    p->mode            = LDM__OFF;
    p->p_cmd           = (u8*)cmds[i];
    p->_handled         = 1;
  }  
}

static void _handle_led(u8 i)
{
  switch (_leds[i].status)
  {
    default:
    case 0:
      *(_leds[i].p_cmd) = 0;
      break;
    
    case 0xff:
      *(_leds[i].p_cmd) = 1;
      break;
          
    case 1:
      _leds[i].current.timer1 = _leds[i].reload.timer1;
      _leds[i].current.timer0 = _leds[i].reload.timer0;
      _leds[i].current.repeat = _leds[i].reload.repeat - 1;
      _leds[i].current.delay  = _leds[i].reload.delay;
      //
      _leds[i].status = 2;
      break;
      
    case 2:
      *(_leds[i].p_cmd) = 1; //on
      if (_leds[i].current.timer1) _leds[i].current.timer1--;
      else
      {
        _leds[i].current.timer0 = _leds[i].reload.timer0;
        _leds[i].status = 3;
      }
      break;
      
    case 3:
      *(_leds[i].p_cmd) = 0; //off
      if (_leds[i].current.timer0) _leds[i].current.timer0--;
      else if (_leds[i].current.repeat)
      {
        _leds[i].current.repeat--;
        _leds[i].current.timer1 = _leds[i].reload.timer1;
        _leds[i].status = 2;
      }
      else
      {       
        _leds[i].current.delay = _leds[i].reload.delay;
        _leds[i].status = 4;
      }
      break; 
      
    case 4:
      *(_leds[i].p_cmd) = 0; //off
      if (_leds[i].current.delay) _leds[i].current.delay--;
      else
      {
        _leds[i].status = 1;
      }
      break;
  }
}

void LEDS_Task1ms(void)
{
  u8 i;
  for (i = 0; i < LDC__COUNT__; i++)
    if (_leds[i]._handled)
      _handle_led(i);  
}

void LEDS_SetMode(t_LedColor i, t_LedMode mode)
{
  if (!_leds[i]._handled) return;
  
  // Solo se diverso dal modo corrente allora faccio ripartire la macchina a stati.
  // Questo consente di chiamare continuamente la SetMode senza resettare i contatori
  // e senza tener conto dello stato precedente (che prima mi costringeva a chiamare la NOCHANGE)
  if (mode == _leds[i].mode) return;
    
  _leds[i].mode = mode;
  
  switch (mode)
  {
    default:
    case LDM__OFF: 
      _leds[i].status = 0;
      return;
    
    case LDM__ON:
      _leds[i].status = 0xff;
      return;
         
    case LDM__SLOW_BLINK:
      _leds[i].reload.timer1   = 1000;
      _leds[i].reload.timer0   = 1000;
      _leds[i].reload.repeat   = 1;
      _leds[i].reload.delay    = 0;
      break;
      
    case LDM__3_FAST:
      _leds[i].reload.timer1   = 400;
      _leds[i].reload.timer0   = 400;
      _leds[i].reload.repeat   = 3;
      _leds[i].reload.delay    = 1500;
      break;

    case LDM__FAST_BLINK:
      _leds[i].reload.timer1   = 200;
      _leds[i].reload.timer0   = 200;
      _leds[i].reload.repeat   = 1;
      _leds[i].reload.delay    = 0;
      break;      
  } 
  
  // comune a tutti quelli diversi da OFF
  _leds[i].status = 1;  
}
