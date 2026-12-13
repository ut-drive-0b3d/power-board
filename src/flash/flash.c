#include "flash.h"
#include "utils.h"

/****************************************************************************************
* Macro definitions
****************************************************************************************/
/** \brief Value for an invalid flash sector. */
#define FLASH_INVALID_SECTOR            (0xff)
/** \brief Total numbers of sectors in array flashLayout[]. */
#define FLASH_TOTAL_SECTORS             (sizeof(flashLayout)/sizeof(flashLayout[0]))
/** \brief Configure the size of the default memory device (typically flash EEPROM). */
#define BOOT_NVM_SIZE_KB                (1024)



/****************************************************************************************
* Type definitions
****************************************************************************************/
/** \brief Flash sector descriptor type. */
typedef struct 
{
  blt_addr   sector_start;                       /**< sector start address             */
  blt_int32u sector_size;                        /**< sector size in bytes             */
  blt_int8u  sector_num;                         /**< sector number                    */
} tFlashSector;



/****************************************************************************************
* Function prototypes
****************************************************************************************/
static blt_bool  FlashEraseSectors(blt_int8u first_sector, blt_int8u last_sector);
static blt_int8u FlashGetSector(blt_addr address);



/****************************************************************************************
* Local constant declarations
****************************************************************************************/
/** \brief   Array wit the layout of the flash memory.
 *  \details Also controls what part of the flash memory is reserved for the bootloader. 
 *           If the bootloader size changes, the reserved sectors for the bootloader 
 *           might need adjustment to make sure the bootloader doesn't get overwritten.
 */
static const tFlashSector flashLayout[] =
{
//{ 0x08000000, 0x04000,  0},   /* flash sector  0 -  16kb   BOOT       */
//{ 0x08004000, 0x04000,  1},   /* flash sector  1 -  16kb   BOOT       */
//{ 0x08008000, 0x04000,  2},   /* flash sector  2 -  16kb   EEPROM     */
//{ 0x0800c000, 0x04000,  3},   /* flash sector  3 -  16kb   EEPROM     */
//{ 0x08010000, 0x10000,  4},   /* flash sector  4 -  64kb   CALIB      */
  { 0x08020000, 0x20000,  5},   /* flash sector  5 - 128kb              */
  { 0x08040000, 0x20000,  6},   /* flash sector  6 - 128kb              */
  { 0x08060000, 0x20000,  7},   /* flash sector  7 - 128kb              */
#if (BOOT_NVM_SIZE_KB > 512)
  { 0x08080000, 0x20000,  8},   /* flash sector  8 - 128kb              */
  { 0x080A0000, 0x20000,  9},   /* flash sector  9 - 128kb              */
  { 0x080C0000, 0x20000, 10},   /* flash sector 10 - 128kb              */
  { 0x080E0000, 0x20000, 11},   /* flash sector 11 - 128kb              */
#endif
#if (BOOT_NVM_SIZE_KB > 1024)
  { 0x08100000, 0x04000, 12},   /* flash sector 12 -  16kb              */
  { 0x08104000, 0x04000, 13},   /* flash sector 13 -  16kb              */
  { 0x08108000, 0x04000, 14},   /* flash sector 14 -  16kb              */
  { 0x0810c000, 0x04000, 15},   /* flash sector 15 -  16kb              */
  { 0x08110000, 0x10000, 16},   /* flash sector 16 -  64kb              */
  { 0x08120000, 0x20000, 17},   /* flash sector 17 - 128kb              */
  { 0x08140000, 0x20000, 18},   /* flash sector 18 - 128kb              */
  { 0x08160000, 0x20000, 19},   /* flash sector 19 - 128kb              */
  { 0x08180000, 0x20000, 20},   /* flash sector 20 - 128kb              */
  { 0x081A0000, 0x20000, 21},   /* flash sector 21 - 128kb              */
  { 0x081C0000, 0x20000, 22},   /* flash sector 22 - 128kb              */
  { 0x081E0000, 0x20000, 23},   /* flash sector 23 - 128kb              */
#endif
#if (BOOT_NVM_SIZE_KB > 2048)
  #error "BOOT_NVM_SIZE_KB > 2048 is currently not supported."
#endif
};



/** \brief   Lookup table to quickly convert sector number to mask.
 *  \details The STM32F4x Standard Peripheral Library driver needs a sector mask instead
 *           of the sector number. this ROM lookup table can quickly convert the sector
 *           number to its mask.
 */
static const blt_int16u flashSectorNumToMask[] =
{
  FLASH_Sector_0,                        /* idx 0  - mask for sector 0                 */
  FLASH_Sector_1,                        /* idx 1  - mask for sector 1                 */
  FLASH_Sector_2,                        /* idx 2  - mask for sector 2                 */
  FLASH_Sector_3,                        /* idx 3  - mask for sector 3                 */
  FLASH_Sector_4,                        /* idx 4  - mask for sector 4                 */
  FLASH_Sector_5,                        /* idx 5  - mask for sector 5                 */
  FLASH_Sector_6,                        /* idx 6  - mask for sector 6                 */
  FLASH_Sector_7,                        /* idx 7  - mask for sector 7                 */
  FLASH_Sector_8,                        /* idx 8  - mask for sector 8                 */
  FLASH_Sector_9,                        /* idx 9  - mask for sector 9                 */
  FLASH_Sector_10,                       /* idx 10 - mask for sector 10                */
  FLASH_Sector_11,                       /* idx 11 - mask for sector 11                */
};



/************************************************************************************//**
** \brief     Erases the flash memory. Note that this function also checks that no 
**            data is erased outside the flash memory region, so the bootloader can 
**            never be erased.
** \param     addr Start address.
** \param     len  Length in bytes.
** \return    BLT_TRUE if successful, BLT_FALSE otherwise. 
**
****************************************************************************************/
blt_bool FlashErase(blt_addr addr, blt_int32u len)
{
  blt_int8u first_sector;
  blt_int8u last_sector;
  
  /* obtain the first and last sector number */
  first_sector = FlashGetSector(addr);
  if (first_sector == FLASH_INVALID_SECTOR || !len || len > APPLICATION_ADDR + APPLICATION_MAX_SIZE - addr)
    return BLT_FALSE;
  last_sector  = FlashGetSector(addr+len-1);
  /* check them */
  if ( (first_sector == FLASH_INVALID_SECTOR) || (last_sector == FLASH_INVALID_SECTOR) )
  {
    return BLT_FALSE;
  }
  /* erase the sectors */
  return FlashEraseSectors(first_sector, last_sector);
} /*** end of FlashErase ***/



/************************************************************************************//**
** \brief     Writes the flash memory. 
** \param     addr Start address.
** \param     len  Length in bytes.
** \param     data  
** \return    BLT_TRUE if successful, BLT_FALSE otherwise. 
**
****************************************************************************************/
blt_bool FlashWrite(u32 addr, u32 len, u8 *data)
{
  blt_int8u sector_num;
  blt_bool result = BLT_TRUE;
  u32 i;  
  if (!len || len % FLASH_WRITE_SIZE || addr % FLASH_WRITE_SIZE)
  {
    return BLT_FALSE;
  }
  //
  sector_num = FlashGetSector(addr);
  if (sector_num == FLASH_INVALID_SECTOR)
  {
    return BLT_FALSE;
  }
  //
  if (len > APPLICATION_ADDR + APPLICATION_MAX_SIZE - addr)
    return BLT_FALSE;
  sector_num = FlashGetSector(addr + len - 1);
  if (sector_num == FLASH_INVALID_SECTOR)
  {
    return BLT_FALSE;
  }
  // unlock the flash array
  FLASH_Unlock();
  // clear pending flags (if any) 
  FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR | FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR|FLASH_FLAG_PGSERR); 
  // check that the flash peripheral is not busy 
  if (FLASH_GetStatus() == FLASH_BUSY)
  {
    // lock the flash array again 
    FLASH_Lock(); 
    // could not perform the operation 
    return BLT_FALSE;
  }
  // program all words in the block one by one 
  for (i = 0; i < len; i += 4, addr += 4)
  {
    u32 word = read_u32_le(&data[i]);
    // keep the watchdog happy 
    wd_ping();		
    if (*(volatile u32*)addr == word)
      continue;
    // program the word 
    if (FLASH_ProgramWord(addr, word) != FLASH_COMPLETE)
    {
      result = BLT_FALSE;
      break;
    }
    // verify that the written data is actually there
    if (*(volatile u32*)addr != word)
    {
      result = BLT_FALSE;
      break;
    }
  }
  // lock the flash array again
  FLASH_Lock(); 
  // still here so all is okay 
  return result;
} 



/************************************************************************************//**
** \brief     Erases the flash sectors from first_sector up until last_sector.
** \param     first_sector First flash sector number.
** \param     last_sector  Last flash sector number.
** \return    BLT_TRUE if successful, BLT_FALSE otherwise.
**
****************************************************************************************/
static blt_bool FlashEraseSectors(blt_int8u first_sector, blt_int8u last_sector)
{
  blt_int8u sector_cnt;
  blt_bool result = BLT_TRUE;

  /* validate the sector numbers */
  if (first_sector > last_sector)
  {
    return BLT_FALSE;
  }
  if ( (first_sector < flashLayout[0].sector_num) || \
       (last_sector > flashLayout[FLASH_TOTAL_SECTORS-1].sector_num) )
  {
    return BLT_FALSE;
  }
  /* unlock the flash array */
  FLASH_Unlock();
  /* clear pending flags (if any) */  
  FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR | 
                  FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR|FLASH_FLAG_PGSERR); 
  /* check that the flash peripheral is not busy */
  if (FLASH_GetStatus() == FLASH_BUSY)
  {
    /* lock the flash array again */
    FLASH_Lock(); 
    /* could not perform erase operation */
    return BLT_FALSE;
  }
  /* erase all sectors one by one */
  for (sector_cnt=first_sector; sector_cnt<= last_sector; sector_cnt++)
  {
    /* keep the watchdog happy */
    wd_ping();
    /* submit the sector erase request */
    if (FLASH_EraseSector(flashSectorNumToMask[sector_cnt], VoltageRange_3) != FLASH_COMPLETE)
    {
      result = BLT_FALSE;
      break;
    }
  }
  /* lock the flash array again */
  FLASH_Lock(); 

  /* The first readback can otherwise see bytes cached before the erase. */
  u32 acr = FLASH->ACR & ~(FLASH_ACR_ICRST | FLASH_ACR_DCRST);
  FLASH->ACR = acr & ~(FLASH_ACR_ICEN | FLASH_ACR_DCEN);
  FLASH->ACR |= FLASH_ACR_ICRST | FLASH_ACR_DCRST;
  FLASH->ACR = acr;
  return result;
} /*** end of FlashEraseSectors ***/



/************************************************************************************//**
** \brief     Determines the flash sector the address is in.
** \param     address Address in the flash sector.
** \return    Flash sector number or FLASH_INVALID_SECTOR.
**
****************************************************************************************/
static blt_int8u FlashGetSector(blt_addr address)
{
  blt_int8u sectorIdx;
  
  /* search through the sectors to find the right one */
  for (sectorIdx = 0; sectorIdx < FLASH_TOTAL_SECTORS; sectorIdx++)
  {
    /* keep the watchdog happy */
    wd_ping();
    /* is the address in this sector? */
    if ( (address >= flashLayout[sectorIdx].sector_start) && \
         (address < (flashLayout[sectorIdx].sector_start + \
                  flashLayout[sectorIdx].sector_size)) )
    {
      /* return the sector number */
      return flashLayout[sectorIdx].sector_num;
    }
  }
  /* still here so no valid sector found */
  return FLASH_INVALID_SECTOR;
} /*** end of FlashGetSector ***/
