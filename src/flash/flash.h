#ifndef __FLASH_H
#define __FLASH_H

#include "system.h"

#define FLASH_WRITE_SIZE 128U

blt_bool FlashWrite(u32 addr, u32 len, u8 *data);
blt_bool FlashErase(blt_addr addr, blt_int32u len);

#endif 
