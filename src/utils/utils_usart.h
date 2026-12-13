#ifndef __UTILS_USART_H
#define __UTILS_USART_H

#include "system.h"

#define UTILS_USART_ERROR_FLAGS_SIZE 4
extern const u16 UTILS_USART_ErrorFlags[UTILS_USART_ERROR_FLAGS_SIZE];

u16 UTILS_USART_GetErrors(USART_TypeDef *USARTx);

#endif
