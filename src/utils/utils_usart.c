#include "utils_usart.h"

const u16 UTILS_USART_ErrorFlags[UTILS_USART_ERROR_FLAGS_SIZE] = {
  USART_FLAG_ORE,
  USART_FLAG_NE,
  USART_FLAG_FE,
  USART_FLAG_PE,
};

u16 UTILS_USART_GetErrors(USART_TypeDef *USARTx)
{
  u8 i;	
  u16 e = 0;
  
  for (i = 0; i < UTILS_USART_ERROR_FLAGS_SIZE; i++)
  {
    if (USART_GetFlagStatus(USARTx, UTILS_USART_ErrorFlags[i]) != RESET) 
    {
      e |= UTILS_USART_ErrorFlags[i];
      USART_ClearFlag(USARTx, UTILS_USART_ErrorFlags[i]);
    }
  }
  return e;
}
