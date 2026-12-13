#ifndef __CONDIV_DATA_H
#define __CONDIV_DATA_H

#include "system.h"   

typedef struct {
	u8  ValidFlag[4];
  u8  StayInBoot;
	u8  dummy0;
	u8  dummy1;
	u8  dummy2;
	u32 addr0;
	u32 addr1;
	u16 dummy3;
  u16 CheckSum;
} t_CondivData, *P_CondivData;

// ****************************************************************************

void CONDIV_DATA_Init(void);
u8   CONDIV_DATA_IsStayInBoot(void);
void CONDIV_DATA_SetStayInBoot(void);
void CONDIV_DATA_Reset(void);

#endif
