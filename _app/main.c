#include "basetypes.h"
#include "system.h"
#include "task.h"
#include "Stats.h"
#include "HW.h"
#include "leds.h"
#include "rtc_register.h"
#include "wdg.h"
#include "utils.h"
  
// ****************************************************************************
// ****************************************************************************

// #define WDG_EN

// ****************************************************************************
// ****************************************************************************

const u8 DEBUG_SKIP_STR[] __attribute__ ((section (".flash_info"), used)) = "__DEBUG_SKIP__";

#define TIMER_MAIN_EXEC_RELOAD 500

__IO u8 main_task_fast_on = 0;
__IO u32 main_task_fast_counter = 0;
__IO u32 main_counter = 0;

void SysTick_Handler(void)
{
  main_task_fast_counter++;	
  static u16 m10 = 0;
  static u16 m1000 = 0;
  static u32 prev_task_main_counter = 0;	
	static u16 timer_main_exec = TIMER_MAIN_EXEC_RELOAD;
	static u32 d_min = 0xffffffff, d;
	if (main_task_fast_on) 
  {
    Stats.SysTickReentering++;
    return;
  }
  main_task_fast_on = 1;	 
	Stats.TaskFastCounter++;
	d = Stats.TaskMainCounter - prev_task_main_counter;
	if (d_min > d) d_min = d;
	if (timer_main_exec) timer_main_exec--;
	else
	{
		timer_main_exec = TIMER_MAIN_EXEC_RELOAD;
		Stats.TaskMainExecEvery1ms = d_min;
		d_min = 0xffffffff;
	}
	prev_task_main_counter = Stats.TaskMainCounter; 
	TASK_1ms();
	#ifdef WDG_EN
		WDG_Task1ms();
	#endif
	if (++m10 >= 10)
  {		
    m10 = 0;
		// task 10ms
		Stats.SysTime++;
  }
	if (++m1000 >= 1000)
  {		
    m1000 = 0;
		// task 1s
		Stats.UpTime++;
    RTC_REGISTER_Data->RunningTime++;    
  }
  main_task_fast_on = 0;
}

int main(void)
{ 
  extern const u32 g_pfnVectors[];
  SCB->VTOR = (u32)g_pfnVectors;
  __DSB();
  __ISB();
  TASK_Init(); 
  

  RTC_REGISTER_Data->TurnOnNumber++;

  __enable_irq();

  LEDS_SetMode(LDC__GREEN,	LDM__FAST_BLINK);
  LEDS_SetMode(LDC__YELLOW, LDM__OFF);
	
	//LEDS_WriteHandled(LDC__DEBUG, 0);
  LEDS_SetMode(LDC__DEBUG, 	LDM__3_FAST);   

	#ifdef WDG_EN
		WDG_Init();
	#endif
     
	while (1)
  {
    main_counter++;
		Stats.TaskMainCounter++;    
    TASK_Main();
		#ifdef WDG_EN	
			WDG_TaskMain();
		#endif

  }  
}
