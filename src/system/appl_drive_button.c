#include "appl_drive_button.h"
#include "SYSTEM_DATA.h"
#include "spi_mux.h"

#define TIMER_IGNORE_BUTTONS_RELOAD 500
static u16 _timer_ignore_buttons = 0;
static volatile t_DriveUserFlags *const user_flags = &SYSTEM_DATA.DriveParams.UserFlags;

// ***

u8 APPL_DRIVE_BUTTON_IsCalibButton(void)
{
	switch (EEvar.CalibButton)
	{
		default:
		case CALIB_BUTTON__BIG_LONG_PRESS:
			return MUX_IN_BigButton_LongPressed(2500);
		
		case CALIB_BUTTON__SMALL_LONG_PRESS:
			return MUX_IN_SmallButton_LongPressed(2500);
		
		case CALIB_BUTTON__DISABLED:
			return 0;
	}
}

u8 APPL_DRIVE_BUTTON_IsBackTo0(void)
{
  if (EEvar.CalibButton == CALIB_BUTTON__BIG_LONG_PRESS) return 0; // in questo caso non e' disponibile il tasto per tornare alla 0
  return MUX_IN_BigButton_LongPressed(10000); 
}

u8 APPL_DRIVE_BUTTON_IsExtB1(void)
{
  u8 n = user_flags->Bits.ExtB1;
  if (n)
    user_flags->Bits.ExtB1 = 0;
  n += MUX_IN_ExtButton1_Pressed();  
	if (!n) return 0;
  // questo lo faccio dopo per così ho cancellato anche i flag !!!
  if (_timer_ignore_buttons) return 0;
  _timer_ignore_buttons = TIMER_IGNORE_BUTTONS_RELOAD;
  return 1;
}

u8 APPL_DRIVE_BUTTON_IsExtB2(void)
{
  u8 n = user_flags->Bits.ExtB2;
  if (n)
    user_flags->Bits.ExtB2 = 0;
  n += MUX_IN_ExtButton2_Pressed();  
	if (!n) return 0;
  // questo lo faccio dopo per così ho cancellato anche i flag !!!
  if (_timer_ignore_buttons) return 0;
  _timer_ignore_buttons = TIMER_IGNORE_BUTTONS_RELOAD;
  return 1;
}

u8 APPL_DRIVE_BUTTON_IsStart(void)
{
  u8 n = user_flags->Bits.Start;
  if (n)
    user_flags->Bits.Start = 0;
  n += MUX_IN_BigButton_Pressed();  
	if (!n) return 0;
  // questo lo faccio dopo per così ho cancellato anche i flag !!!
  if (_timer_ignore_buttons) return 0;
  _timer_ignore_buttons = TIMER_IGNORE_BUTTONS_RELOAD;
  return 1;
}

u8 APPL_DRIVE_BUTTON_IsStop(void)
{
  u8 n = user_flags->Bits.Stop;
  if (n)
    user_flags->Bits.Stop = 0;
	n += MUX_IN_BigButton_Pressed();
  if (!n) return 0;
  // questo lo faccio dopo per così ho cancellato anche i flag !!!
  if (_timer_ignore_buttons) return 0;
  _timer_ignore_buttons = TIMER_IGNORE_BUTTONS_RELOAD;
  return 1;
}

// ***

void APPL_DRIVE_BUTTON_Reset(void)
{
  _timer_ignore_buttons = TIMER_IGNORE_BUTTONS_RELOAD;

  // cancello flag in sospeso  
  APPL_DRIVE_BUTTON_IsStart(); 
  APPL_DRIVE_BUTTON_IsExtB1();
  APPL_DRIVE_BUTTON_IsExtB2();
  APPL_DRIVE_BUTTON_IsBackTo0();
}

void APPL_DRIVE_BUTTON_Init(void)
{
  APPL_DRIVE_BUTTON_Reset();
}

void APPL_DRIVE_BUTTON_Task1ms(void)
{
  if (_timer_ignore_buttons) _timer_ignore_buttons--;
}
