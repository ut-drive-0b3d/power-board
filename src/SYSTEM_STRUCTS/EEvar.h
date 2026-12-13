#ifndef __EEVAR_H
#define __EEVAR_H

#include "system.h"
#include "EEvar_types.h"
  
#define EE_VAR_NUM              sizeof(t_EEvar)
#define EE_VIRTUAL_ADDR_NUM     sizeof(t_EEvar) / 2

extern t_EEvar EEvar;
extern u16 EE_VirtualAddr[EE_VIRTUAL_ADDR_NUM];

void EEvar_Init(void);
void EEvar_Load(void);
void EEvar_Save(void);

void EEvar_Task1ms(void);


#endif
