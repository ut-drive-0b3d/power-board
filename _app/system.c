#include "system.h"
#include "SYSTEM_DATA.h"
#include "condiv_data.h"
#include "utils.h"
#include "HOST_COMM.h"
#include "Stats.h"
#include "EEvar.h"

                                        //0123456 -> 7 byte + 1 byte (terminatore)
const u8 SYSTEM_NAME[SYSTEM_NAME_SIZE] = "UTdrvB3";
// versione 1: "UTdrive" -> nome da visualizzare "UTdrive  "
// versione 2: "UTdrvB0" -> nome da visualizzare "UTdrive B"
// versione 3: "UTdrvB2" -> nome da visualizzare "UTdrive B 2.0"

const u8 SW_VERSION[SW_VERSION_SIZE] __attribute__((section(".flash_sw_version"))) = SW_VERSION_STR;
 

// ********************************************************************************************
 
 
 
 

void System_Init(void)
{  
  RCC_ClocksTypeDef RCC_Clocks;
    
    
  //SOLO SE NON HO IL BOOT !!!
	//NVIC_SetVectorTable(NVIC_VectTab_FLASH, 0);		

  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);   // 2 bit pree, 2 bit subp
    
  // https://my.st.com/public/STe2ecommunities/mcu/Lists/cortex_mx_stm32/Flat.aspx?RootFolder=%2Fpublic%2FSTe2ecommunities%2Fmcu%2FLists%2Fcortex_mx_stm32%2FFreeze%20timers%20in%20breakpoints&FolderCTID=0x01200200770978C69A1141439FE559EB459D7580009C4E14902C3CDE46A77F0FFD06506F5B&currentviews=533
  DBGMCU->APB1FZ = 0;
  DBGMCU_APB1PeriphConfig(DBGMCU_IWDG_STOP, ENABLE); 
  

  // importante il delay iniziale
  // in questo caso circa 1.5 secondi
  // se alimento solo la discovery non ho problemi
  // se alimento tutto capitava che perdava i dati in eeprom !!!
  mDelay(1500);
  
  
  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_CRC, ENABLE); // enable CRC clock
    
  NVIC_SetPriority(SysTick_IRQn, 0);
  RCC_GetClocksFreq(&RCC_Clocks);
  SysTick_Config(RCC_Clocks.HCLK_Frequency / 1000); // enable SysTick
    
  // ***
  
  CONDIV_DATA_Init();

  SYSTEM_DATA.ResetEcuFlag = 0;
  SYSTEM_DATA.SaveParamsFlag = SAVE_VALUE__NONE;

}

// ********************************************************************************************

#define RESET_ECU_SET_VALUE     0x4B

void System_SaveParams(void) { SYSTEM_DATA.SaveParamsFlag = SAVE_VALUE__GO; }

void HOST_COMM_reset_ecu_cb(void)         { SYSTEM_DATA.ResetEcuFlag = RESET_ECU_SET_VALUE; }
void HOST_COMM_save_params_cb(void)       { System_SaveParams(); }

// ********************************************************************************************

void System_Reset(void)
{
  // disable irqs... is it really necessary?
  __disable_irq();
  // restart system
  NVIC_SystemReset();
  // should be never in here
  while (1);
}

void System_TaskMain(void)
{
  if (SYSTEM_DATA.SaveParamsFlag == SAVE_VALUE__GO)
  {
    __IO u32 i;
    SYSTEM_DATA.SaveParamsFlag = SAVE_VALUE__NONE;
    __disable_irq();
    for (i = 0; i < 0x000fffff; i++) 
    {
      __NOP();
    }
    EEvar_Save();
    Stats.EEvar_SaveCounter++;
    for (i = 0; i < 0x000fffff; i++) 
    {
      __NOP();
    }
    __enable_irq();  
  }

  if (SYSTEM_DATA.ResetEcuFlag == RESET_ECU_SET_VALUE)
  {
    SYSTEM_DATA.ResetEcuFlag = 0;
    // flag "stay in boot" + reset
    CONDIV_DATA_SetStayInBoot();        
    System_Reset();
  }
}
