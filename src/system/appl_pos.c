#include "appl_pos.h"
#include "system.h"
#include "SYSTEM_DATA.h"
#include "EEvar.h"
#include "MAIN_COMM_Helper.h"

#define _P          SYSTEM_DATA.DriveParams

#define _TIM_OUT    SYSTEM_DATA.TimerOutRange
#define _TIM_FAR    SYSTEM_DATA.TimerFarFromZero
#define _TIM_TWO		SYSTEM_DATA.TimerTwoAree
#define _TIM_BIG		SYSTEM_DATA.TimerBigArea
#define _TIM_PRE		SYSTEM_DATA.TimerPreMagArea

// ************************************************************************************************

#define TIME_BASE                   10              // ms

#define TIMER_OUT_RELOAD          1500 / TIME_BASE  // timeout per avere outrange
#define TIMER_FAR_RELOAD           250 / TIME_BASE  // timeout per dire che sono lantano dal centro
#define TIMER_TWO_RELOAD            80 / TIME_BASE  // timeout per dire che ho trovato 2 aree
#define TIMER_BIG_RELOAD            80 / TIME_BASE  // timeout per dire che ho trovato una big area
#define TIMER_PRE_RELOAD            80 / TIME_BASE  // timeout per dire che ho trovato una "timeout mag area"

#define TIMER_MOVE_RELOAD         2000 / TIME_BASE
static u16 _timer_move = 0;

#define POS_FAR_TH                 150              // soglia che mi dice se sono lantano dal centro
	
// ************************************************************************************************

static void _update_pos()
{
  s16 x0    = MAIN_COMM_Helper_GetStatusAreaX(0);
	s16 x1    = MAIN_COMM_Helper_GetStatusAreaX(1); 
  s32 area0 = MAIN_COMM_Helper_GetStatusAreaValue(0);
  s32 area1 = MAIN_COMM_Helper_GetStatusAreaValue(1);

	if (_timer_move) _timer_move--;
  
	if ((area0 < (s32)EEvar.ValidMagAreaTh) && (area1 < (s32)EEvar.ValidMagAreaTh))
  {
    _timer_move = TIMER_MOVE_RELOAD;
  
		if (!_P.ForkDir) // KEEP RIGHT
    {
      _P.MainArea = (x0 < x1) ? area0 : area1;
      _P.SensorPos = (x0 < x1) ? x0    : x1;			
    }
    else
    {      
			_P.MainArea = (x0 < x1) ? area1 : area0;
      _P.SensorPos = (x0 < x1) ? x1    : x0;
    }
    _P.SensorOutRange = 0;
  }
  else if (area0 < (s32)EEvar.ValidMagAreaTh)
  {
    _P.MainArea = area0;
		_P.SensorPos = x0; 
		_P.SensorOutRange = 0;
  }
  else if (area1 < (s32)EEvar.ValidMagAreaTh)
  { 
    _P.MainArea = area1;
    _P.SensorPos = x1; 
		_P.SensorOutRange = 0;
  }
  /* else if (RPIGet0.valid)
  {
    // uso la pos dal sistema di guida esterno
    _P.MainArea = (s32)EEvar.ValidMagAreaTh - 1;
    _P.SensorPos = RPIGet0.mag_pos; 
		_P.SensorOutRange = 0;

    // questo per fare in modo di non valutare la cond "2 aree valide sotto la scheda"
    area0 = 0;
    area1 = 0;
  } */
  else
  {
    // nessun area valida
    _P.MainArea = 0;
    _P.SensorPos = 0;
    _P.SensorOutRange = 1;
  }
  
	if (!_P.SensorOutRange && _timer_move)
  {
    if      (EEvar.DriveForkShift < -400) EEvar.DriveForkShift = -400;
    else if (EEvar.DriveForkShift >  400) EEvar.DriveForkShift =  400;
    //
    if (!_P.ForkDir) // KEEP RIGHT
    {
      _P.SensorPos -= EEvar.DriveForkShift; // tipico 100 (sposta il centro di circa 10cm)
    }
    else
    {
      _P.SensorPos += EEvar.DriveForkShift;
    }
  }
  
  // ** eval big area
	if (_P.MainArea < (s32)EEvar.BigMagAreaTh)
  {
    if (_TIM_BIG) 
      _TIM_BIG--;
  }
  else
  {
    _TIM_BIG = TIMER_BIG_RELOAD;
  }

  // ** eval pre mag area
  if (EEvar.PreTagMagAreaTh == 0)
  {
    // se non impostato o 0 --> ignoro questa info
    _TIM_PRE = TIMER_PRE_RELOAD;
  }
	else if (_P.MainArea < (s32)EEvar.PreTagMagAreaTh)
  {
    if (_TIM_PRE) 
      _TIM_PRE--;
  }
  else
  {
    _TIM_PRE = TIMER_PRE_RELOAD;
  }

  // ** eval outrange
  if (_P.SensorOutRange)
  {
    if (_TIM_OUT) 
      _TIM_OUT--;
  }
  else
  {
    _TIM_OUT = TIMER_OUT_RELOAD;
  }

  // ** eval farfromzero
  if ((_P.SensorPos >  POS_FAR_TH) ||
      (_P.SensorPos < -POS_FAR_TH))  
  {
    if (_TIM_FAR) 
      _TIM_FAR--;
  }
  else
  {
    _TIM_FAR = TIMER_FAR_RELOAD;
  }

  // ** eval two aree
  // se entrambe sono sotto alla soglia -> decremento il timer
	// quando arriva a 0 -> confermo che ho trovato 2 aree
	if ((area0 < (s32)EEvar.ValidMagAreaTh) && (area1 < (s32)EEvar.ValidMagAreaTh))
  {
    if (_TIM_TWO) 
      _TIM_TWO--;
  }
  else
  {
    _TIM_TWO = TIMER_TWO_RELOAD;
  }
}

// ************************************************************************************************

// rimane vero fino a che mi trovo nella "big area"
u8 APPL_POS_IsBigArea(void)
{
  return (!_TIM_BIG);
}

u8 APPL_POS_IsPreTagArea(void)
{
  return (!_TIM_PRE);
}

u8 APPL_POS_IsOutRange(void)
{
  return (!_TIM_OUT);
}

u8 APPL_POS_IsFarFromZero(void)
{
  return (!_TIM_FAR);
}

u8 APPL_POS_IsTwoAree(void)
{
  return (!_TIM_TWO);
}

// ************************************************************************************************

void APPL_POS_Init(void)
{
  //
  _TIM_OUT = TIMER_OUT_RELOAD;
  _TIM_FAR = TIMER_FAR_RELOAD;
  _TIM_TWO = TIMER_TWO_RELOAD;
	_TIM_BIG = TIMER_BIG_RELOAD;
	_TIM_PRE = TIMER_PRE_RELOAD;
  //
  _timer_move = 0;
  //
  _P.SensorPos = 0;
  _P.SensorOutRange = 1;  
}

void APPL_POS_Task1ms(void)
{
  static u8 t = 0;
	
  // aggiorno ogni x ms in quanto i dati arrivano non cos� velocemente
  if (++t >= TIME_BASE)
  {
    t = 0;		
    _update_pos();    
  }
}
