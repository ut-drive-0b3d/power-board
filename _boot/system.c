#include "system.h"
#include "timer.h"
#include "Checksum16.h"
#include "HOST_COMM.h"

// ********************************************************************************************

                                                                               //0123456
__attribute__ ((section (".flash_system_name"), used)) const u8 SYSTEM_NAME[] = "UTdrvB3";
__attribute__ ((section (".flash_boot_version"), used)) const u8 SW_VERSION[] = SW_VERSION_STR;

void wd_ping(void)
{
  // usato da flash.c
}

// ********************************************************************************************

typedef struct 
{
  union {
    struct {
      u16 FlashInfoCheckSum;    	// crc16 di questa parte di flash
      u16 dummy0;
      u32 ProgrammingDate; 	    	// 4 byte che contengono la data e l'ora di programmazione
      u32 ProgramSize;	  	    	// dimensioni del programma
      u16 ProgramCheckSum;	    	// crc16 del programma
      u16 dummy1;          
    };
    u8 byte_array[0x200];
  };
} t_FlashInfo, *P_FlashInfo;
t_FlashInfo FlashInfo;

// ********************************************************************************************

static void __attribute__((naked, noreturn)) s_jump_to(uint32_t appaddr)
{
  /* Do not access the bootloader's stack after loading the application's MSP. */
  __asm volatile("ldr r1, [r0]\n"
                 "ldr r2, [r0, #4]\n"
                 "msr msp, r1\n"
                 "bx r2");
}
static void _load_flash_info(void)
{
	u16 i;
	for (i = 0; i < sizeof(t_FlashInfo); i++)
		((u8*)(&FlashInfo))[i] = *(u8*)(USER_FLASH_ADDR + i);
}
static u8 _is_flash_info_correct(void)
{
  u32 crc = Checksum16_Calculate((const u8*)(USER_FLASH_ADDR+2), sizeof(t_FlashInfo)-2);
  return (crc == FlashInfo.FlashInfoCheckSum);  
}
static u8 _is_program_correct(void)
{
  if (FlashInfo.ProgramSize > APPLICATION_MAX_SIZE) return 0;
  if (FlashInfo.ProgramSize == 0) return 0;
  u32 crc = Checksum16_Calculate((const u8*)APPLICATION_ADDR, FlashInfo.ProgramSize);
	return (crc == FlashInfo.ProgramCheckSum);
}
//                           01234567890123
const u8 DEBUG_SKIP_STR[] = "__DEBUG_SKIP__";
static u8 _is_debug(void)
{
  __IO u8 i;
  __IO u8 *p = (u8*)(USER_FLASH_ADDR);
  //u8 len = strlen(DEBUG_SKIP_STR);
  for (i = 0; i < 14; i++)
  {
    if (p[i] != DEBUG_SKIP_STR[i])
    {
      return 0;
    }
  }
  return 1;
}
u8 System_UserProgramValid(void)
{
  const u32 *vectors = (const u32 *)APPLICATION_ADDR;
  u32 stack = vectors[0];
  u32 reset = vectors[1];
  if (stack <= 0x20000000U || stack > 0x20020000U || (stack & 7U) ||
      !(reset & 1U) || reset < APPLICATION_ADDR || reset >= APPLICATION_ADDR + APPLICATION_MAX_SIZE)
    return 0;

  if (_is_debug())
    return 1;
  _load_flash_info();
  return _is_flash_info_correct() && _is_program_correct() &&
         reset < APPLICATION_ADDR + FlashInfo.ProgramSize;
}

void System_StartUserProgram(void)
{
  if (!System_UserProgramValid())
    return;
  __disable_irq();
  TimerReset();
  HOST_COMM_UART_DeInit();
  SCB->VTOR = APPLICATION_ADDR;
  __DSB();
  __ISB();
  s_jump_to(APPLICATION_ADDR);
}
void System_Reset(void)
{
	__disable_irq(); // disable irqs... is it really necessary?
	NVIC_SystemReset(); // restart system
	while (1); // should be never in here
}
