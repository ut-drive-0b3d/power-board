#ifndef __MAIN_COMM_HELPER_H
#define __MAIN_COMM_HELPER_H

#include "basetypes.h"

s32 MAIN_COMM_Helper_GetStatusAreaValue(u8 index);
s16 MAIN_COMM_Helper_GetStatusAreaX(u8 index);
u8  MAIN_COMM_Helper_IsRfidDetected(void);
u8* MAIN_COMM_Helper_GetTagCode(void);
u8  MAIN_COMM_Helper_GetZExtValue(void);

#endif
