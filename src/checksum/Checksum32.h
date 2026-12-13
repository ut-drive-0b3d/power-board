#ifndef CHECKSUM32_H
#define CHECKSUM32_H

#include "basetypes.h"

u8   Checksum32_VerifyBuffer(u8 *b, u32 len);
void Checksum32_Append(u8 *b, u32 len);
u32  Checksum32_Calculate(u8 *b, u32 len);

#endif
