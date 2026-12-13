#include "condiv_data.h"
#include "Checksum16.h"

static const u8 CONDIV_DATA_VALID_FLAG[] = {0x1A, 0x82, 0x44, 0x53};

#if (IS_BOOT == 0)
  __attribute__ ((section (".section_condiv_data"))) t_CondivData CondivData;
#endif
__IO P_CondivData p_condiv_data;

// ****************************************************************************
 
static u8 _is_valid(void)
{
  u8 i;
  for (i = 0; i < 4; i++)
    if (p_condiv_data->ValidFlag[i] != CONDIV_DATA_VALID_FLAG[i])
      return 0;
  u8 *p = (u8*)p_condiv_data;
  if (!Checksum16_VerifyBuffer(p, sizeof(t_CondivData)))
    return 0;
  return 1;
}

void CONDIV_DATA_Init(void)
{
	#if (IS_BOOT == 0)
		p_condiv_data = (P_CondivData)&CondivData;
	#else
		p_condiv_data = (P_CondivData)CONDIV_DATA_ADDRESS;
	#endif
  if (!_is_valid()) 
    CONDIV_DATA_Reset();
}

u8 CONDIV_DATA_IsStayInBoot(void)
{
  return (p_condiv_data->StayInBoot == 1);
}

void CONDIV_DATA_SetStayInBoot(void)
{
  u8 i;
  p_condiv_data->StayInBoot = 1;
  for (i = 0; i < 4; i++)
    p_condiv_data->ValidFlag[i] = CONDIV_DATA_VALID_FLAG[i];
  u8 *p = (u8*)p_condiv_data;
  Checksum16_Append(p, sizeof(t_CondivData) - 2);
}

void CONDIV_DATA_Reset(void)
{
  u8 i;  
  u8 *p = (u8*)p_condiv_data;
  for (i = 0; i < sizeof(t_CondivData); i++) 
    p[i] = 0;                    
}
