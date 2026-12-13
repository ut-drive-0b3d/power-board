#include "ext_buzzer.h"
#include "ext_buzzer_if.h"

static u16 _status = 0;

static u16 T1  = 0;
static u16 T0  = 0;
static u16 R   = 0;
static u16 D   = 0;

static u16 _t1 = 0;
static u16 _t0 = 0;
static u16 _r  = 0;
static u16 _d  = 0;

void EXT_BUZZER_Init(void)
{
  _TIME_VAR = 0;
  _MODE_VAR = EBM__OFF;
    
  _TEST_CMD = 0;
  _TRIGGER_STOP_CMD = 0;

  _OFF();
  
  _status = 0;  
} 

void EXT_BUZZER_Task1ms(void)
{
  if (_TEST_CMD)
  {
    _ON();
    return;
  }
  
  if (_TRIGGER_STOP_CMD)
  {
    _TRIGGER_STOP_CMD = 0;
    EXT_BUZZER_SetMode(EBM__OFF, 0);
  }

  if (_TIME_VAR != EXT_BUZZER_TIME_INF) 
  {
    if (_TIME_VAR > 0)
    {
      _TIME_VAR--;
    }
    else
    {
      // scaduto il tempo fermo tutto
      EXT_BUZZER_SetMode(EBM__OFF, 0);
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

u8 EXT_BUZZER_IsOff(void)
{
  return (_MODE_VAR == EBM__OFF);
}

// time: durata del suono in ms
void EXT_BUZZER_SetMode(t_ExtBuzzerMode mode, u16 time_ms)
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
    _MODE_VAR = EBM__OFF;
  }
  else
  {
    _TIME_VAR = (time_ms != EXT_BUZZER_TIME_INF) ? time_ms - 1 : EXT_BUZZER_TIME_INF;
    if (_MODE_VAR == mode) return; // se sta gia' suonando cosi' allora esco (dopo aver aggiornato il tempo)
    _MODE_VAR = mode;
  }
  
  switch (_MODE_VAR)
  {
    default:
    case EBM__OFF: 
      _status = 0;
      return;
    
    case EBM__ON:
      _status = 0xff;
      return;
         
    case EBM__PULSED1:
      T1 = 250;
      T0 = 250;
      R  = 2;
      D  = 1000;
      break;
      
    case EBM__PULSED2:
      T1 = 1000;
      T0 = 200;
      R  = 5;
      D  = 5000;
      break;

    case EBM__FAST_BEEP:
      T1 = 200;
      T0 = 200;
      R  = 1;
      D  = 0;
      break;
      
    case EBM__SLOW_BEEP:
      T1 = 500;
      T0 = 500;
      R  = 1;
      D  = 0;
      break;		
  } 
  
  // comune a tutti quelli diversi da OFF, ON
  _status = 1;
}
