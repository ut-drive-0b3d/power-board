#include "buzzer.h"
#include "buzzer_if.h"

static u16 _status  = 0;

static u16 T1  = 0;
static u16 T0  = 0;
static u16 R   = 0;
static u16 D   = 0;

static u16 _t1 = 0;
static u16 _t0 = 0;
static u16 _r  = 0;
static u16 _d  = 0;

void BUZZER_Init(void)
{
  _TIME_VAR = 0;
  _MODE_VAR = BZM__OFF;

  _OFF();
  
  _status = 0;  
}

void BUZZER_Task1ms(void)
{
  if (_TEST_CMD)
  {
    _ON();
    return;
  }
  
  if (_TIME_VAR != BUZZER_TIME_INF) 
  {
    if (_TIME_VAR > 0)
    {
      _TIME_VAR--;
    }
    else
    {
      // scaduto il tempo fermo tutto
      BUZZER_SetMode(BZM__OFF, 0);
    }
  }

  switch (_status)
  {
    default:
    case 0:
      _OFF();
      break;
    
    case 0xff:
      _ON();
      break;
      
    case 1:
      _t1 = T1;      
      _t0 = T0;
      _r = R - 1;
      _d = D;
      _status = 2;      
      break;
      
    case 2:
      _ON();
      if (_t1) _t1--;
      else
      {
        _t0 = T0;
        _status = 3;
      }
      break;
      
    case 3:
      _OFF();
      if (_t0) _t0--;
      else if (_r)
      {
        _r--;
        _t1 = T1;
        _status = 2;
      }
      else
      {       
        _d = D;
        _status = 4;
      }
      break; 
      
    case 4:
      _OFF();
      if (_d) _d--;
      else
      {
        _status = 1;
      }
      break;
  }
}

// time: durata del suono in ms
void BUZZER_SetMode(t_BuzzerMode mode, u16 time_ms/*, u8 ignore_next_set_until_done !!! da implementare*/)
{
  if (_TEST_CMD)
  {
    // sono in modalita' test
    // esco senza fare nulla
    return;
  }
  
	if (time_ms == 0) 
  {
    _TIME_VAR = 0;
    _MODE_VAR = BZM__OFF;
  }
  else
  {
    _TIME_VAR = (time_ms != BUZZER_TIME_INF) ? time_ms - 1 : BUZZER_TIME_INF;
    if (_MODE_VAR == mode) return; // se sta gia' suonando in questo modo allora esco (dopo aver aggiornato il tempo)
    _MODE_VAR = mode;
  }
  
  switch (_MODE_VAR)
  {
    default:
    case BZM__OFF: 
      _status = 0;
      return;
    
    case BZM__ON:
      _status = 0xff;
      return;
         
    case BZM__PULSED1:
      T1 = 250;
      T0 = 250;
      R  = 2;
      D  = 1000;
      break;
      
    case BZM__PULSED2:
      T1 = 1000;
      T0 = 200;
      R  = 5;
      D  = 5000;
      break;

    case BZM__FAST_BEEP:
      T1 = 200;
      T0 = 200;
      R  = 1;
      D  = 0;
      break;
      
    case BZM__SLOW_BEEP:
      T1 = 500;
      T0 = 500;
      R  = 1;
      D  = 0;
      break;
		
		case BZM__ERROR:
      T1 = 2500;
      T0 = 500;
      R  = 2;
      D  = 0;
      break;
  } 
  
  // comune a tutti quelli diversi da OFF, ON
  _status = 1;
}
