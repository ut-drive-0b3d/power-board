#ifndef __SYSTEM_STRUCTS_H
#define __SYSTEM_STRUCTS_H

#include "basetypes.h"

// ****************************************************************************************************************************

typedef struct {
  u8   id;
  u8   *addr;
  u16  size;
  void (*init_f)(void);
  void (*per_f)(void);
} t_SystemStruct;

// ****************************************************************************************************************************

void SYSTEM_STRUCTS_Init(void);
void SYSTEM_STRUCTS_Task1ms(void);

const t_SystemStruct *SYSTEM_STRUCTS_FindById(u8 id);

#endif
