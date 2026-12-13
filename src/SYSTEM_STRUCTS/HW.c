#include "system.h"
#include "HW.h"
#include "dig_out.h"
#include "dig_in.h"
#if (IS_BOOT == 0)
#include "pwm_out.h"
#include "analog_input.h"
#endif

__attribute__ ((section (".section_hw"))) t_HW HW;

void HW_Init(void)
{
	u16 i;  
	u8 *p = (U8*)&HW;
	for (i = 0; i < sizeof(HW); i++) 
	{				
			p[i] = 0;                    
	}

	DIG_OUT_Init();
	DIG_IN_Init();
	
	#if (IS_BOOT == 0)
		ANALOG_INPUT_Init();
    PWM_OUT_Init();		  
	#endif
}

void HW_Task1ms(void)
{	
	DIG_OUT_Task1ms();
	DIG_IN_Task1ms();
	
	#if (IS_BOOT == 0)
		ANALOG_INPUT_Task1ms();
    PWM_OUT_Task1ms();		  
	#endif
}

void HW_TaskMain(void)
{
	DIG_IN_TaskMain();
	
	#if (IS_BOOT == 0)
		ANALOG_INPUT_TaskMain();
		PWM_OUT_TaskMain();		  
	#endif
}
