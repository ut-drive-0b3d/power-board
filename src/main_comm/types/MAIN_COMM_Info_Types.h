#ifndef __MAIN_COMM_INFO_TYPES_H
#define __MAIN_COMM_INFO_TYPES_H

#include "system.h"

// *****************************************************************************

typedef struct {
  u8  system_name[SYSTEM_NAME_SIZE];        //  0 (+ 8)
  u8  serial_number[SERIAL_NUMBER_SIZE];    //  8 (+ 8)
  u8  sw_version[SW_VERSION_SIZE];          // 16 (+12)
  u32 uid[3];                               // 28 (+12)
  u16 flash_size;                           // 40 (+ 2)
  u8  _pad0[2];                             // 42 (+ 2)
  u8  _pad1[20];                            // 44 (+20)
} t_MAIN_COMM_Info;                         // *** size: 64 byte ***

#endif
