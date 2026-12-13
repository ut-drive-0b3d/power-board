#ifndef __SYSTEM_H
#define __SYSTEM_H	

#include "basetypes.h"


// ****************************************************************************
 
                           //01234567890 -> 11 byte + 1 byte (terminatore)
                           //xxx10203040 -> xxx = famiglia prodotto
                           //               versione: 10.20.30.40
                           //               xxx10: definisce anche la versione di tool pc a cui si pu� collegare
#define SW_VERSION_STR      "DRF00000312"




// ****************************************************************************

#define SERIAL_NUMBER_SIZE    8

#define IS_BOOT               0
#define CONDIV_DATA_ADDRESS   0x2001EE00

// ****************************************************************************

#define SYSTEM_NAME_SIZE 8
extern const u8 SYSTEM_NAME[SYSTEM_NAME_SIZE];

#define SW_VERSION_SIZE 12
extern const u8 SW_VERSION[SW_VERSION_SIZE];

#define TAGCODE_SIZE    5
#define TAGCODE_NUM     4

// ****************************************************************************

void System_SaveParams(void);

void System_Init(void);
void System_TaskMain(void);
//void System_Reset(void);

#endif
