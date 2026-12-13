#include "Checksum16.h"

u16 Checksum16_Calculate(const u8 *buffer, u32 len)
{
  u16 checksum = 0;
  for (u32 i = 0; i < len; i++)
  {
    // Fold the high nibble before reducing the byte with polynomial 0x1021.
    u32 folded = (checksum >> 8) ^ buffer[i];
    folded ^= folded >> 4;
    checksum = (u16)((checksum << 8) ^ (folded << 12) ^ (folded << 5) ^ folded);
  }
  return checksum;
}

__IO u32 crc16_len_fail = 0;

u8 Checksum16_VerifyBuffer(const u8 *buffer, u32 len)
{
  if (len < 4)
  {
    crc16_len_fail++;
    return 0;
  }

  u32 data_len = len - 2;
  u16 stored = (u16)((buffer[data_len] << 8) | buffer[data_len + 1]);
  return Checksum16_Calculate(buffer, data_len) == stored;
}

void Checksum16_Append(u8 *buffer, u32 len)
{
  u16 checksum = Checksum16_Calculate(buffer, len);
  buffer[len] = (u8)(checksum >> 8);
  buffer[len + 1] = (u8)checksum;
}
