#ifndef __MAIN_COMM_CONFIG_H
#define __MAIN_COMM_CONFIG_H

#include "system.h"
#include "Stats.h"

#define MAIN_COMM_SLAVE_MODE              0
#define MAIN_COMM_SLAVE_ADDR              0x00

// *****************************************************************************

#define STATS_UpdateMessageTxCounter()    Stats.MAIN_COMM_TxCounter++
#define STATS_UpdateMessageRxCounter()    Stats.MAIN_COMM_RxCounter++
#define STATS_UpdateCrcErrorCounter()     Stats.MAIN_COMM_CrcErrors++
#define STATS_UpdateTimeoutCounter()      Stats.MAIN_COMM_RxTimeout++
#define STATS_UpdateUartErrorCounter()    //Stats.COMMvar.Counter.UartError++

// ****************************************************************************

#define MAIN_COMM_UART_BPS                115200

// PB7 - USART1 RX
// PB6 - USART1 TX

#define MAIN_COMM_UART                    USART1
#define MAIN_COMM_UART_IRQ_HANDLER        USART1_IRQHandler
#define MAIN_COMM_UART_IRQ_CHANNEL        USART1_IRQn
                                          
#define MAIN_COMM_UART_RCC                RCC_APB2Periph_USART1
#define MAIN_COMM_UART_CLOCK_CMD          RCC_APB2PeriphClockCmd
                                          
#define MAIN_COMM_GPIO_RCC                RCC_AHB1Periph_GPIOB
#define MAIN_COMM_GPIO_CLOCK_CMD          RCC_AHB1PeriphClockCmd
  
#define MAIN_COMM_GPIO_PORT               GPIOB
#define MAIN_COMM_GPIO_TX_PIN             GPIO_Pin_6
#define MAIN_COMM_GPIO_TX_PIN_SOURCE      GPIO_PinSource6
#define MAIN_COMM_GPIO_RX_PIN             GPIO_Pin_7
#define MAIN_COMM_GPIO_RX_PIN_SOURCE      GPIO_PinSource7

#define MAIN_COMM_GPIO_AF								  GPIO_AF_USART1




#define MAIN_COMM_USART_DMA                       DMA2
#define MAIN_COMM_USART_DMAx_CLK                  RCC_AHB1Periph_DMA2
#define MAIN_COMM_USART_DR_ADDRESS                ((uint32_t)USART1 + 0x04) 
#define MAIN_COMM_USART_RX_DMA_CHANNEL            DMA_Channel_4
#define MAIN_COMM_USART_RX_DMA_STREAM             DMA2_Stream5
#define MAIN_COMM_USART_RX_DMA_FLAG_FEIF          DMA_FLAG_FEIF5
#define MAIN_COMM_USART_RX_DMA_FLAG_DMEIF         DMA_FLAG_DMEIF5
#define MAIN_COMM_USART_RX_DMA_FLAG_TEIF          DMA_FLAG_TEIF5
#define MAIN_COMM_USART_RX_DMA_FLAG_HTIF          DMA_FLAG_HTIF5
#define MAIN_COMM_USART_RX_DMA_FLAG_TCIF          DMA_FLAG_TCIF5

// ****************************************************************************

#endif
