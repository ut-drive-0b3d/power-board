#include "Checksum32.h"

// len deve essere un multiplo di 4 !!!
u8 Checksum32_VerifyBuffer(u8 *b, u32 len)
{
  u32 crc1, crc2;
  CRC_ResetDR();
  if (len < 4)
    return 0; // !!!
  crc1 = CRC_CalcBlockCRC((uint32_t*)b, len / 4);
  crc2 = *(u32*)(&b[len]);		
  return (crc1 == crc2);
}

// len deve essere un multiplo di 4 !!!
void Checksum32_Append(u8 *b, u32 len)
{
  u32 crc;
  CRC_ResetDR();
  crc = CRC_CalcBlockCRC((uint32_t*)b, len / 4);        
  *(u32*)(&b[len]) = crc;
}

// len deve essere un multiplo di 4 !!!
u32 Checksum32_Calculate(u8 *b, u32 len)
{
  u32 crc;  
  CRC_ResetDR();
  crc = CRC_CalcBlockCRC((uint32_t*)b, len / 4);        
  return crc;
}
