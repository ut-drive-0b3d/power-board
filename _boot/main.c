#include "basetypes.h"
#include "system.h"
#include "utils.h"
#include "condiv_data.h"
#include "HOST_COMM.h"
#include "HW.h"
#include "timer.h"

// ****************************************************************************

void SysTick_Handler(void)              { }


void HOST_COMM_reset_ecu_cb(void)         { }
void HOST_COMM_save_params_cb(void)       { }

volatile u32 main_counter = 0;

// ****************************************************************************

t_UserTimers UserTimers;

static void _update_user_timers(void)
{
  u8 i;
  for (i = 0; i < sizeof(t_UserTimers) / sizeof(u16); i++) 
  {
    u16 *t = (u16*)&UserTimers;
    if ((t[i] > 0) && (t[i] != 0xffff))
      t[i]--;			
  }
}

static void _task_1ms(void)
{
	static u32 counter = 0;
  
  _update_user_timers();
  
  HW_Task1ms();	
  HOST_COMM_UART_Task1ms();
  HOST_COMM_Task1ms();
  
  if (++counter >= 100)
  {
    counter = 0;    
    HW.DIG_OUT.DEBUG_LED = (HW.DIG_OUT.DEBUG_LED) ? 0 : 1;
  }    
}

int main(void)
{	
  static u32 t0 = 0, t1 = 0;  

	NVIC_SetVectorTable(NVIC_VectTab_FLASH, 0);		
	
			
	//NVIC_PriorityGroupConfig(NVIC_PriorityGroup_0); // 0 bit pree, 4 bit subp
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);   // 2 bit pree, 2 bit subp
	  
  // importante il delay iniziale
  // in questo caso circa 1.5 secondi
  // se alimento solo la discovery non ho problemi
  // se alimento tutto capitava che perdava i dati in eeprom !!!
  mDelay(1500);
    
	HW_Init();
  HOST_COMM_Init();
  HOST_COMM_UART_Init();
  TimerInit();
	
        
  // **************************************************************************  

  CONDIV_DATA_Init();

  UserTimers.FlashOpComplete = 0xffff;
  
  if (CONDIV_DATA_IsStayInBoot())
  {
    UserTimers.PowerOnJump = 0xffff;    
  }
  else
  {
    UserTimers.PowerOnJump = 1000;    
  }
  
  CONDIV_DATA_Reset();  

  // **************************************************************************  

  __enable_irq();
       
	while (1)
  {
    main_counter++;
        
    t1 = TimerGet();
    if (t1 != t0)
    {
      t0 = t1;    
      _task_1ms();
    }
    HW_TaskMain();	
    HOST_COMM_UART_TaskMain();
    HOST_COMM_TaskMain();
	      
    if (!UserTimers.PowerOnJump)
    {
      System_StartUserProgram();
      UserTimers.PowerOnJump = 0xffff; // jump fallito -> disabilito il timer
    }
    if (!UserTimers.FlashOpComplete)
    {
      System_Reset();      
    }  
  }  
}
