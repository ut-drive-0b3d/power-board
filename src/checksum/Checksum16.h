#ifndef CHECKSUM16_H
#define CHECKSUM16_H

#include "basetypes.h"

u16 Checksum16_Calculate(const u8 *buffer, u32 len);

// len includes the final two checksum bytes, stored most significant byte first.
u8 Checksum16_VerifyBuffer(const u8 *buffer, u32 len);

// Appends two checksum bytes, most significant byte first. len counts only data.
void Checksum16_Append(u8 *buffer, u32 len);

#endif
