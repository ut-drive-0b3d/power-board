#ifndef __SYSTEM_H
#define __SYSTEM_H	

#include "basetypes.h"

// ****************************************************************************

                             //01234567890 -> 11 byte + 1 byte (terminatore)
 												     //xxx10203040 -> xxx = famiglia prodotto
                             //               versione: 10.20.30.40
#define SW_VERSION_STR		  "BRA00000102"

#define SERIAL_NUMBER_SIZE  8
#define SERIAL_NUMBER       "BOOTxxx"

#define IS_BOOT             1
#define CONDIV_DATA_ADDRESS 0x2001EE00

// ****************************************************************************

#define SYSTEM_NAME_SIZE 8
extern const u8 SYSTEM_NAME[SYSTEM_NAME_SIZE];

#define SW_VERSION_SIZE 12
extern const u8 SW_VERSION[SW_VERSION_SIZE];

// ****************************************************************************

#define BOOT_CPU_SYSTEM_SPEED_KHZ   (168000)

#define USER_FLASH_ADDR       ((u32)0x08020000ul) // start of user flash space
#define APPLICATION_ADDR      ((u32)0x08020200ul) // start of the appl
#define APPLICATION_MAX_SIZE  0xDFE00

// ****************************************************************************

// timers su 2 byte
typedef struct 
{
  u16 PowerOnJump;
  u16 FlashOpComplete;
} t_UserTimers, *P_UserTimers;
extern t_UserTimers UserTimers;
 
// ****************************************************************************

void System_Reset(void);
u8 System_UserProgramValid(void);
void System_StartUserProgram(void);

void wd_ping(void);

#endif
